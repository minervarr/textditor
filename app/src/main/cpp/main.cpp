#include <android_native_app_glue.h>
#include <android/log.h>
#include "App.h"

void android_main(android_app* state) {
    __android_log_print(ANDROID_LOG_ERROR, "TEXTIDOR", "=== android_main START ===");
    App app(state);
    __android_log_print(ANDROID_LOG_ERROR, "TEXTIDOR", "=== App constructed, entering run() ===");
    app.run();
    __android_log_print(ANDROID_LOG_ERROR, "TEXTIDOR", "=== android_main EXIT ===");
}
