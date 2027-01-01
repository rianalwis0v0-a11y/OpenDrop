#include "opendrop/awdl_backend.h"
#include <assert.h>
#include <string.h>
int main(void){od_awdl_capabilities_t c;
 assert(od_awdl_get_capabilities(NULL)==OD_AWDL_NOT_INITIALIZED);
 (void)od_awdl_get_capabilities(&c);
 assert(c.native_radio_backend==0);
 assert(c.frame_injection_available==0);
 assert(c.interface_control_available==0);
 assert(strstr(od_awdl_status_string(OD_AWDL_NOT_INITIALIZED),"not initialized")!=0);
 return 0;}
