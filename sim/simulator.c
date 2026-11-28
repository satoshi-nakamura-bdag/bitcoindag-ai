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
    uint64_t threshold;
    size_t i;
    if (validators == NULL || count == 0U || count > MAX_VALIDATORS)
        return false;
    for (i = 0U; i < count; ++i) {
        if (UINT64_MAX - total < validators[i].power) return false;
        total += validators[i].power;
        if (validators[i].precommit) {
            if (UINT64_MAX - votes < validators[i].power) return false;
            votes += validators[i].power;
        }
    }
    if (total == 0U) return false;
    /* floor(2*total/3), computed without overflowing 2*total. */
    threshold = (total / 3U) * 2U + ((total % 3U) * 2U) / 3U;
    return votes > threshold;
}

static bool has_weighted_value_quorum(const Validator *validators,
                                         const bool *seen,
                                         const unsigned *values,
                                         size_t count, unsigned target)
{
    uint64_t total = 0U;
    uint64_t votes = 0U;
    uint64_t threshold;
    size_t i;
    if (count == 0U || count > MAX_VALIDATORS) return false;
    for (i = 0U; i < count; ++i) {
        if (UINT64_MAX - total < validators[i].power) return false;
        total += validators[i].power;
        if (seen[i] && values[i] == target) {
            if (UINT64_MAX - votes < validators[i].power) return false;
            votes += validators[i].power;
        }
    }
    if (total == 0U) return false;
    threshold = (total / 3U) * 2U + ((total % 3U) * 2U) / 3U;
    return votes > threshold;
}

static bool weighted_quorum_tests(void)
{
    const Validator below[] = { { 6U, true }, { 4U, false } };
    const Validator exact[] = { { 6U, true }, { 3U, false } };
    const Validator above[] = { { 7U, true }, { 3U, false } };
    const Validator uneven[] = {
        { UINT64_MAX, true }, { 1U, false }
    };
    const Validator zero[] = { { 0U, true }, { 0U, false } };
    return !has_bft_quorum(below, 2U) &&
        !has_bft_quorum(exact, 2U) &&
        has_bft_quorum(above, 2U) &&
        !has_bft_quorum(uneven, 2U) &&
        !has_bft_quorum(zero, 2U);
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


typedef enum {
    PHASE_PROPOSE = 0,
    PHASE_PREVOTE,
    PHASE_PRECOMMIT,
    PHASE_FINALIZED,
    PHASE_ROUND_CHANGE
} ConsensusPhase;

typedef struct {
    unsigned height;
    unsigned round;
    unsigned proposal;
    unsigned locked_value;
    unsigned locked_round;
    bool locked;
    ConsensusPhase phase;
    bool prevote_seen[MAX_VALIDATORS];
    bool precommit_seen[MAX_VALIDATORS];
    unsigned prevote_value[MAX_VALIDATORS];
    unsigned precommit_value[MAX_VALIDATORS];
} ConsensusState;

static void consensus_init(ConsensusState *state, unsigned height)
{
    (void)memset(state, 0, sizeof(*state));
    state->height = height;
    state->phase = PHASE_PROPOSE;
}

static bool consensus_propose(ConsensusState *state, unsigned value)
{
    if (state->phase != PHASE_PROPOSE || value == 0U) return false;
    state->proposal = value;
    state->phase = PHASE_PREVOTE;
    return true;
}

static bool consensus_prevote(ConsensusState *state, unsigned validator,
                              unsigned value, size_t validator_count)
{
    if (validator >= validator_count || validator_count > MAX_VALIDATORS) return false;
    if (state->phase != PHASE_PREVOTE || value == 0U) return false;
    if (state->prevote_seen[validator]) return state->prevote_value[validator] == value;
    if (state->locked && value != state->locked_value) return false;
    state->prevote_seen[validator] = true;
    state->prevote_value[validator] = value;
    return true;
}

static bool consensus_enter_precommit(ConsensusState *state, unsigned value,
                                      const Validator *validators, size_t validator_count)
{
    if (state->phase != PHASE_PREVOTE || validator_count == 0U ||
        validator_count > MAX_VALIDATORS || value == 0U) return false;
    if (!has_weighted_value_quorum(validators, state->prevote_seen,
                                   state->prevote_value, validator_count, value)) return false;
    state->locked = true;
    state->locked_value = value;
    state->locked_round = state->round;
    state->phase = PHASE_PRECOMMIT;
    return true;
}

static bool consensus_precommit(ConsensusState *state, unsigned validator,
                                unsigned value, size_t validator_count)
{
    if (validator >= validator_count || validator_count > MAX_VALIDATORS) return false;
    if (state->phase != PHASE_PRECOMMIT || !state->locked ||
        value != state->locked_value) return false;
    if (state->precommit_seen[validator])
        return state->precommit_value[validator] == value;
    state->precommit_seen[validator] = true;
    state->precommit_value[validator] = value;
    return true;
}

static bool consensus_finalize(ConsensusState *state, unsigned value,
                               const Validator *validators, size_t validator_count)
{
    if (state->phase != PHASE_PRECOMMIT || !state->locked ||
        value != state->locked_value || validator_count == 0U ||
        validator_count > MAX_VALIDATORS) return false;
    if (!has_weighted_value_quorum(validators, state->precommit_seen,
                                   state->precommit_value, validator_count, value)) return false;
    state->phase = PHASE_FINALIZED;
    return true;
}

static bool consensus_round_change(ConsensusState *state)
{
    if (state->phase == PHASE_FINALIZED || state->round == UINT32_MAX) return false;
    ++state->round;
    state->phase = PHASE_ROUND_CHANGE;
    return true;
}

static bool state_machine_test(void)
{
    const Validator validators[] = {
        { 40U, false }, { 20U, false }, { 20U, false }, { 20U, false }
    };
    ConsensusState state;
    consensus_init(&state, 42U);
    if (!consensus_propose(&state, 777U)) return false;
    if (!consensus_prevote(&state, 0U, 777U, 4U)) return false;
    if (!consensus_prevote(&state, 1U, 777U, 4U)) return false;
    if (consensus_enter_precommit(&state, 777U, validators, 4U)) return false;
    if (!consensus_prevote(&state, 2U, 777U, 4U)) return false;
    if (!consensus_enter_precommit(&state, 777U, validators, 4U)) return false;
    if (!consensus_precommit(&state, 0U, 777U, 4U)) return false;
    if (!consensus_precommit(&state, 1U, 777U, 4U)) return false;
    if (consensus_finalize(&state, 777U, validators, 4U)) return false;
    if (!consensus_precommit(&state, 2U, 777U, 4U)) return false;
    if (!consensus_finalize(&state, 777U, validators, 4U)) return false;
    if (state.phase != PHASE_FINALIZED) return false;
    if (consensus_round_change(&state)) return false;
    return true;
}


static bool consensus_start_next_round(ConsensusState *state)
{
    if (state == NULL ||
        state->phase != PHASE_ROUND_CHANGE ||
        state->round == UINT32_MAX)
        return false;

    (void)memset(state->prevote_seen, 0, sizeof(state->prevote_seen));
    (void)memset(state->precommit_seen, 0, sizeof(state->precommit_seen));
    (void)memset(state->prevote_value, 0, sizeof(state->prevote_value));
    (void)memset(state->precommit_value, 0, sizeof(state->precommit_value));

    state->proposal = 0U;
    state->phase = PHASE_PROPOSE;
    return true;
}

static bool round_change_lock_safety_test(void)
{
    const Validator validators[] = {
        { 40U, false }, { 30U, false }, { 20U, false }, { 10U, false }
    };
    ConsensusState state;
    consensus_init(&state, 43U);
    if (!consensus_propose(&state, 111U)) return false;
    if (!consensus_prevote(&state, 0U, 111U, 4U)) return false;
    if (!consensus_prevote(&state, 1U, 111U, 4U)) return false;
    if (!consensus_prevote(&state, 2U, 111U, 4U)) return false;
    if (!consensus_enter_precommit(&state, 111U, validators, 4U)) return false;
    if (!consensus_round_change(&state)) return false;
    if (!consensus_start_next_round(&state)) return false;
    if (state.round != 1U || !state.locked || state.locked_value != 111U) return false;
    if (!consensus_propose(&state, 222U)) return false;
    if (consensus_prevote(&state, 0U, 222U, 4U)) return false;
    if (!consensus_prevote(&state, 0U, 111U, 4U)) return false;
    return true;
}


typedef struct {
    unsigned validator_id;
    unsigned height;
    unsigned target_round;
    bool has_lock;
    unsigned locked_round;
    unsigned locked_value;
} RoundChangeMessage;

typedef struct {
    unsigned height;
    unsigned target_round;
    bool seen[MAX_VALIDATORS];
    RoundChangeMessage messages[MAX_VALIDATORS];
    size_t count;
} RoundChangeCertificate;

static void round_change_certificate_init(RoundChangeCertificate *cert,
                                          unsigned height, unsigned target_round)
{
    if (cert == NULL) return;

    (void)memset(cert, 0, sizeof(*cert));
    cert->height = height;
    cert->target_round = target_round;
}

static bool round_change_add(
    RoundChangeCertificate *cert,
    const RoundChangeMessage *message,
    size_t validator_count)
{
    const RoundChangeMessage *old;

    if (cert == NULL || message == NULL ||
        validator_count == 0U || validator_count > MAX_VALIDATORS ||
        cert->count > validator_count ||
        message->validator_id >= validator_count ||
        message->height != cert->height ||
        message->target_round != cert->target_round)
        return false;

    if (message->has_lock &&
        (message->locked_value == 0U ||
         message->locked_round >= message->target_round))
        return false;

    if (cert->seen[message->validator_id]) {
        old = &cert->messages[message->validator_id];
        return old->has_lock == message->has_lock &&
               old->locked_round == message->locked_round &&
               old->locked_value == message->locked_value;
    }

    if (cert->count >= validator_count)
        return false;

    cert->seen[message->validator_id] = true;
    cert->messages[message->validator_id] = *message;
    ++cert->count;
    return true;
}

/* Require >2/3 distinct validator messages. If locks are reported, the
 * highest locked round determines the value carried into the next round.
 * Conflicting values at the same highest locked round invalidate the cert. */
static bool round_change_certificate_value(
    const RoundChangeCertificate *cert,
    const Validator *validators,
    size_t validator_count,
    bool *has_lock,
    unsigned *value,
    unsigned *locked_round)
{
    Validator certificate_votes[MAX_VALIDATORS];
    size_t i;
    size_t seen_count = 0U;
    unsigned best_round = 0U;
    unsigned best_value = 0U;
    bool found_lock = false;

    if (cert == NULL || validators == NULL ||
        has_lock == NULL || value == NULL || locked_round == NULL ||
        validator_count == 0U || validator_count > MAX_VALIDATORS)
        return false;

    for (i = 0U; i < validator_count; ++i) {
        certificate_votes[i].power = validators[i].power;
        certificate_votes[i].precommit = cert->seen[i];
        if (cert->seen[i]) ++seen_count;
    }

    if (seen_count != cert->count ||
        !has_bft_quorum(certificate_votes, validator_count))
        return false;

    /* Carry the highest reported lock into the next round. */
    for (i = 0U; i < validator_count; ++i) {
        const RoundChangeMessage *m;
        if (!cert->seen[i]) continue;
        m = &cert->messages[i];
        if (!m->has_lock) continue;

        if (!found_lock || m->locked_round > best_round) {
            found_lock = true;
            best_round = m->locked_round;
            best_value = m->locked_value;
        } else if (m->locked_round == best_round &&
                   m->locked_value != best_value) {
            return false;
        }
    }

    *has_lock = found_lock;
    *value = found_lock ? best_value : 0U;
    *locked_round = found_lock ? best_round : 0U;
    return true;
}

static bool round_change_certificate_test(void)
{
    RoundChangeCertificate cert;
    const Validator validators[] = {
        { 1U, false }, { 1U, false }, { 1U, false }, { 1U, false }
    };
    bool has_lock = false;
    unsigned value = 0U;
    unsigned locked_round = 0U;
    const RoundChangeMessage m0 = { 0U, 44U, 2U, true, 1U, 111U };
    const RoundChangeMessage m1 = { 1U, 44U, 2U, true, 1U, 111U };
    const RoundChangeMessage m2 = { 2U, 44U, 2U, false, 0U, 0U };
    const RoundChangeMessage stale = { 3U, 44U, 1U, false, 0U, 0U };
    const RoundChangeMessage equivocation = { 0U, 44U, 2U, true, 1U, 222U };
    round_change_certificate_init(&cert, 44U, 2U);
    if (!round_change_add(&cert, &m0, 4U)) return false;
    if (!round_change_add(&cert, &m1, 4U)) return false;
    if (round_change_certificate_value(&cert, validators, 4U, &has_lock, &value, &locked_round)) return false;
    if (!round_change_add(&cert, &m2, 4U)) return false;
    if (round_change_add(&cert, &stale, 4U)) return false;
    if (round_change_add(&cert, &equivocation, 4U)) return false;
    if (!round_change_certificate_value(&cert, validators, 4U, &has_lock, &value, &locked_round)) return false;
    return has_lock && value == 111U && locked_round == 1U;
}


static bool weighted_round_change_certificate_test(void)
{
    const Validator validators[] = {
        { 80U, false }, { 10U, false }, { 5U, false }, { 5U, false }
    };
    RoundChangeCertificate cert;
    bool has_lock = false;
    unsigned value = 0U;
    unsigned locked_round = 0U;
    const RoundChangeMessage low1 = { 1U, 45U, 1U, false, 0U, 0U };
    const RoundChangeMessage low2 = { 2U, 45U, 1U, false, 0U, 0U };
    const RoundChangeMessage low3 = { 3U, 45U, 1U, false, 0U, 0U };
    const RoundChangeMessage high = { 0U, 45U, 1U, false, 0U, 0U };

    round_change_certificate_init(&cert, 45U, 1U);
    if (!round_change_add(&cert, &low1, 4U)) return false;
    if (!round_change_add(&cert, &low2, 4U)) return false;
    if (!round_change_add(&cert, &low3, 4U)) return false;

    /* Three of four validators, but only 20% of total voting power. */
    if (round_change_certificate_value(
            &cert, validators, 4U, &has_lock, &value, &locked_round))
        return false;

    round_change_certificate_init(&cert, 45U, 1U);
    if (!round_change_add(&cert, &high, 4U)) return false;

    /* One of four validators, but 80% of total voting power. */
    if (!round_change_certificate_value(
            &cert, validators, 4U, &has_lock, &value, &locked_round))
        return false;

    return !has_lock && value == 0U && locked_round == 0U;
}

static bool consensus_start_next_round_certified(
    ConsensusState *state,
    const RoundChangeCertificate *cert,
    const Validator *validators,
    size_t validator_count)
{
    bool cert_has_lock = false;
    unsigned cert_value = 0U;
    unsigned cert_locked_round = 0U;

    if (state == NULL || cert == NULL ||
        state->phase != PHASE_ROUND_CHANGE ||
        cert->height != state->height ||
        cert->target_round != state->round)
        return false;

    if (!round_change_certificate_value(
            cert, validators, validator_count,
            &cert_has_lock, &cert_value, &cert_locked_round))
        return false;

    if (cert_has_lock) {
        if (state->locked &&
            cert_locked_round == state->locked_round &&
            cert_value != state->locked_value)
            return false;

        if (!state->locked || cert_locked_round > state->locked_round) {
            state->locked = true;
            state->locked_round = cert_locked_round;
            state->locked_value = cert_value;
        }
    }

    (void)memset(state->prevote_seen, 0, sizeof(state->prevote_seen));
    (void)memset(state->precommit_seen, 0, sizeof(state->precommit_seen));
    (void)memset(state->prevote_value, 0, sizeof(state->prevote_value));
    (void)memset(state->precommit_value, 0, sizeof(state->precommit_value));

    state->proposal = 0U;
    state->phase = PHASE_PROPOSE;
    return true;
}

static bool certified_round_transition_test(void)
{
    const Validator validators[] = {
        { 40U, false }, { 20U, false }, { 20U, false }, { 20U, false }
    };
    ConsensusState state;
    RoundChangeCertificate cert;
    const RoundChangeMessage m0 = { 0U, 45U, 1U, true, 0U, 333U };
    const RoundChangeMessage m1 = { 1U, 45U, 1U, true, 0U, 333U };
    const RoundChangeMessage m2 = { 2U, 45U, 1U, false, 0U, 0U };
    consensus_init(&state, 45U);
    if (!consensus_propose(&state, 333U)) return false;
    if (!consensus_prevote(&state, 0U, 333U, 4U) ||
        !consensus_prevote(&state, 1U, 333U, 4U) ||
        !consensus_prevote(&state, 2U, 333U, 4U)) return false;
    if (!consensus_enter_precommit(&state, 333U, validators, 4U)) return false;
    if (!consensus_round_change(&state)) return false;
    round_change_certificate_init(&cert, 45U, 1U);
    if (!round_change_add(&cert, &m0, 4U) ||
        !round_change_add(&cert, &m1, 4U)) return false;
    if (consensus_start_next_round_certified(&state, &cert, validators, 4U)) return false;
    if (!round_change_add(&cert, &m2, 4U)) return false;
    if (!consensus_start_next_round_certified(&state, &cert, validators, 4U)) return false;
    return state.phase == PHASE_PROPOSE && state.locked &&
        state.locked_value == 333U && state.locked_round == 0U;
}

static bool round_change_null_input_test(void)
{
    RoundChangeCertificate cert;
    const Validator validators[] = { { 1U, false } };
    const RoundChangeMessage message = { 0U, 46U, 1U, false, 0U, 0U };
    ConsensusState state;
    bool has_lock = false;
    unsigned value = 0U;
    unsigned locked_round = 0U;

    round_change_certificate_init(NULL, 46U, 1U);
    round_change_certificate_init(&cert, 46U, 1U);

    if (round_change_add(NULL, &message, 1U)) return false;
    if (round_change_add(&cert, NULL, 1U)) return false;

    if (round_change_certificate_value(
            NULL, validators, 1U, &has_lock, &value, &locked_round))
        return false;

    if (round_change_certificate_value(
            &cert, NULL, 1U, &has_lock, &value, &locked_round))
        return false;

    consensus_init(&state, 46U);
    state.phase = PHASE_ROUND_CHANGE;
    state.round = 1U;

    if (consensus_start_next_round_certified(
            NULL, &cert, validators, 1U))
        return false;

    if (consensus_start_next_round_certified(
            &state, NULL, validators, 1U))
        return false;

    return true;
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
    if (!weighted_quorum_tests()) return false;
    validators[2].precommit = false;
    if (has_bft_quorum(validators, 3U)) return false;
    if (!conflicting_quorums_impossible_with_one_byzantine()) return false;
    if (!partition_and_restart_tests()) return false;
    if (!delayed_message_and_equivocation_tests()) return false;
    if (!state_machine_test()) return false;
    if (!round_change_lock_safety_test()) return false;
    if (!round_change_certificate_test()) return false;
    if (!weighted_round_change_certificate_test()) return false;
    if (!round_change_null_input_test()) return false;
    if (!certified_round_transition_test()) return false;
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
    (void)printf("PASS: round change preserves validator lock\n");
    (void)printf("PASS: round-change null input rejection\n");
    (void)printf("PASS: propose/prevote/precommit/finalize state transitions\n");
    (void)printf("NOTE: educational model only; no cryptography, networking, or production BFT.\n");
    return 0;
}
