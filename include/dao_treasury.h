#ifndef BDAG_DAO_TREASURY_H
#define BDAG_DAO_TREASURY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define DAO_CATEGORY_COUNT 5U
#define DAO_MAX_PROPOSALS 128U
#define DAO_MAX_VOTES 256U
#define DAO_HASH_BYTES 32U

typedef enum {
    DAO_CATEGORY_GRANTS = 0,
    DAO_CATEGORY_PROTOCOL = 1,
    DAO_CATEGORY_SECURITY = 2,
    DAO_CATEGORY_COMMUNITY = 3,
    DAO_CATEGORY_EMERGENCY = 4
} DaoCategory;

typedef enum {
    DAO_VOTE_FOR = 0,
    DAO_VOTE_AGAINST = 1,
    DAO_VOTE_ABSTAIN = 2
} DaoVoteChoice;

typedef enum {
    DAO_PROPOSAL_UNUSED = 0,
    DAO_PROPOSAL_VOTING,
    DAO_PROPOSAL_REJECTED,
    DAO_PROPOSAL_APPROVED_TIMELOCK,
    DAO_PROPOSAL_EXECUTED
} DaoProposalStatus;

typedef struct {
    uint64_t voter_id;
    uint64_t power;
    DaoVoteChoice choice;
} DaoVoteRecord;

typedef struct {
    uint64_t id;
    uint8_t payload_hash[DAO_HASH_BYTES];
    uint64_t recipient_id;
    uint64_t amount;
    DaoCategory category;
    uint64_t snapshot_total_power;
    uint64_t quorum_bps;
    uint64_t approval_bps;
    uint64_t voting_end_height;
    uint64_t timelock_end_height;
    uint64_t votes_for;
    uint64_t votes_against;
    uint64_t votes_abstain;
    DaoVoteRecord votes[DAO_MAX_VOTES];
    size_t vote_count;
    DaoProposalStatus status;
    bool executed;
} DaoProposal;

typedef struct {
    uint64_t balance;
    uint64_t committed;
    uint64_t paid_total;
    uint64_t next_proposal_id;
    bool spending_paused;
    DaoProposal proposals[DAO_MAX_PROPOSALS];
} DaoTreasury;

void dao_treasury_init(DaoTreasury *treasury, uint64_t initial_balance);
bool dao_treasury_available(const DaoTreasury *treasury, uint64_t *available);
bool dao_proposal_create(DaoTreasury *treasury,
                         uint64_t recipient_id,
                         uint64_t amount,
                         DaoCategory category,
                         uint64_t snapshot_total_power,
                         uint64_t quorum_bps,
                         uint64_t approval_bps,
                         uint64_t voting_end_height,
                         const uint8_t payload_hash[DAO_HASH_BYTES],
                         uint64_t *proposal_id);
bool dao_vote_cast(DaoTreasury *treasury,
                   uint64_t proposal_id,
                   uint64_t voter_id,
                   uint64_t snapshot_power,
                   DaoVoteChoice choice,
                   uint64_t current_height);
bool dao_proposal_finalize(DaoTreasury *treasury,
                           uint64_t proposal_id,
                           uint64_t current_height,
                           uint64_t timelock_blocks);
bool dao_treasury_execute(DaoTreasury *treasury,
                          uint64_t proposal_id,
                          uint64_t current_height);
bool dao_treasury_set_pause(DaoTreasury *treasury, bool paused);

#endif
