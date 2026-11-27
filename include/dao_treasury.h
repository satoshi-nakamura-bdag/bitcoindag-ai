#ifndef BDAG_DAO_TREASURY_H
#define BDAG_DAO_TREASURY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define DAO_CATEGORY_COUNT 5U
#define DAO_MAX_PROPOSALS 128U

typedef enum {
    DAO_GRANTS = 0,
    DAO_PROTOCOL = 1,
    DAO_SECURITY = 2,
    DAO_COMMUNITY = 3,
    DAO_EMERGENCY = 4
} DaoCategory;

typedef enum {
    DAO_PROPOSAL_EMPTY = 0,
    DAO_PROPOSAL_APPROVED = 1,
    DAO_PROPOSAL_EXECUTED = 2,
    DAO_PROPOSAL_CANCELLED = 3
} DaoProposalStatus;

typedef enum {
    DAO_OK = 0,
    DAO_ERR_ARGUMENT,
    DAO_ERR_CAPACITY,
    DAO_ERR_DUPLICATE,
    DAO_ERR_NOT_FOUND,
    DAO_ERR_STATE,
    DAO_ERR_PAUSED,
    DAO_ERR_TIMELOCK,
    DAO_ERR_FUNDS,
    DAO_ERR_CATEGORY_BUDGET,
    DAO_ERR_OVERFLOW,
    DAO_ERR_PAYLOAD_MISMATCH
} DaoResult;

typedef struct {
    uint64_t proposal_id;
    uint64_t recipient_id;
    uint64_t amount;
    uint64_t unlock_height;
    uint8_t payload_hash[32];
    DaoCategory category;
    DaoProposalStatus status;
} DaoProposal;

typedef struct {
    uint64_t balance;
    uint64_t committed;
    uint64_t paid_total;
    uint64_t category_budget[DAO_CATEGORY_COUNT];
    uint64_t category_committed[DAO_CATEGORY_COUNT];
    bool spending_paused;
    DaoProposal proposals[DAO_MAX_PROPOSALS];
    size_t proposal_count;
} DaoTreasury;

void dao_treasury_init(DaoTreasury *treasury,
                       uint64_t initial_balance,
                       const uint64_t category_budgets[DAO_CATEGORY_COUNT]);
DaoResult dao_treasury_set_pause(DaoTreasury *treasury, bool paused);
DaoResult dao_treasury_approve_proposal(DaoTreasury *treasury,
                                        uint64_t proposal_id,
                                        uint64_t recipient_id,
                                        uint64_t amount,
                                        DaoCategory category,
                                        uint64_t unlock_height,
                                        const uint8_t payload_hash[32]);
DaoResult dao_treasury_execute(DaoTreasury *treasury,
                               uint64_t proposal_id,
                               uint64_t recipient_id,
                               uint64_t current_height,
                               const uint8_t payload_hash[32]);
uint64_t dao_treasury_available(const DaoTreasury *treasury);

#endif
