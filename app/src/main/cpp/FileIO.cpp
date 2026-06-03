#include "FileIO.h"
#include <android_native_app_glue.h>
#include <android/log.h>
#include <jni.h>
#include <unistd.h>

#define LOG_TAG "FileIO"
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

void FileIO::init(android_app* app) { app_ = app; }

JNIEnv* FileIO::get_env() {
    JNIEnv* env = nullptr;
    app_->activity->vm->AttachCurrentThread(&env, nullptr);
    return env;
}

// Open a file descriptor for a content:// URI via ContentResolver
static int open_uri_fd(JNIEnv* env, jobject activity, const std::string& uri, const char* mode) {
    jclass uri_cls = env->FindClass("android/net/Uri");
    if (!uri_cls) { LOGE("Uri class not found"); return -1; }

    jmethodID parse = env->GetStaticMethodID(uri_cls, "parse",
                        "(Ljava/lang/String;)Landroid/net/Uri;");
    if (!parse) { LOGE("Uri.parse not found"); return -1; }

    jstring juri_str = env->NewStringUTF(uri.c_str());
    jobject juri = env->CallStaticObjectMethod(uri_cls, parse, juri_str);
    env->DeleteLocalRef(juri_str);
    if (!juri) { LOGE("Uri.parse returned null for: %s", uri.c_str()); return -1; }

    jclass activity_cls = env->GetObjectClass(activity);
    jmethodID get_cr = env->GetMethodID(activity_cls, "getContentResolver",
                        "()Landroid/content/ContentResolver;");
    if (!get_cr) { LOGE("getContentResolver method not found"); return -1; }

    jobject cr = env->CallObjectMethod(activity, get_cr);
    if (!cr) { LOGE("getContentResolver returned null"); return -1; }

    jclass cr_cls = env->GetObjectClass(cr);
    jstring jmode = env->NewStringUTF(mode);
    jmethodID open_fd = env->GetMethodID(cr_cls, "openFileDescriptor",
                         "(Landroid/net/Uri;Ljava/lang/String;)Landroid/os/ParcelFileDescriptor;");
    if (!open_fd) { LOGE("openFileDescriptor method not found"); env->DeleteLocalRef(jmode); return -1; }

    jobject pfd = env->CallObjectMethod(cr, open_fd, juri, jmode);
    env->DeleteLocalRef(jmode);
    env->DeleteLocalRef(juri);

    if (!pfd) { LOGE("openFileDescriptor returned null for %s", uri.c_str()); return -1; }

    jclass pfd_cls = env->GetObjectClass(pfd);
    jmethodID detach = env->GetMethodID(pfd_cls, "detachFd", "()I");
    int fd = env->CallIntMethod(pfd, detach);
    env->DeleteLocalRef(pfd);
    return fd;
}

bool FileIO::read_uri(const std::string& uri, std::string& out) {
    JNIEnv* env = get_env();
    int fd = open_uri_fd(env, app_->activity->clazz, uri, "r");
    if (fd < 0) return false;

    out.clear();
    char buf[4096];
    ssize_t n;
    while ((n = read(fd, buf, sizeof(buf))) > 0)
        out.append(buf, n);
    close(fd);
    return true;
}

bool FileIO::write_uri(const std::string& uri, const std::string& content) {
    JNIEnv* env = get_env();
    int fd = open_uri_fd(env, app_->activity->clazz, uri, "wt");
    if (fd < 0) return false;

    const char* p   = content.data();
    size_t      rem = content.size();
    while (rem > 0) {
        ssize_t n = write(fd, p, rem);
        if (n <= 0) { close(fd); return false; }
        p += n; rem -= n;
    }
    close(fd);
    return true;
}
