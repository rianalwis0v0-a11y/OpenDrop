#include "opendrop/airdrop_session.h"
#include <assert.h>
int main(void){od_airdrop_session_t s;od_airdrop_session_init(&s);
 assert(od_airdrop_session_discovered(&s,42)==OD_AIRDROP_SESSION_OK);
 assert(od_airdrop_session_ask(&s,100,5000)==OD_AIRDROP_SESSION_OK);
 assert(od_airdrop_session_approve(&s,5099)==OD_AIRDROP_SESSION_OK);
 assert(s.state==OD_AIRDROP_APPROVED&&s.user_approved);
 od_airdrop_session_init(&s);assert(od_airdrop_session_discovered(&s,9)==OD_AIRDROP_SESSION_OK);
 assert(od_airdrop_session_ask(&s,100,10)==OD_AIRDROP_SESSION_OK);
 assert(od_airdrop_session_approve(&s,110)==OD_AIRDROP_SESSION_EXPIRED);
 assert(s.state==OD_AIRDROP_EXPIRED);
 od_airdrop_session_init(&s);assert(od_airdrop_session_discovered(&s,2)==OD_AIRDROP_SESSION_OK);
 assert(od_airdrop_session_ask(&s,1,10)==OD_AIRDROP_SESSION_OK);
 assert(od_airdrop_session_reject(&s,2)==OD_AIRDROP_SESSION_OK);
 assert(s.state==OD_AIRDROP_REJECTED);return 0;}
