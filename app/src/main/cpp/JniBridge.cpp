#include "JniBridge.h"
#include <android_native_app_glue.h>
#include <android/log.h>

#define LOG_TAG "JniBridge"
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

static JniBridge g_bridge;
JniBridge& jni_bridge() { return g_bridge; }

void JniBridge::init(android_app* app) {
    app_ = app;
}

JNIEnv* JniBridge::get_env() {
    JNIEnv* env = nullptr;
    app_->activity->vm->AttachCurrentThread(&env, nullptr);
    return env;
}

jobject JniBridge::get_activity() {
    return app_->activity->clazz;
}

jclass JniBridge::find_class(JNIEnv* env, const char* name) {
    jclass cls = env->FindClass(name);
    if (!cls) LOGE("Class not found: %s", name);
    return cls;
}

void JniBridge::open_file_picker() {
    JNIEnv* env = get_env();
    jclass  cls = find_class(env, "com/textidor/BridgeHelper");
    if (!cls) return;
    jmethodID mid = env->GetStaticMethodID(cls, "openFilePicker", "(Landroid/app/Activity;)V");
    if (!mid) { LOGE("openFilePicker method not found"); return; }
    env->CallStaticVoidMethod(cls, mid, get_activity());
}

void JniBridge::save_file_picker(const std::string& suggested_name) {
    JNIEnv* env = get_env();
    jclass  cls = find_class(env, "com/textidor/BridgeHelper");
    if (!cls) return;
    jmethodID mid = env->GetStaticMethodID(cls, "saveFilePicker",
                                            "(Landroid/app/Activity;Ljava/lang/String;)V");
    if (!mid) { LOGE("saveFilePicker method not found"); return; }
    jstring jname = env->NewStringUTF(suggested_name.c_str());
    env->CallStaticVoidMethod(cls, mid, get_activity(), jname);
    env->DeleteLocalRef(jname);
}

std::string JniBridge::read_clipboard() {
    JNIEnv* env = get_env();
    jclass  cls = find_class(env, "com/textidor/BridgeHelper");
    if (!cls) return {};
    jmethodID mid = env->GetStaticMethodID(cls, "readClipboard",
                                            "(Landroid/content/Context;)Ljava/lang/String;");
    if (!mid) return {};
    jstring jstr = (jstring)env->CallStaticObjectMethod(cls, mid, get_activity());
    if (!jstr) return {};
    const char* cstr = env->GetStringUTFChars(jstr, nullptr);
    std::string result(cstr);
    env->ReleaseStringUTFChars(jstr, cstr);
    env->DeleteLocalRef(jstr);
    return result;
}

void JniBridge::show_keyboard() {
    JNIEnv* env = get_env();
    jclass  cls = env->GetObjectClass(get_activity());
    jmethodID mid = env->GetMethodID(cls, "showKeyboard", "()V");
    if (!mid) { LOGE("showKeyboard method not found"); return; }
    env->CallVoidMethod(get_activity(), mid);
}

void JniBridge::hide_keyboard() {
    JNIEnv* env = get_env();
    jclass  cls = env->GetObjectClass(get_activity());
    jmethodID mid = env->GetMethodID(cls, "hideKeyboard", "()V");
    if (!mid) { LOGE("hideKeyboard method not found"); return; }
    env->CallVoidMethod(get_activity(), mid);
}

void JniBridge::write_clipboard(const std::string& text) {
    JNIEnv* env = get_env();
    jclass  cls = find_class(env, "com/textidor/BridgeHelper");
    if (!cls) return;
    jmethodID mid = env->GetStaticMethodID(cls, "writeClipboard",
                                            "(Landroid/content/Context;Ljava/lang/String;)V");
    if (!mid) return;
    jstring jstr = env->NewStringUTF(text.c_str());
    env->CallStaticVoidMethod(cls, mid, get_activity(), jstr);
    env->DeleteLocalRef(jstr);
}

void JniBridge::on_open_result(const std::string& uri) {
    if (open_cb_) open_cb_(uri);
}

void JniBridge::on_save_result(const std::string& uri) {
    if (save_cb_) save_cb_(uri);
}

// JNI entry points called from MainActivity.java
extern "C" {

JNIEXPORT void JNICALL
Java_com_textidor_MainActivity_nativeOnOpenResult(JNIEnv* env, jobject /*thiz*/, jstring juri) {
    const char* uri = env->GetStringUTFChars(juri, nullptr);
    jni_bridge().on_open_result(uri);
    env->ReleaseStringUTFChars(juri, uri);
}

JNIEXPORT void JNICALL
Java_com_textidor_MainActivity_nativeOnSaveResult(JNIEnv* env, jobject /*thiz*/, jstring juri) {
    const char* uri = env->GetStringUTFChars(juri, nullptr);
    jni_bridge().on_save_result(uri);
    env->ReleaseStringUTFChars(juri, uri);
}

JNIEXPORT void JNICALL
Java_com_textidor_MainActivity_nativeChar(JNIEnv*, jobject, jint codepoint) {
    // codepoint is a Latin-1 value (32-255); deliver as single char
    char ch = static_cast<char>(codepoint & 0xFF);
    jni_bridge().on_text(std::string(1, ch));
}

JNIEXPORT void JNICALL
Java_com_textidor_MainActivity_nativeKey(JNIEnv*, jobject, jint keycode, jint meta) {
    jni_bridge().on_key(keycode, meta);
}

JNIEXPORT void JNICALL
Java_com_textidor_MainActivity_nativeSetInsets(JNIEnv*, jobject, jint top, jint bottom,
                                               jint left, jint right) {
    jni_bridge().set_insets(top, bottom, left, right);
}

} // extern "C"
