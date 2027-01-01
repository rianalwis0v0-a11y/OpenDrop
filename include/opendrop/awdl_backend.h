#ifndef OPENDROP_AWDL_BACKEND_H
#define OPENDROP_AWDL_BACKEND_H
#ifdef __cplusplus
extern "C" {
#endif
typedef enum od_awdl_status {
 OD_AWDL_AVAILABLE=0, OD_AWDL_NOT_BUILT=-1, OD_AWDL_UNSUPPORTED_PLATFORM=-2,
 OD_AWDL_HARDWARE_UNAVAILABLE=-3, OD_AWDL_NOT_INITIALIZED=-4
} od_awdl_status_t;
typedef struct od_awdl_capabilities {
 int owl_core_linked;
 int native_radio_backend;
 int frame_injection_available;
 int interface_control_available;
} od_awdl_capabilities_t;
/* Reports compiled capabilities only. Linking OWL does not mean a usable
 * AWDL radio exists; no frames are transmitted by this API. */
od_awdl_status_t od_awdl_get_capabilities(od_awdl_capabilities_t *out);
const char *od_awdl_status_string(od_awdl_status_t status);
#ifdef __cplusplus
}
#endif
#endif
