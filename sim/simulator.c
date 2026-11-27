#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#define MAX_BLOCKS 8U
#define MAX_TXS 16U
#define MAX_VALIDATORS 4U

typedef struct {
    uint32_t id;
    uint32_t parent_a;
    uint32_t parent_b;
    uint32_t tx_id;
    uint32_t spends;
    bool valid;
} DagBlock;

typedef struct {
    uint64_t power;
    bool precommit;
} Validator;

static bool parent_exists(const DagBlock *blocks, size_t count, uint32_t id)
{
    size_t i;
    if (id == 0U) return true;
    for (i = 0U; i < count; ++i) {
        if (blocks[i].id == id && blocks[i].valid) return true;
    }
    return false;
}

static bool block_valid(const DagBlock *blocks, size_t count, const DagBlock *b)
{
    if (b->id == 0U || b->parent_a == b->id || b->parent_b == b->id) return false;
    if (!parent_exists(blocks, count, b->parent_a)) return false;
    if (!parent_exists(blocks, count, b->parent_b)) return false;
    return true;
}

/* Toy deterministic ordering: repeatedly choose the lowest-ID block whose
 * parents have already been emitted. This is a simulator rule, not consensus. */
static size_t dag_order(const DagBlock *blocks, size_t count, uint32_t *out)
{
    bool emitted[MAX_BLOCKS] = { false };
    size_t produced = 0U;
    size_t pass;
    if (count > MAX_BLOCKS) return 0U;
    for (pass = 0U; pass < count; ++pass) {
        size_t i;
        size_t best = count;
        for (i = 0U; i < count; ++i) {
            bool a_ready;
            bool b_ready;
            size_t j;
            if (emitted[i] || !blocks[i].valid) continue;
            a_ready = blocks[i].parent_a == 0U;
            b_ready = blocks[i].parent_b == 0U;
            for (j = 0U; j < produced; ++j) {
                if (out[j] == blocks[i].parent_a) a_ready = true;
                if (out[j] == blocks[i].parent_b) b_ready = true;
            }
            if (a_ready && b_ready && (best == count || blocks[i].id < blocks[best].id)) best = i;
        }
        if (best == count) break;
        emitted[best] = true;
        out[produced++] = blocks[best].id;
    }
    return produced;
}

static size_t unique_transactions(const DagBlock *blocks, size_t count,
                                  const uint32_t *order, size_t order_count,
                                  uint32_t *accepted)
{
    size_t n = 0U;
    size_t i;
    for (i = 0U; i < order_count; ++i) {
        size_t j;
        for (j = 0U; j < count; ++j) {
            if (blocks[j].id != order[i]) continue;
            if (blocks[j].tx_id == 0U) break;
            {
                bool conflict = false;
                size_t k;
                for (k = 0U; k < n; ++k) {
                    size_t m;
                    for (m = 0U; m < count; ++m) {
                        if (blocks[m].tx_id == accepted[k] &&
                            blocks[m].spends == blocks[j].spends) conflict = true;
                    }
                }
                if (!conflict) accepted[n++] = blocks[j].tx_id;
            }
            break;
        }
    }
    return n;
}

static bool has_bft_quorum(const Validator *validators, size_t count)
{
    uint64_t total = 0U;
    uint64_t votes = 0U;
    size_t i;
    for (i = 0U; i < count; ++i) {
        total += validators[i].power;
        if (validators[i].precommit) votes += validators[i].power;
    }
    return total > 0U && votes > (total * 2U) / 3U;
}


static size_t quorum_count(const bool *votes, size_t count)
{
    size_t n = 0U;
    size_t i;
    for (i = 0U; i < count; ++i) if (votes[i]) ++n;
    return n;
}

static bool equal_power_quorum(const bool *votes, size_t count)
{
    return count > 0U && quorum_count(votes, count) * 3U > count * 2U;
}

/* Two >2/3 quorums in a four-validator set intersect in at least two
 * validators. With at most one Byzantine validator, the intersection
 * contains an honest validator, which must not precommit conflicting values. */
static bool conflicting_quorums_impossible_with_one_byzantine(void)
{
    const bool q_a[] = { true, true, true, false };
    const bool q_b[] = { true, true, false, true };
    size_t intersection = 0U;
    size_t i;
    for (i = 0U; i < 4U; ++i) {
        if (q_a[i] && q_b[i]) ++intersection;
    }
    return equal_power_quorum(q_a, 4U) && equal_power_quorum(q_b, 4U)
        && intersection >= 2U;
}

static bool partition_and_restart_tests(void)
{
    const bool partition_a[] = { true, true, false, false };
    const bool partition_b[] = { false, false, true, true };
    const bool after_restart[] = { true, true, true, false };
    /* A 2/2 partition cannot finalize; after one validator recovers and
     * rejoins, 3/4 votes can finalize. */
    return !equal_power_quorum(partition_a, 4U)
        && !equal_power_quorum(partition_b, 4U)
        && equal_power_quorum(after_restart, 4U);
}


typedef struct {
    unsigned validator_id;
    unsigned height;
    unsigned round;
    unsigned target;
} VoteMessage;

/* Simplified receiver policy: stale-round messages are ignored. Within one
 * height/round, a validator may support only one checkpoint target. */
static bool accept_vote(const VoteMessage *message, unsigned current_height,
                        unsigned current_round, int *seen_target,
                        size_t validator_count)
{
    if (message->validator_id >= validator_count) return false;
    if (message->height != current_height || message->round != current_round) return false;
    if (seen_target[message->validator_id] == -1) {
        seen_target[message->validator_id] = (int)message->target;
        return true;
    }
    return seen_target[message->validator_id] == (int)message->target;
}

static bool delayed_message_and_equivocation_tests(void)
{
    int seen[4] = { -1, -1, -1, -1 };
    const VoteMessage timely = { 0U, 12U, 3U, 900U };
    const VoteMessage delayed = { 1U, 12U, 2U, 899U };
    const VoteMessage equivocation = { 0U, 12U, 3U, 901U };
    const VoteMessage invalid_validator = { 4U, 12U, 3U, 900U };
    if (!accept_vote(&timely, 12U, 3U, seen, 4U)) return false;
    if (accept_vote(&delayed, 12U, 3U, seen, 4U)) return false;
    if (accept_vote(&equivocation, 12U, 3U, seen, 4U)) return false;
    if (accept_vote(&invalid_validator, 12U, 3U, seen, 4U)) return false;
    return seen[0] == 900;
}

static bool run_tests(void)
{
    const DagBlock blocks[] = {
        { 10U, 0U, 0U, 100U, 7U, true },
        { 20U, 0U, 0U, 200U, 7U, true },
        { 30U, 10U, 20U, 300U, 9U, true }
    };
    uint32_t order[MAX_BLOCKS] = { 0U };
    uint32_t accepted[MAX_TXS] = { 0U };
    Validator validators[] = {
        { 1U, true }, { 1U, true }, { 1U, true }
    };
    size_t ordered = dag_order(blocks, 3U, order);
    size_t tx_count;
    if (ordered != 3U || order[0] != 10U || order[1] != 20U || order[2] != 30U) return false;
    tx_count = unique_transactions(blocks, 3U, order, ordered, accepted);
    if (tx_count != 2U || accepted[0] != 100U || accepted[1] != 300U) return false;
    if (!has_bft_quorum(validators, 3U)) return false;
    validators[2].precommit = false;
    if (has_bft_quorum(validators, 3U)) return false;
    if (!conflicting_quorums_impossible_with_one_byzantine()) return false;
    if (!partition_and_restart_tests()) return false;
    if (!delayed_message_and_equivocation_tests()) return false;
    return true;
}

int main(void)
{
    if (!run_tests()) {
        (void)fprintf(stderr, "BDAG simulator self-test: FAILED\n");
        return 1;
    }
    (void)printf("BDAG consensus simulator prototype v0.1\n");
    (void)printf("PASS: parallel DAG topological ordering\n");
    (void)printf("PASS: deterministic conflicting-spend filtering\n");
    (void)printf("PASS: >2/3 validator precommit quorum\n");
    (void)printf("PASS: stale delayed votes are ignored\n");
    (void)printf("PASS: conflicting votes from one validator are rejected\n");
    (void)printf("NOTE: educational model only; no cryptography, networking, or production BFT.\n");
    return 0;
}
