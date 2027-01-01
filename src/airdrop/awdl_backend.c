#include "opendrop/awdl_backend.h"
#include <stddef.h>
od_awdl_status_t od_awdl_get_capabilities(od_awdl_capabilities_t *out){
 if(!out)return OD_AWDL_NOT_INITIALIZED;
 out->owl_core_linked=0;
#ifdef OPENDROP_HAVE_OWL_CORE
 out->owl_core_linked=1;
#endif
 out->native_radio_backend=0;
 out->frame_injection_available=0;
 out->interface_control_available=0;
 return out->owl_core_linked?OD_AWDL_NOT_INITIALIZED:OD_AWDL_NOT_BUILT;
}
const char *od_awdl_status_string(od_awdl_status_t s){
 switch(s){case OD_AWDL_AVAILABLE:return "available";case OD_AWDL_NOT_BUILT:return "OWL core not built";case OD_AWDL_UNSUPPORTED_PLATFORM:return "unsupported platform";case OD_AWDL_HARDWARE_UNAVAILABLE:return "compatible AWDL hardware unavailable";case OD_AWDL_NOT_INITIALIZED:return "AWDL radio backend not initialized";default:return "invalid AWDL status";}
}
