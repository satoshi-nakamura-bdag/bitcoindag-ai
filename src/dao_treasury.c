#include "dao_treasury.h"

#include <string.h>

static DaoProposal *find_proposal(DaoTreasury *treasury, uint64_t id)
{
    size_t i;
    if (treasury == NULL || id == 0U) return NULL;
    for (i = 0U; i < DAO_MAX_PROPOSALS; ++i) {
        if (treasury->proposals[i].status != DAO_PROPOSAL_UNUSED &&
            treasury->proposals[i].id == id) {
            return &treasury->proposals[i];
        }
    }
    return NULL;
}

static bool valid_category(DaoCategory category)
{
    switch (category) {
    case DAO_CATEGORY_GRANTS:
    case DAO_CATEGORY_PROTOCOL:
    case DAO_CATEGORY_SECURITY:
    case DAO_CATEGORY_COMMUNITY:
    case DAO_CATEGORY_EMERGENCY:
        return true;
    default:
        return false;
    }
}

static bool valid_vote_choice(DaoVoteChoice choice)
{
    switch (choice) {
    case DAO_VOTE_FOR:
    case DAO_VOTE_AGAINST:
    case DAO_VOTE_ABSTAIN:
        return true;
    default:
        return false;
    }
}

static bool add_u64(uint64_t a, uint64_t b, uint64_t *out)
{
    if (out == NULL || UINT64_MAX - a < b) return false;
    *out = a + b;
    return true;
}

static bool mul_bps_at_least(uint64_t value, uint64_t bps, uint64_t total)
{
    /* Compare value/total >= bps/10000 without overflowing multiplication.
     * Decompose total into quotient/remainder to keep intermediate values bounded. */
    uint64_t q = total / 10000U;
    uint64_t r = total % 10000U;
    uint64_t threshold;
    uint64_t tail;
    if (bps > 10000U) return false;
    if (q != 0U && bps > UINT64_MAX / q) return false;
    threshold = q * bps;
    tail = (r * bps + 9999U) / 10000U;
    if (!add_u64(threshold, tail, &threshold)) return false;
    return value >= threshold;
}

void dao_treasury_init(DaoTreasury *treasury, uint64_t initial_balance)
{
    if (treasury == NULL) return;
    (void)memset(treasury, 0, sizeof(*treasury));
    treasury->balance = initial_balance;
    treasury->next_proposal_id = 1U;
}

bool dao_treasury_available(const DaoTreasury *treasury, uint64_t *available)
{
    if (treasury == NULL || available == NULL || treasury->committed > treasury->balance) {
        return false;
    }
    *available = treasury->balance - treasury->committed;
    return true;
}

bool dao_proposal_create(DaoTreasury *treasury,
                         uint64_t recipient_id,
                         uint64_t amount,
                         DaoCategory category,
                         uint64_t snapshot_total_power,
                         uint64_t quorum_bps,
                         uint64_t approval_bps,
                         uint64_t voting_end_height,
                         const uint8_t payload_hash[DAO_HASH_BYTES],
                         uint64_t *proposal_id)
{
    size_t i;
    uint64_t available;
    DaoProposal *p = NULL;
    if (treasury == NULL || payload_hash == NULL || proposal_id == NULL ||
        recipient_id == 0U || amount == 0U || snapshot_total_power == 0U ||
        !valid_category(category) || quorum_bps == 0U || quorum_bps > 10000U ||
        approval_bps == 0U || approval_bps > 10000U || voting_end_height == 0U ||
        treasury->next_proposal_id == 0U ||
        !dao_treasury_available(treasury, &available) || amount > available) {
        return false;
    }
    for (i = 0U; i < DAO_MAX_PROPOSALS; ++i) {
        if (treasury->proposals[i].status == DAO_PROPOSAL_UNUSED) {
            p = &treasury->proposals[i];
            break;
        }
    }
    if (p == NULL || treasury->next_proposal_id == UINT64_MAX) return false;

    (void)memset(p, 0, sizeof(*p));
    p->id = treasury->next_proposal_id++;
    (void)memcpy(p->payload_hash, payload_hash, DAO_HASH_BYTES);
    p->recipient_id = recipient_id;
    p->amount = amount;
    p->category = category;
    p->snapshot_total_power = snapshot_total_power;
    p->quorum_bps = quorum_bps;
    p->approval_bps = approval_bps;
    p->voting_end_height = voting_end_height;
    p->status = DAO_PROPOSAL_VOTING;
    *proposal_id = p->id;
    return true;
}

bool dao_vote_cast(DaoTreasury *treasury,
                   uint64_t proposal_id,
                   uint64_t voter_id,
                   uint64_t snapshot_power,
                   DaoVoteChoice choice,
                   uint64_t current_height)
{
    DaoProposal *p = find_proposal(treasury, proposal_id);
    uint64_t total_cast;
    size_t i;
    if (p == NULL || p->status != DAO_PROPOSAL_VOTING || voter_id == 0U ||
        snapshot_power == 0U || current_height > p->voting_end_height ||
        !valid_vote_choice(choice) || p->vote_count >= DAO_MAX_VOTES) {
        return false;
    }
    for (i = 0U; i < p->vote_count; ++i) {
        if (p->votes[i].voter_id == voter_id) return false;
    }
    if (!add_u64(p->votes_for, p->votes_against, &total_cast) ||
        !add_u64(total_cast, p->votes_abstain, &total_cast) ||
        snapshot_power > p->snapshot_total_power - total_cast) {
        return false;
    }
    if (choice == DAO_VOTE_FOR) {
        if (!add_u64(p->votes_for, snapshot_power, &p->votes_for)) return false;
    } else if (choice == DAO_VOTE_AGAINST) {
        if (!add_u64(p->votes_against, snapshot_power, &p->votes_against)) return false;
    } else {
        if (!add_u64(p->votes_abstain, snapshot_power, &p->votes_abstain)) return false;
    }
    p->votes[p->vote_count].voter_id = voter_id;
    p->votes[p->vote_count].power = snapshot_power;
    p->votes[p->vote_count].choice = choice;
    ++p->vote_count;
    return true;
}

bool dao_proposal_finalize(DaoTreasury *treasury,
                           uint64_t proposal_id,
                           uint64_t current_height,
                           uint64_t timelock_blocks)
{
    DaoProposal *p = find_proposal(treasury, proposal_id);
    uint64_t participating;
    uint64_t decisive;
    uint64_t new_commitment;
    uint64_t available;
    if (p == NULL || p->status != DAO_PROPOSAL_VOTING ||
        current_height <= p->voting_end_height || timelock_blocks == 0U ||
        !add_u64(p->votes_for, p->votes_against, &participating) ||
        !add_u64(participating, p->votes_abstain, &participating)) {
        return false;
    }

    if (!mul_bps_at_least(participating, p->quorum_bps, p->snapshot_total_power)) {
        p->status = DAO_PROPOSAL_REJECTED;
        return true;
    }
    if (!add_u64(p->votes_for, p->votes_against, &decisive) || decisive == 0U ||
        !mul_bps_at_least(p->votes_for, p->approval_bps, decisive)) {
        p->status = DAO_PROPOSAL_REJECTED;
        return true;
    }
    if (UINT64_MAX - current_height < timelock_blocks ||
        !dao_treasury_available(treasury, &available) || p->amount > available ||
        !add_u64(treasury->committed, p->amount, &new_commitment)) {
        p->status = DAO_PROPOSAL_REJECTED;
        return true;
    }
    treasury->committed = new_commitment;
    p->timelock_end_height = current_height + timelock_blocks;
    p->status = DAO_PROPOSAL_APPROVED_TIMELOCK;
    return true;
}

bool dao_treasury_execute(DaoTreasury *treasury,
                          uint64_t proposal_id,
                          uint64_t current_height)
{
    DaoProposal *p = find_proposal(treasury, proposal_id);
    uint64_t new_paid;
    if (treasury == NULL || p == NULL || treasury->spending_paused ||
        p->status != DAO_PROPOSAL_APPROVED_TIMELOCK || p->executed ||
        current_height < p->timelock_end_height || p->amount > treasury->balance ||
        p->amount > treasury->committed ||
        !add_u64(treasury->paid_total, p->amount, &new_paid)) {
        return false;
    }
    treasury->balance -= p->amount;
    treasury->committed -= p->amount;
    treasury->paid_total = new_paid;
    p->executed = true;
    p->status = DAO_PROPOSAL_EXECUTED;
    return true;
}

bool dao_treasury_set_pause(DaoTreasury *treasury, bool paused)
{
    if (treasury == NULL) return false;
    treasury->spending_paused = paused;
    return true;
}
