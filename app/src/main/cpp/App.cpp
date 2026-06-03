#include "App.h"
#include <android_native_app_glue.h>
#include <android/asset_manager.h>
#include <android/keycodes.h>
#include <android/log.h>
#include <android/native_window.h>
#include <ctime>

#define LOG_TAG "App"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,  LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

App::App(android_app* state) : state_(state) {
    state_->userData     = this;
    state_->onAppCmd     = on_app_cmd;
    state_->onInputEvent = on_input_event;

    jni_bridge().init(state_);
    file_io_.init(state_);

    jni_bridge().set_open_callback([this](const std::string& uri) {
        std::lock_guard<std::mutex> lk(uri_mutex_);
        open_uri_ = uri;
    });
    jni_bridge().set_save_callback([this](const std::string& uri) {
        std::lock_guard<std::mutex> lk(uri_mutex_);
        save_uri_ = uri;
    });
    jni_bridge().set_text_callback([this](const std::string& text) {
        if (text.empty()) return;
        { std::lock_guard<std::mutex> lk(input_mutex_);
          input_queue_.push_back({InputEvent::Char,
                                  static_cast<unsigned char>(text[0]), 0}); }
        ALooper_wake(state_->looper);   // wake render thread immediately
    });
    jni_bridge().set_key_callback([this](int keycode, int meta) {
        { std::lock_guard<std::mutex> lk(input_mutex_);
          input_queue_.push_back({InputEvent::Key, keycode, meta}); }
        ALooper_wake(state_->looper);   // wake render thread immediately
    });
}

App::~App() { term_display(); }

static float now_sec() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9f;
}

void App::run() {
    start_time_ = now_sec();

    while (true) {
        int events;
        android_poll_source* source;

        // Sleep up to 16 ms between frames; -1 when window not ready (blocks).
        // This avoids the busy-loop that previously pegged CPU to 100%.
        int timeout = running_ ? 16 : -1;
        while (ALooper_pollOnce(timeout, nullptr, &events, (void**)&source) >= 0) {
            if (source) source->process(state_, source);
            if (state_->destroyRequested) return;
            timeout = 0; // drain remaining events without further sleeping
        }

        std::string pending_open, pending_save;
        {
            std::lock_guard<std::mutex> lk(uri_mutex_);
            pending_open.swap(open_uri_);
            pending_save.swap(save_uri_);
        }
        if (!pending_open.empty()) {
            std::string content;
            if (file_io_.read_uri(pending_open, content)) {
                te_.load(content);
                LOGI("Loaded file, %zu chars", content.size());
            }
        }
        if (!pending_save.empty()) {
            std::string content = te_.text();
            if (file_io_.write_uri(pending_save, content))
                LOGI("Saved file, %zu chars", content.size());
            else
                LOGE("Save failed: %s", pending_save.c_str());
            te_.clear_modified();
        }

        if (running_)
            draw_frame();
    }
}

bool App::init_display() {
    LOGI("init_display: initializing Vulkan");
    try {
        vk_ = std::make_unique<VulkanState>();
        vk_->init(state_->window, state_->activity->assetManager);
    } catch (const std::exception& e) {
        LOGE("VulkanState::init failed: %s", e.what()); return false;
    }
    width_  = (int)vk_->width();
    height_ = (int)vk_->height();
    LOGI("Vulkan ready %dx%d", width_, height_);

    AAssetManager* am = state_->activity->assetManager;
    AAsset* asset = AAssetManager_open(am, "fonts/cmu_serif_roman.ttf", AASSET_MODE_BUFFER);
    if (!asset) { LOGE("Font asset not found"); return false; }
    size_t len = AAsset_getLength(asset);
    std::vector<uint8_t> buf(len);
    AAsset_read(asset, buf.data(), (off_t)len);
    AAsset_close(asset);

    font_ = std::make_unique<Font>();
    if (!font_->loadFromMemory(buf.data(), len)) {
        LOGE("Font::loadFromMemory failed"); return false;
    }
    LOGI("Font loaded (%zu bytes)", len);

    msdf_font_ = std::make_unique<MsdfFont>();
    if (msdf_font_->load(am, "fonts/font.msdf", "fonts/atlas.rgba")) {
        LOGI("MSDF font loaded (%ux%u)", msdf_font_->atlasW(), msdf_font_->atlasH());
        vk_->initMsdf(*msdf_font_);
    } else {
        LOGE("MSDF font load failed — falling back to curve renderer");
        msdf_font_.reset();
    }

    te_.init(vk_.get(), font_.get(), msdf_font_.get(), (uint32_t)width_, (uint32_t)height_);
    return true;
}

void App::term_display() {
    running_ = false;
    msdf_font_.reset();
    if (font_) { font_->destroy(); font_.reset(); }
    if (vk_)   { vk_->cleanup(); vk_.reset(); }
}

void App::drain_input() {
    std::vector<InputEvent> events;
    {
        std::lock_guard<std::mutex> lk(input_mutex_);
        events.swap(input_queue_);
    }
    for (const auto& ev : events) {
        if (ev.type == InputEvent::Char)
            te_.insert_char(static_cast<unsigned char>(ev.value));
        else if (ev.value != AKEYCODE_BACK)   // back is handled in on_input_event
            te_.dispatch_key(ev.value, ev.meta);
    }
}

void App::draw_frame() {
    drain_input();
    jni_bridge().get_insets(inset_top_, inset_bottom_, inset_left_, inset_right_);
    float t = now_sec() - start_time_;
    te_.draw(t, inset_top_, inset_bottom_);
}

void App::on_app_cmd(android_app* app, int32_t cmd) {
    App* self = (App*)app->userData;
    switch (cmd) {
        case APP_CMD_INIT_WINDOW:
            if (app->window && self->init_display()) self->running_ = true;
            break;
        case APP_CMD_TERM_WINDOW:
            self->term_display();
            break;
        case APP_CMD_GAINED_FOCUS: self->has_focus_ = true;  break;
        case APP_CMD_LOST_FOCUS:   self->has_focus_ = false; break;
        case APP_CMD_WINDOW_RESIZED:
        case APP_CMD_CONFIG_CHANGED:
            if (self->vk_)
                self->te_.resize((uint32_t)ANativeWindow_getWidth(app->window),
                                 (uint32_t)ANativeWindow_getHeight(app->window));
            break;
    }
}

int32_t App::on_input_event(android_app* app, AInputEvent* ev) {
    App* self = (App*)app->userData;
    int32_t type = AInputEvent_getType(ev);

    if (type == AINPUT_EVENT_TYPE_KEY) {
        int32_t keycode = AKeyEvent_getKeyCode(ev);
        if (keycode == AKEYCODE_BACK &&
            AKeyEvent_getAction(ev) == AKEY_EVENT_ACTION_DOWN) {
            jni_bridge().hide_keyboard();
            return 1;
        }
        if (self->te_.handle_key_event(ev)) return 1;
    }
    if (type == AINPUT_EVENT_TYPE_MOTION) {
        bool was_tap = false, want_open = false, want_save = false;
        bool consumed = self->te_.handle_touch_event(ev, was_tap, want_open, want_save);
        if (was_tap)   jni_bridge().show_keyboard();
        if (want_open) jni_bridge().open_file_picker();
        if (want_save) jni_bridge().save_file_picker("untitled.txt");
        return consumed ? 1 : 0;
    }
    return 0;
}
