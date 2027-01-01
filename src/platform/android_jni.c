#include <jni.h>
#include "opendrop/awdl_backend.h"
JNIEXPORT jstring JNICALL Java_org_opendrop_NativeBridge_nativeBuildInfo(JNIEnv *env,jclass cls){
 (void)cls;return (*env)->NewStringUTF(env,"OpenDrop C11 core; Apple AirDrop interoperability is experimental");
}
JNIEXPORT jstring JNICALL Java_org_opendrop_NativeBridge_nativeAwdlStatus(JNIEnv *env,jclass cls){
 od_awdl_capabilities_t caps;od_awdl_status_t s;(void)cls;s=od_awdl_get_capabilities(&caps);
 return (*env)->NewStringUTF(env,od_awdl_status_string(s));
}
JNIEXPORT jboolean JNICALL Java_org_opendrop_NativeBridge_nativeHasTlsServer(JNIEnv *env,jclass cls){
 (void)env;(void)cls;
#ifdef OPENDROP_HAVE_TLS_SERVER
 return JNI_TRUE;
#else
 return JNI_FALSE;
#endif
}
