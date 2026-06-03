#pragma once
#include "vulkan_canvas_engine/app/src/main/cpp/text_editor.hh"
#include "vulkan_canvas_engine/app/src/main/cpp/vulkan_state.hh"
#include "vulkan_canvas_engine/vulkan_font_engine/app/src/main/cpp/font.hh"
#include "vulkan_canvas_engine/vulkan_font_engine/app/src/main/cpp/msdf.hh"
#include "JniBridge.h"
#include "FileIO.h"
#include <string>
#include <mutex>
#include <vector>
#include <memory>

struct android_app;

class App {
public:
    explicit App(android_app* state);
    ~App();
    void run();

private:
    android_app* state_     = nullptr;
    int          width_     = 0;
    int          height_    = 0;
    bool         running_   = false;
    bool         has_focus_ = false;

    std::unique_ptr<VulkanState> vk_;
    std::unique_ptr<Font>        font_;
    std::unique_ptr<MsdfFont>    msdf_font_;
    TextEditor                   te_;
    FileIO                       file_io_;

    float start_time_ = 0.f;

    int inset_top_    = 0;
    int inset_bottom_ = 0;
    int inset_left_   = 0;
    int inset_right_  = 0;

    std::mutex  uri_mutex_;
    std::string open_uri_;
    std::string save_uri_;

    // JNI-thread input queue → drained on render thread each frame
    struct InputEvent { enum Type { Char, Key } type; int value; int meta; };
    std::mutex              input_mutex_;
    std::vector<InputEvent> input_queue_;

    void drain_input();
    bool init_display();
    void term_display();
    void draw_frame();

    static void    on_app_cmd    (android_app* app, int32_t cmd);
    static int32_t on_input_event(android_app* app, AInputEvent* ev);
};
