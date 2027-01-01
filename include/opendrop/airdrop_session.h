#ifndef OPENDROP_AIRDROP_SESSION_H
#define OPENDROP_AIRDROP_SESSION_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef enum od_airdrop_session_state { OD_AIRDROP_IDLE=0,OD_AIRDROP_DISCOVERED,OD_AIRDROP_REQUESTED,OD_AIRDROP_APPROVED,OD_AIRDROP_REJECTED,OD_AIRDROP_EXPIRED,OD_AIRDROP_FAILED } od_airdrop_session_state_t;
typedef enum od_airdrop_session_result { OD_AIRDROP_SESSION_OK=0,OD_AIRDROP_SESSION_INVALID=-1,OD_AIRDROP_SESSION_BAD_STATE=-2,OD_AIRDROP_SESSION_EXPIRED=-3 } od_airdrop_session_result_t;
typedef struct od_airdrop_session { od_airdrop_session_state_t state;uint64_t request_id;uint64_t deadline_ms;uint8_t user_approved; } od_airdrop_session_t;
void od_airdrop_session_init(od_airdrop_session_t *session);
od_airdrop_session_result_t od_airdrop_session_discovered(od_airdrop_session_t *session,uint64_t request_id);
od_airdrop_session_result_t od_airdrop_session_ask(od_airdrop_session_t *session,uint64_t now_ms,uint64_t timeout_ms);
od_airdrop_session_result_t od_airdrop_session_approve(od_airdrop_session_t *session,uint64_t now_ms);
od_airdrop_session_result_t od_airdrop_session_reject(od_airdrop_session_t *session,uint64_t now_ms);
od_airdrop_session_result_t od_airdrop_session_check_expiry(od_airdrop_session_t *session,uint64_t now_ms);
#ifdef __cplusplus
}
#endif
#endif
