/* Android only: the glue between the Java side (FuryActivity, PlayMenu) and the game. The game's files themselves are found or copied
 * by main.cpp (Android/data/<package>/files, files/game imported by the launcher, or assets/fury of a build with the data). */
#include <SDL2/SDL.h>
#include <stdlib.h>
#include <string.h>
#include <jni.h>

/* ---------------------------------------------------------------- the drop-down menu (PlayMenu.java) */
Uint32 setting_event;                          /* registered by main.cpp after SDL_Init */
/* from Java's UI thread: handed to the game's thread as an event (video.hpp settingEvent) */
JNIEXPORT void JNICALL Java_org_furyport_fury_FuryActivity_nativeSetting(JNIEnv *env, jclass c, jstring key, jint value)
{
    (void)c;
    if (!setting_event || setting_event == (Uint32)-1) return;
    const char *k = (*env)->GetStringUTFChars(env, key, NULL);
    SDL_Event e;
    SDL_zero(e);
    e.type = setting_event;
    e.user.code = value;
    e.user.data1 = SDL_strdup(k);
    (*env)->ReleaseStringUTFChars(env, key, k);
    if (SDL_PushEvent(&e) != 1) SDL_free(e.user.data1);
}

/* The text drawn by Android itself in its own typeface (Roboto): FuryActivity.renderText returns {width, height, ARGB pixels ...} */
int android_render_text(const char *utf8, int size, int *w, int *h, Uint8 **alpha)
{
    JNIEnv *env = SDL_AndroidGetJNIEnv();
    jobject act = (jobject)SDL_AndroidGetActivity();
    jclass c = (*env)->GetObjectClass(env, act);
    jmethodID m = (*env)->GetMethodID(env, c, "renderText", "(Ljava/lang/String;I)[I");
    int ok = 0;
    if (m) {
        jstring js = (*env)->NewStringUTF(env, utf8);
        jintArray arr = (jintArray)(*env)->CallObjectMethod(env, act, m, js, (jint)size);
        if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
        else if (arr) {
            jsize n = (*env)->GetArrayLength(env, arr);
            jint *p = (*env)->GetIntArrayElements(env, arr, NULL);
            if (n > 2 && p[0] > 0 && p[1] > 0 && (long)p[0] * p[1] == n - 2 && (*alpha = malloc((size_t)(n - 2)))) {
                for (jsize i = 2; i < n; i++) (*alpha)[i - 2] = (Uint8)((unsigned)p[i] >> 24);
                *w = p[0]; *h = p[1]; ok = 1;
            }
            (*env)->ReleaseIntArrayElements(env, arr, p, JNI_ABORT);
            (*env)->DeleteLocalRef(env, arr);
        }
        (*env)->DeleteLocalRef(env, js);
    }
    (*env)->DeleteLocalRef(env, c);
    (*env)->DeleteLocalRef(env, act);
    return ok;
}

void android_open_menu(void)
{
    JNIEnv *env = SDL_AndroidGetJNIEnv();
    jobject act = (jobject)SDL_AndroidGetActivity();
    jclass c = (*env)->GetObjectClass(env, act);
    jmethodID m = (*env)->GetMethodID(env, c, "openMenu", "()V");
    if (m) (*env)->CallVoidMethod(env, act, m);
    if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
    (*env)->DeleteLocalRef(env, c);
    (*env)->DeleteLocalRef(env, act);
}
