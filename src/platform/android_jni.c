#include <jni.h>
#include "opendrop/awdl_backend.h"
#include "opendrop/share.h"

JNIEXPORT jstring JNICALL Java_org_opendrop_NativeBridge_nativeBuildInfo(
    JNIEnv *env, jclass cls)
{
    (void)cls;
    return (*env)->NewStringUTF(env,
        "OpenDrop C11 core; Apple AirDrop interoperability is experimental");
}

JNIEXPORT jstring JNICALL Java_org_opendrop_NativeBridge_nativeAwdlStatus(
    JNIEnv *env, jclass cls)
{
    od_awdl_capabilities_t caps;
    od_awdl_status_t status;
    (void)cls;
    status = od_awdl_get_capabilities(&caps);
    return (*env)->NewStringUTF(env, od_awdl_status_string(status));
}

JNIEXPORT jboolean JNICALL Java_org_opendrop_NativeBridge_nativeHasTlsServer(
    JNIEnv *env, jclass cls)
{
    (void)env;
    (void)cls;
#ifdef OPENDROP_HAVE_TLS_SERVER
    return JNI_TRUE;
#else
    return JNI_FALSE;
#endif
}

JNIEXPORT jboolean JNICALL Java_org_opendrop_NativeBridge_nativeValidateShare(
    JNIEnv *env, jclass cls, jint entry, jintArray types,
    jobjectArray names, jobjectArray mimes, jobjectArray values)
{
    od_share_bundle_t bundle;
    jsize count;
    jint *type_values;
    jsize i;
    int valid = 1;
    (void)cls;

    if (types == NULL || names == NULL || mimes == NULL || values == NULL)
        return JNI_FALSE;
    count = (*env)->GetArrayLength(env, types);
    if (count <= 0 || count > (jsize)OD_SHARE_MAX_ITEMS ||
        (*env)->GetArrayLength(env, names) != count ||
        (*env)->GetArrayLength(env, mimes) != count ||
        (*env)->GetArrayLength(env, values) != count)
        return JNI_FALSE;
    if ((*env)->ExceptionCheck(env)) return JNI_FALSE;

    type_values = (*env)->GetIntArrayElements(env, types, NULL);
    if (type_values == NULL) return JNI_FALSE;

    od_share_bundle_init(&bundle, entry == (jint)OD_SHARE_ENTRY_SYSTEM_SHARE
        ? OD_SHARE_ENTRY_SYSTEM_SHARE : OD_SHARE_ENTRY_APP);

    for (i = 0; i < count && valid; ++i) {
        jstring name = (jstring)(*env)->GetObjectArrayElement(env, names, i);
        jstring mime = (jstring)(*env)->GetObjectArrayElement(env, mimes, i);
        jstring value = (jstring)(*env)->GetObjectArrayElement(env, values, i);
        const char *name_utf = NULL;
        const char *mime_utf = NULL;
        const char *value_utf = NULL;

        if ((*env)->ExceptionCheck(env) || name == NULL || mime == NULL ||
            value == NULL) {
            valid = 0;
        } else {
            name_utf = (*env)->GetStringUTFChars(env, name, NULL);
            mime_utf = (*env)->GetStringUTFChars(env, mime, NULL);
            value_utf = (*env)->GetStringUTFChars(env, value, NULL);
            if (name_utf == NULL || mime_utf == NULL || value_utf == NULL ||
                od_share_bundle_add(&bundle,
                    (od_share_item_type_t)type_values[i], name_utf,
                    mime_utf, value_utf) != 0)
                valid = 0;
        }

        if (name_utf != NULL) (*env)->ReleaseStringUTFChars(env, name, name_utf);
        if (mime_utf != NULL) (*env)->ReleaseStringUTFChars(env, mime, mime_utf);
        if (value_utf != NULL) (*env)->ReleaseStringUTFChars(env, value, value_utf);
        if (name != NULL) (*env)->DeleteLocalRef(env, name);
        if (mime != NULL) (*env)->DeleteLocalRef(env, mime);
        if (value != NULL) (*env)->DeleteLocalRef(env, value);
    }

    (*env)->ReleaseIntArrayElements(env, types, type_values, JNI_ABORT);
    return valid ? JNI_TRUE : JNI_FALSE;
}
