#include <jni.h>
#include <link.h>
#include <android/log.h>
#include <filesystem>
#include <dlfcn.h>
#include<stdio.h>
#include<string.h>
#include <cstdint>
#include <cerrno>
#include <atomic>
#include <string>
#include <fcntl.h>
#include <sys/syscall.h>
#include <unistd.h>
#include "imgui.h"
#include "imgui_sw.hpp"
#include <unordered_map>
#include <linux/memfd.h>
#include "sdk/imgui.h"
#ifndef MFD_CLOEXEC
#define MFD_CLOEXEC 0x0001U
#endif
#define ZTAG "Znml-ImGui"
#define LOG(...) __android_log_print(ANDROID_LOG_INFO, ZTAG, __VA_ARGS__)
std::unordered_map<std::string, void(*)()> draw_funcs;
bool IS_DISPLAY = false,IS_INITIALIZED = false,IS_JAVA_BRIDGE_INITIALIZED = false;     
uint32_t* buf = nullptr;
int width,height;
int api_fd = -1;
float ui_scale = 1.0f;
float font_scale = 1.0f;

static char g_kb_buf[2][256];
static std::atomic<int> g_kb_ready{-1};
static int g_kb_write = 0;

namespace JavaBridge {
    JavaVM* jvm = nullptr;
    JNIEnv* env = nullptr;
    jclass bridgeClass = nullptr;
    jobject self = nullptr;
    //Functions
    jmethodID nativeKeyboardCallback = nullptr;
}

extern "C" {
    char* z_imgui_set_window(char* id,void (*on_draw)(void)){
        draw_funcs.emplace(std::string(id),on_draw);
        return id;
    }
    void z_imgui_remove_window(char* id){
        draw_funcs.erase(std::string(id));
    }
    bool z_call_system_keyboard() {
        if (JavaBridge::nativeKeyboardCallback && JavaBridge::env && JavaBridge::self) {
            JavaBridge::env->CallVoidMethod(JavaBridge::self, JavaBridge::nativeKeyboardCallback);
            return true;
        }
        return false;
    }
    const char* z_get_system_keyboard_text() {
        int idx = g_kb_ready.load(std::memory_order_acquire);
        if (idx < 0) return nullptr;
        thread_local char copy[256];
        memcpy(copy, g_kb_buf[idx], sizeof(copy));
        return copy;
    }
}        
static int memfd(char* name, unsigned int flags) {
    #if __ANDROID_API__ >= 30
    return memfd_create(name, flags);
    #else
    return (int)syscall(__NR_memfd_create, name, flags);
    #endif
}
void render() {
    if(!IS_DISPLAY) return;
    memset(buf, 0, width * height * sizeof(uint32_t));
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2((float)width, (float)height);
    io.DeltaTime = 1.0f / 60.0f;
    ImGui::NewFrame();
    for (const auto& pair : draw_funcs) {
        ImGui::Begin(pair.first.c_str());
        pair.second();
        ImGui::End();
    }
    ImGui::Render();
    imgui_sw::paint_imgui(buf, ImGui::GetDrawData());
}
void init_imgui(){
    ImGui::CreateContext();
    imgui_sw::bind_imgui_painting();

    ImGuiIO& io = ImGui::GetIO();

    ImFontConfig font_cfg;
    font_cfg.SizePixels = 13.0f * font_scale;
    io.Fonts->AddFontDefaultVector(&font_cfg);
    io.Fonts->Build();

    ImGui::GetStyle().ScaleAllSizes(ui_scale);

    // unsigned char* pixels = nullptr;
    // int fw = 0, fh = 0;
    // io.Fonts->GetTexDataAsRGBA32(&pixels, &fw, &fh);
    // io.Fonts->SetTexID((ImTextureID)(intptr_t)1);
}

void build_api_function_table(z_imgui_api_t* api_table) {
    if (api_table == nullptr) {
        LOG("build_api_function_table: API table is null");
        return;
    }

    api_table->magic = Z_IMGUI_MAGIC;
    api_table->z_imgui_set_window = &z_imgui_set_window;
    api_table->z_imgui_remove_window = &z_imgui_remove_window;
    api_table->z_call_system_keyboard = &z_call_system_keyboard;
    api_table->get_system_keyboard_text = &z_get_system_keyboard_text;
#define Z_IMGUI_BIND(field, function) \
    api_table->field = reinterpret_cast<decltype(api_table->field)>(function)

    api_table->begin_child = +[](const char* id, const z_imgui_vec2_t* size, int32_t child_flags, int32_t window_flags) {
        return ImGui::BeginChild(id, size ? ImVec2(size->x, size->y) : ImVec2(0.0f, 0.0f), child_flags, window_flags);
    };
    api_table->begin_child_id = +[](uint32_t id, const z_imgui_vec2_t* size, int32_t child_flags, int32_t window_flags) {
        return ImGui::BeginChild(static_cast<ImGuiID>(id), size ? ImVec2(size->x, size->y) : ImVec2(0.0f, 0.0f), child_flags, window_flags);
    };
    Z_IMGUI_BIND(end_child, &ImGui::EndChild);

    Z_IMGUI_BIND(separator, &ImGui::Separator);
    Z_IMGUI_BIND(same_line, &ImGui::SameLine);
    Z_IMGUI_BIND(new_line, &ImGui::NewLine);
    Z_IMGUI_BIND(spacing, &ImGui::Spacing);
    api_table->dummy = +[](const z_imgui_vec2_t* size) {
        ImGui::Dummy(size ? ImVec2(size->x, size->y) : ImVec2(0.0f, 0.0f));
    };
    Z_IMGUI_BIND(indent, &ImGui::Indent);
    Z_IMGUI_BIND(unindent, &ImGui::Unindent);
    Z_IMGUI_BIND(begin_group, &ImGui::BeginGroup);
    Z_IMGUI_BIND(end_group, &ImGui::EndGroup);
    Z_IMGUI_BIND(align_text_to_frame_padding, &ImGui::AlignTextToFramePadding);

    Z_IMGUI_BIND(text_unformatted, &ImGui::TextUnformatted);
    Z_IMGUI_BIND(text, &ImGui::Text);
    Z_IMGUI_BIND(text_v, &ImGui::TextV);
    Z_IMGUI_BIND(text_colored, &ImGui::TextColored);
    Z_IMGUI_BIND(text_colored_v, &ImGui::TextColoredV);
    Z_IMGUI_BIND(text_disabled, &ImGui::TextDisabled);
    Z_IMGUI_BIND(text_disabled_v, &ImGui::TextDisabledV);
    Z_IMGUI_BIND(text_wrapped, &ImGui::TextWrapped);
    Z_IMGUI_BIND(text_wrapped_v, &ImGui::TextWrappedV);
    Z_IMGUI_BIND(label_text, &ImGui::LabelText);
    Z_IMGUI_BIND(label_text_v, &ImGui::LabelTextV);
    Z_IMGUI_BIND(bullet_text, &ImGui::BulletText);
    Z_IMGUI_BIND(bullet_text_v, &ImGui::BulletTextV);
    Z_IMGUI_BIND(separator_text, &ImGui::SeparatorText);

    api_table->button = +[](const char* label, const z_imgui_vec2_t* size) {
        return ImGui::Button(label, size ? ImVec2(size->x, size->y) : ImVec2(0.0f, 0.0f));
    };
    Z_IMGUI_BIND(small_button, &ImGui::SmallButton);
    api_table->invisible_button = +[](const char* id, const z_imgui_vec2_t* size, int32_t flags) {
        return ImGui::InvisibleButton(id, size ? ImVec2(size->x, size->y) : ImVec2(0.0f, 0.0f), flags);
    };
    Z_IMGUI_BIND(arrow_button, &ImGui::ArrowButton);
    Z_IMGUI_BIND(checkbox, &ImGui::Checkbox);
    Z_IMGUI_BIND(checkbox_flags_int, static_cast<bool (*)(const char*, int*, int)>(&ImGui::CheckboxFlags));
    Z_IMGUI_BIND(checkbox_flags_uint, static_cast<bool (*)(const char*, unsigned int*, unsigned int)>(&ImGui::CheckboxFlags));
    Z_IMGUI_BIND(radio_button, static_cast<bool (*)(const char*, bool)>(&ImGui::RadioButton));
    Z_IMGUI_BIND(radio_button_int, static_cast<bool (*)(const char*, int*, int)>(&ImGui::RadioButton));
    api_table->progress_bar = +[](float fraction, const z_imgui_vec2_t* size, const char* overlay) {
        ImGui::ProgressBar(fraction, size ? ImVec2(size->x, size->y) : ImVec2(-FLT_MIN, 0.0f), overlay);
    };
    Z_IMGUI_BIND(bullet, &ImGui::Bullet);
    Z_IMGUI_BIND(text_link, &ImGui::TextLink);
    Z_IMGUI_BIND(text_link_open_url, &ImGui::TextLinkOpenURL);

    Z_IMGUI_BIND(begin_combo, &ImGui::BeginCombo);
    Z_IMGUI_BIND(end_combo, &ImGui::EndCombo);
    Z_IMGUI_BIND(combo_items, static_cast<bool (*)(const char*, int*, const char* const[], int, int)>(&ImGui::Combo));
    Z_IMGUI_BIND(combo_zero_separated, static_cast<bool (*)(const char*, int*, const char*, int)>(&ImGui::Combo));
    Z_IMGUI_BIND(combo_getter, static_cast<bool (*)(const char*, int*, const char* (*)(void*, int), void*, int, int)>(&ImGui::Combo));

    Z_IMGUI_BIND(drag_float, &ImGui::DragFloat);
    Z_IMGUI_BIND(drag_float2, &ImGui::DragFloat2);
    Z_IMGUI_BIND(drag_float3, &ImGui::DragFloat3);
    Z_IMGUI_BIND(drag_float4, &ImGui::DragFloat4);
    Z_IMGUI_BIND(drag_float_range2, &ImGui::DragFloatRange2);
    Z_IMGUI_BIND(drag_int, &ImGui::DragInt);
    Z_IMGUI_BIND(drag_int2, &ImGui::DragInt2);
    Z_IMGUI_BIND(drag_int3, &ImGui::DragInt3);
    Z_IMGUI_BIND(drag_int4, &ImGui::DragInt4);
    Z_IMGUI_BIND(drag_int_range2, &ImGui::DragIntRange2);
    Z_IMGUI_BIND(drag_scalar, &ImGui::DragScalar);
    Z_IMGUI_BIND(drag_scalar_n, &ImGui::DragScalarN);

    Z_IMGUI_BIND(slider_float, &ImGui::SliderFloat);
    Z_IMGUI_BIND(slider_float2, &ImGui::SliderFloat2);
    Z_IMGUI_BIND(slider_float3, &ImGui::SliderFloat3);
    Z_IMGUI_BIND(slider_float4, &ImGui::SliderFloat4);
    Z_IMGUI_BIND(slider_angle, &ImGui::SliderAngle);
    Z_IMGUI_BIND(slider_int, &ImGui::SliderInt);
    Z_IMGUI_BIND(slider_int2, &ImGui::SliderInt2);
    Z_IMGUI_BIND(slider_int3, &ImGui::SliderInt3);
    Z_IMGUI_BIND(slider_int4, &ImGui::SliderInt4);
    Z_IMGUI_BIND(slider_scalar, &ImGui::SliderScalar);
    Z_IMGUI_BIND(slider_scalar_n, &ImGui::SliderScalarN);
    api_table->vslider_float = +[](const char* label, const z_imgui_vec2_t* size, float* value, float min_value, float max_value, const char* format, int32_t flags) {
        return ImGui::VSliderFloat(label, size ? ImVec2(size->x, size->y) : ImVec2(0.0f, 0.0f), value, min_value, max_value, format, flags);
    };
    api_table->vslider_int = +[](const char* label, const z_imgui_vec2_t* size, int* value, int min_value, int max_value, const char* format, int32_t flags) {
        return ImGui::VSliderInt(label, size ? ImVec2(size->x, size->y) : ImVec2(0.0f, 0.0f), value, min_value, max_value, format, flags);
    };
    api_table->vslider_scalar = +[](const char* label, const z_imgui_vec2_t* size, int32_t data_type, void* data, const void* min_value, const void* max_value, const char* format, int32_t flags) {
        return ImGui::VSliderScalar(label, size ? ImVec2(size->x, size->y) : ImVec2(0.0f, 0.0f), data_type, data, min_value, max_value, format, flags);
    };

    Z_IMGUI_BIND(input_text, &ImGui::InputText);
    Z_IMGUI_BIND(input_text_multiline, static_cast<bool (*)(const char*, char*, size_t, const ImVec2&, ImGuiInputTextFlags, ImGuiInputTextCallback, void*)>(&ImGui::InputTextMultiline));
    Z_IMGUI_BIND(input_text_with_hint, &ImGui::InputTextWithHint);
    Z_IMGUI_BIND(input_float, &ImGui::InputFloat);
    Z_IMGUI_BIND(input_float2, &ImGui::InputFloat2);
    Z_IMGUI_BIND(input_float3, &ImGui::InputFloat3);
    Z_IMGUI_BIND(input_float4, &ImGui::InputFloat4);
    Z_IMGUI_BIND(input_int, &ImGui::InputInt);
    Z_IMGUI_BIND(input_int2, &ImGui::InputInt2);
    Z_IMGUI_BIND(input_int3, &ImGui::InputInt3);
    Z_IMGUI_BIND(input_int4, &ImGui::InputInt4);
    Z_IMGUI_BIND(input_double, &ImGui::InputDouble);
    Z_IMGUI_BIND(input_scalar, &ImGui::InputScalar);
    Z_IMGUI_BIND(input_scalar_n, &ImGui::InputScalarN);

    Z_IMGUI_BIND(color_edit3, &ImGui::ColorEdit3);
    Z_IMGUI_BIND(color_edit4, &ImGui::ColorEdit4);
    Z_IMGUI_BIND(color_picker3, &ImGui::ColorPicker3);
    Z_IMGUI_BIND(color_picker4, &ImGui::ColorPicker4);
    Z_IMGUI_BIND(color_button, &ImGui::ColorButton);

    Z_IMGUI_BIND(tree_node, static_cast<bool (*)(const char*)>(&ImGui::TreeNode));
    Z_IMGUI_BIND(tree_node_fmt, static_cast<bool (*)(const char*, const char*, ...)>(&ImGui::TreeNode));
    Z_IMGUI_BIND(tree_node_fmt_v, static_cast<bool (*)(const char*, const char*, va_list)>(&ImGui::TreeNodeV));
    Z_IMGUI_BIND(tree_node_ptr_fmt, static_cast<bool (*)(const void*, const char*, ...)>(&ImGui::TreeNode));
    Z_IMGUI_BIND(tree_node_ptr_fmt_v, static_cast<bool (*)(const void*, const char*, va_list)>(&ImGui::TreeNodeV));
    Z_IMGUI_BIND(tree_node_ex, static_cast<bool (*)(const char*, ImGuiTreeNodeFlags)>(&ImGui::TreeNodeEx));
    Z_IMGUI_BIND(tree_node_ex_fmt, static_cast<bool (*)(const char*, ImGuiTreeNodeFlags, const char*, ...)>(&ImGui::TreeNodeEx));
    Z_IMGUI_BIND(tree_node_ex_fmt_v, static_cast<bool (*)(const char*, ImGuiTreeNodeFlags, const char*, va_list)>(&ImGui::TreeNodeExV));
    Z_IMGUI_BIND(tree_node_ex_ptr_fmt, static_cast<bool (*)(const void*, ImGuiTreeNodeFlags, const char*, ...)>(&ImGui::TreeNodeEx));
    Z_IMGUI_BIND(tree_node_ex_ptr_fmt_v, static_cast<bool (*)(const void*, ImGuiTreeNodeFlags, const char*, va_list)>(&ImGui::TreeNodeExV));
    Z_IMGUI_BIND(tree_push, static_cast<void (*)(const char*)>(&ImGui::TreePush));
    Z_IMGUI_BIND(tree_push_ptr, static_cast<void (*)(const void*)>(&ImGui::TreePush));
    Z_IMGUI_BIND(tree_pop, &ImGui::TreePop);
    Z_IMGUI_BIND(get_tree_node_to_label_spacing, &ImGui::GetTreeNodeToLabelSpacing);
    Z_IMGUI_BIND(collapsing_header, static_cast<bool (*)(const char*, ImGuiTreeNodeFlags)>(&ImGui::CollapsingHeader));
    Z_IMGUI_BIND(collapsing_header_visible, static_cast<bool (*)(const char*, bool*, ImGuiTreeNodeFlags)>(&ImGui::CollapsingHeader));
    Z_IMGUI_BIND(set_next_item_open, &ImGui::SetNextItemOpen);
    Z_IMGUI_BIND(set_next_item_storage_id, &ImGui::SetNextItemStorageID);
    Z_IMGUI_BIND(tree_node_get_open, &ImGui::TreeNodeGetOpen);

    Z_IMGUI_BIND(selectable, static_cast<bool (*)(const char*, bool, ImGuiSelectableFlags, const ImVec2&)>(&ImGui::Selectable));
    Z_IMGUI_BIND(selectable_ptr, static_cast<bool (*)(const char*, bool*, ImGuiSelectableFlags, const ImVec2&)>(&ImGui::Selectable));
    Z_IMGUI_BIND(begin_multi_select, &ImGui::BeginMultiSelect);
    Z_IMGUI_BIND(end_multi_select, &ImGui::EndMultiSelect);
    Z_IMGUI_BIND(set_next_item_selection_user_data, &ImGui::SetNextItemSelectionUserData);
    Z_IMGUI_BIND(is_item_toggled_selection, &ImGui::IsItemToggledSelection);

    api_table->begin_list_box = +[](const char* label, const z_imgui_vec2_t* size) {
        return ImGui::BeginListBox(label, size ? ImVec2(size->x, size->y) : ImVec2(0.0f, 0.0f));
    };
    Z_IMGUI_BIND(end_list_box, &ImGui::EndListBox);
    Z_IMGUI_BIND(list_box_items, static_cast<bool (*)(const char*, int*, const char* const[], int, int)>(&ImGui::ListBox));
    Z_IMGUI_BIND(list_box_getter, static_cast<bool (*)(const char*, int*, const char* (*)(void*, int), void*, int, int)>(&ImGui::ListBox));
    api_table->plot_lines = +[](const char* label, const float* values, int values_count, int values_offset, const char* overlay, float scale_min, float scale_max, const z_imgui_vec2_t* graph_size, int stride) {
        ImGui::PlotLines(label, values, values_count, values_offset, overlay, scale_min, scale_max,
            graph_size ? ImVec2(graph_size->x, graph_size->y) : ImVec2(0.0f, 0.0f), stride);
    };
    api_table->plot_lines_getter = +[](const char* label, z_imgui_plot_getter_t getter, void* user_data, int values_count, int values_offset, const char* overlay, float scale_min, float scale_max, const z_imgui_vec2_t* graph_size) {
        ImGui::PlotLines(label, getter, user_data, values_count, values_offset, overlay, scale_min, scale_max,
            graph_size ? ImVec2(graph_size->x, graph_size->y) : ImVec2(0.0f, 0.0f));
    };
    api_table->plot_histogram = +[](const char* label, const float* values, int values_count, int values_offset, const char* overlay, float scale_min, float scale_max, const z_imgui_vec2_t* graph_size, int stride) {
        ImGui::PlotHistogram(label, values, values_count, values_offset, overlay, scale_min, scale_max,
            graph_size ? ImVec2(graph_size->x, graph_size->y) : ImVec2(0.0f, 0.0f), stride);
    };
    api_table->plot_histogram_getter = +[](const char* label, z_imgui_plot_getter_t getter, void* user_data, int values_count, int values_offset, const char* overlay, float scale_min, float scale_max, const z_imgui_vec2_t* graph_size) {
        ImGui::PlotHistogram(label, getter, user_data, values_count, values_offset, overlay, scale_min, scale_max,
            graph_size ? ImVec2(graph_size->x, graph_size->y) : ImVec2(0.0f, 0.0f));
    };
    Z_IMGUI_BIND(value_bool, static_cast<void (*)(const char*, bool)>(&ImGui::Value));
    Z_IMGUI_BIND(value_int, static_cast<void (*)(const char*, int)>(&ImGui::Value));
    Z_IMGUI_BIND(value_uint, static_cast<void (*)(const char*, unsigned int)>(&ImGui::Value));
    Z_IMGUI_BIND(value_float, static_cast<void (*)(const char*, float, const char*)>(&ImGui::Value));

    Z_IMGUI_BIND(begin_menu_bar, &ImGui::BeginMenuBar);
    Z_IMGUI_BIND(end_menu_bar, &ImGui::EndMenuBar);
    Z_IMGUI_BIND(begin_main_menu_bar, &ImGui::BeginMainMenuBar);
    Z_IMGUI_BIND(end_main_menu_bar, &ImGui::EndMainMenuBar);
    Z_IMGUI_BIND(begin_menu, &ImGui::BeginMenu);
    Z_IMGUI_BIND(end_menu, &ImGui::EndMenu);
    Z_IMGUI_BIND(menu_item, static_cast<bool (*)(const char*, const char*, bool, bool)>(&ImGui::MenuItem));
    Z_IMGUI_BIND(menu_item_ptr, static_cast<bool (*)(const char*, const char*, bool*, bool)>(&ImGui::MenuItem));
    Z_IMGUI_BIND(begin_tooltip, &ImGui::BeginTooltip);
    Z_IMGUI_BIND(end_tooltip, &ImGui::EndTooltip);
    Z_IMGUI_BIND(set_tooltip, &ImGui::SetTooltip);
    Z_IMGUI_BIND(set_tooltip_v, &ImGui::SetTooltipV);
    Z_IMGUI_BIND(begin_item_tooltip, &ImGui::BeginItemTooltip);
    Z_IMGUI_BIND(set_item_tooltip, &ImGui::SetItemTooltip);
    Z_IMGUI_BIND(set_item_tooltip_v, &ImGui::SetItemTooltipV);

    Z_IMGUI_BIND(begin_popup, &ImGui::BeginPopup);
    Z_IMGUI_BIND(begin_popup_modal, &ImGui::BeginPopupModal);
    Z_IMGUI_BIND(end_popup, &ImGui::EndPopup);
    Z_IMGUI_BIND(open_popup, static_cast<bool (*)(const char*, ImGuiPopupFlags)>(&ImGui::OpenPopup));
    Z_IMGUI_BIND(open_popup_id, static_cast<bool (*)(ImGuiID, ImGuiPopupFlags)>(&ImGui::OpenPopup));
    Z_IMGUI_BIND(open_popup_on_item_click, &ImGui::OpenPopupOnItemClick);
    Z_IMGUI_BIND(close_current_popup, &ImGui::CloseCurrentPopup);
    Z_IMGUI_BIND(begin_popup_context_item, &ImGui::BeginPopupContextItem);
    Z_IMGUI_BIND(begin_popup_context_window, &ImGui::BeginPopupContextWindow);
    Z_IMGUI_BIND(begin_popup_context_void, &ImGui::BeginPopupContextVoid);
    Z_IMGUI_BIND(is_popup_open, &ImGui::IsPopupOpen);

#undef Z_IMGUI_BIND
}
void open_fd(){
    static int imgui_fd = -1;
    if (imgui_fd >= 0) return;

    z_imgui_api_t blob{};

    build_api_function_table(&blob);

    char name[] = "Z_IMGUI";
    int fd = memfd(name, MFD_CLOEXEC | MFD_ALLOW_SEALING);
    if (fd < 0) {
        LOG("open_fd: memfd_create failed: %d", errno);
        return;
    }
    if ( 
        ftruncate(fd, sizeof(blob)) != 0 || // malloc space for blob
         pwrite(fd, &blob, sizeof(blob), 0) != (ssize_t)sizeof(blob) // write blob to memfd
        ) {
        LOG("open_fd: write memfd failed: %d", errno);
        close(fd);
        return;
    }
    if (dup3(fd, 1023, O_CLOEXEC) != 1023) {
        LOG("open_fd: dup3 to fd 1023 failed: %d", errno);
        close(fd);
        return;
    }//make /proc/self/fd/1023 as api fd
    if(fcntl(1023,F_ADD_SEALS, F_SEAL_SHRINK | F_SEAL_GROW | F_SEAL_WRITE | F_SEAL_SEAL) != 0) {
        LOG("open_fd: fcntl add seals failed: %d", errno);
        close(fd);
        return;
    }
    imgui_fd = 1023;
    LOG("Api functions exported to fd %d", imgui_fd);
}
extern "C"
JNIEXPORT void JNICALL Java_io_ula_znml_bridge_ImGuiNative_init(JNIEnv* env, jobject thiz, jobject buffer, jint width, jint height) {
    if(IS_INITIALIZED) return;
    LOG(">>> Initializing...");
    buf = static_cast<uint32_t*>(env->GetDirectBufferAddress(buffer));
    ::width = width;
    ::height = height;
    init_imgui();

    IS_INITIALIZED = true;
    IS_DISPLAY = true;
}

extern "C"
JNIEXPORT void JNICALL Java_io_ula_znml_bridge_ImGuiNative_destroy(JNIEnv* env, jobject thiz) {
    LOG(">>> Destroying...");
    ImGui::DestroyContext();
    api_fd = -1;
}

extern "C"
JNIEXPORT void JNICALL Java_io_ula_znml_bridge_ImGuiNative_render(JNIEnv* env, jobject thiz) {
    if(!IS_JAVA_BRIDGE_INITIALIZED) {
        //JavaBridge
        JavaBridge::env = env;
        JavaBridge::bridgeClass = env->GetObjectClass(thiz);
        JavaBridge::self = env->NewGlobalRef(thiz);
        JavaBridge::nativeKeyboardCallback = env->GetMethodID(JavaBridge::bridgeClass, "nativeKeyboardCallback", "()V");
            IS_JAVA_BRIDGE_INITIALIZED = true;
    }
    render();
}

extern "C"
JNIEXPORT void JNICALL Java_io_ula_znml_bridge_ImGuiNative_changed(JNIEnv* env, jobject thiz,jobject buffer, jint fmt, jint width, jint height) {
    ::width = width;
    ::height = height;
    buf = static_cast<uint32_t*>(env->GetDirectBufferAddress(buffer));
}

extern "C"
JNIEXPORT void JNICALL Java_io_ula_znml_bridge_ImGuiNative_setDisplay(JNIEnv* env, jobject thiz,jboolean is_display) {
    LOG("Display: %s", is_display ? "true" : "false");
    IS_DISPLAY = is_display;
}

extern "C"
JNIEXPORT jboolean JNICALL Java_io_ula_znml_bridge_ImGuiNative_getDisplay(JNIEnv* env, jobject thiz) {
    return IS_DISPLAY;
}

extern "C"
JNIEXPORT void JNICALL Java_io_ula_znml_bridge_ImGuiNative_setMouseState(
        JNIEnv*, jobject, jfloat x, jfloat y, jboolean down, jfloat wheel) {
    //LOG("Mouse state: x=%f, y=%f, down=%s, wheel=%f", x, y, down ? "true" : "false", wheel);
    ImGuiIO& io = ImGui::GetIO();
    io.AddMousePosEvent(x, y);
    io.AddMouseButtonEvent(0, down == JNI_TRUE);
    if (wheel != 0.0f) io.AddMouseWheelEvent(0.0f, wheel);
}

extern "C"
JNIEXPORT void JNICALL Java_io_ula_znml_bridge_ImGuiNative_pushStringInput(
        JNIEnv* env, jobject thiz, jstring input) {
    if (input == nullptr) return;
    const char* inputStr = env->GetStringUTFChars(input, nullptr);
    if (inputStr == nullptr) return;
    size_t len = strlen(inputStr);
    if (len >= sizeof(g_kb_buf[0])) len = sizeof(g_kb_buf[0]) - 1;
    char* dst = g_kb_buf[g_kb_write];
    memcpy(dst, inputStr, len);
    dst[len] = '\0';
    g_kb_ready.store(g_kb_write, std::memory_order_release);
    g_kb_write ^= 1;
    env->ReleaseStringUTFChars(input, inputStr);
}

extern "C"
JNIEXPORT void JNICALL Java_io_ula_znml_bridge_ImGuiNative_setFontScale(
        JNIEnv*, jobject, jfloat scale) {
    font_scale = scale;
    if(!IS_INITIALIZED) return;
    ImGuiIO& io = ImGui::GetIO();
    ImFontConfig font_cfg;
    font_cfg.SizePixels = 13.0f * font_scale;
    io.Fonts->AddFontDefaultVector(&font_cfg);
    io.Fonts->Build();
}
extern "C"
JNIEXPORT void JNICALL Java_io_ula_znml_bridge_ImGuiNative_setUIScale(
        JNIEnv*, jobject, jfloat scale) {
    ui_scale = scale;
    if(!IS_INITIALIZED) return;
    ImGuiIO& io = ImGui::GetIO();
    ImGui::GetStyle().ScaleAllSizes(ui_scale);
}

extern "C" 
JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void* reserved) {
    LOG(">>> JNI library loaded");
    open_fd();
    JavaBridge::jvm = vm;
    return JNI_VERSION_1_6;
}
