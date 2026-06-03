#pragma once
#include <string>
#include <jni.h>

struct android_app;

// Reads/writes files via ContentResolver (SAF URIs) through JNI.
class FileIO {
public:
    void init(android_app* app);

    // Read entire file into string. uri is a content:// URI string.
    bool read_uri(const std::string& uri, std::string& out_content);

    // Write string content to a content:// URI.
    bool write_uri(const std::string& uri, const std::string& content);

private:
    android_app* app_ = nullptr;

    JNIEnv* get_env();
};
