#pragma once
#include <jni.h>
#include <string>
#include <functional>

struct android_app;

class JniBridge {
public:
    using FileCallback = std::function<void(const std::string& uri)>;

    void init(android_app* app);

    void open_file_picker();
    void save_file_picker(const std::string& suggested_name);
    void show_keyboard();
    void hide_keyboard();

    std::string read_clipboard();
    void        write_clipboard(const std::string& text);

    void set_open_callback(FileCallback cb) { open_cb_ = std::move(cb); }
    void set_save_callback(FileCallback cb) { save_cb_ = std::move(cb); }

    // Called by JNI entry points
    void on_open_result(const std::string& uri);
    void on_save_result(const std::string& uri);

    using TextCallback = std::function<void(const std::string&)>;
    using KeyCallback  = std::function<void(int keycode, int meta)>;
    void set_text_callback(TextCallback cb) { text_cb_ = std::move(cb); }
    void set_key_callback (KeyCallback  cb) { key_cb_  = std::move(cb); }
    void on_text(const std::string& t) { if (text_cb_) text_cb_(t); }
    void on_key (int kc, int meta)     { if (key_cb_)  key_cb_(kc, meta); }

    // Insets written from Java thread, read from render thread (atomic enough for ints)
    void set_insets(int top, int bottom, int left, int right) {
        inset_top_ = top; inset_bottom_ = bottom;
        inset_left_ = left; inset_right_ = right;
    }
    void get_insets(int& top, int& bottom, int& left, int& right) const {
        top = inset_top_; bottom = inset_bottom_;
        left = inset_left_; right = inset_right_;
    }

private:
    android_app* app_  = nullptr;
    FileCallback open_cb_;
    FileCallback save_cb_;
    TextCallback text_cb_;
    KeyCallback  key_cb_;

    int inset_top_ = 0, inset_bottom_ = 0, inset_left_ = 0, inset_right_ = 0;

    JNIEnv* get_env();
    jobject get_activity();
    jclass  find_class(JNIEnv* env, const char* name);
};

JniBridge& jni_bridge();
