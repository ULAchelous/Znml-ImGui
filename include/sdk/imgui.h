#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdarg.h>

#define Z_IMGUI_MAGIC 0x5A4E4D4C
#define Z_IMGUI_INPUT_FLAG_READONLY (1 << 9)

typedef struct {
    float x;
    float y;
} z_imgui_vec2_t;

typedef struct {
    float x;
    float y;
    float z;
    float w;
} z_imgui_vec4_t;

typedef struct z_imgui_multi_select_io z_imgui_multi_select_io_t;
typedef struct z_imgui_input_text_callback_data z_imgui_input_text_callback_data_t;

typedef int (*z_imgui_input_text_callback_t)(z_imgui_input_text_callback_data_t* data);
typedef const char* (*z_imgui_getter_t)(void* user_data, int index);
typedef float (*z_imgui_plot_getter_t)(void* user_data, int index);

/* C ABI table; vector arguments are pointers. */
typedef struct {
    //Znml ImGui API
    uint32_t magic;
    char* (*z_imgui_set_window)(char* id, void (*on_draw)(void));
    void (*z_imgui_remove_window)(char* id);
    bool (*z_call_system_keyboard)(void);
    //ImGui API
    bool (*begin_child)(const char* id, const z_imgui_vec2_t* size, int32_t child_flags, int32_t window_flags);
    bool (*begin_child_id)(uint32_t id, const z_imgui_vec2_t* size, int32_t child_flags, int32_t window_flags);
    void (*end_child)(void);

    void (*separator)(void);
    void (*same_line)(float offset_from_start_x, float spacing);
    void (*new_line)(void);
    void (*spacing)(void);
    void (*dummy)(const z_imgui_vec2_t* size);
    void (*indent)(float indent_w);
    void (*unindent)(float indent_w);
    void (*begin_group)(void);
    void (*end_group)(void);
    void (*align_text_to_frame_padding)(void);

    void (*text_unformatted)(const char* text, const char* text_end);
    void (*text)(const char* format, ...);
    void (*text_v)(const char* format, va_list args);
    void (*text_colored)(const z_imgui_vec4_t* color, const char* format, ...);
    void (*text_colored_v)(const z_imgui_vec4_t* color, const char* format, va_list args);
    void (*text_disabled)(const char* format, ...);
    void (*text_disabled_v)(const char* format, va_list args);
    void (*text_wrapped)(const char* format, ...);
    void (*text_wrapped_v)(const char* format, va_list args);
    void (*label_text)(const char* label, const char* format, ...);
    void (*label_text_v)(const char* label, const char* format, va_list args);
    void (*bullet_text)(const char* format, ...);
    void (*bullet_text_v)(const char* format, va_list args);
    void (*separator_text)(const char* label);

    bool (*button)(const char* label, const z_imgui_vec2_t* size);
    bool (*small_button)(const char* label);
    bool (*invisible_button)(const char* id, const z_imgui_vec2_t* size, int32_t flags);
    bool (*arrow_button)(const char* id, int direction);
    bool (*checkbox)(const char* label, bool* value);
    bool (*checkbox_flags_int)(const char* label, int* flags, int flags_value);
    bool (*checkbox_flags_uint)(const char* label, unsigned int* flags, unsigned int flags_value);
    bool (*radio_button)(const char* label, bool active);
    bool (*radio_button_int)(const char* label, int* value, int button_value);
    void (*progress_bar)(float fraction, const z_imgui_vec2_t* size, const char* overlay);
    void (*bullet)(void);
    bool (*text_link)(const char* label);
    bool (*text_link_open_url)(const char* label, const char* url);

    bool (*begin_combo)(const char* label, const char* preview_value, int32_t flags);
    void (*end_combo)(void);
    bool (*combo_items)(const char* label, int* current_item, const char* const items[], int items_count, int popup_max_height);
    bool (*combo_zero_separated)(const char* label, int* current_item, const char* items, int popup_max_height);
    bool (*combo_getter)(const char* label, int* current_item, z_imgui_getter_t getter, void* user_data, int items_count, int popup_max_height);

    bool (*drag_float)(const char* label, float* value, float speed, float min_value, float max_value, const char* format, int32_t flags);
    bool (*drag_float2)(const char* label, float value[2], float speed, float min_value, float max_value, const char* format, int32_t flags);
    bool (*drag_float3)(const char* label, float value[3], float speed, float min_value, float max_value, const char* format, int32_t flags);
    bool (*drag_float4)(const char* label, float value[4], float speed, float min_value, float max_value, const char* format, int32_t flags);
    bool (*drag_float_range2)(const char* label, float* current_min, float* current_max, float speed, float min_value, float max_value, const char* format, const char* format_max, int32_t flags);
    bool (*drag_int)(const char* label, int* value, float speed, int min_value, int max_value, const char* format, int32_t flags);
    bool (*drag_int2)(const char* label, int value[2], float speed, int min_value, int max_value, const char* format, int32_t flags);
    bool (*drag_int3)(const char* label, int value[3], float speed, int min_value, int max_value, const char* format, int32_t flags);
    bool (*drag_int4)(const char* label, int value[4], float speed, int min_value, int max_value, const char* format, int32_t flags);
    bool (*drag_int_range2)(const char* label, int* current_min, int* current_max, float speed, int min_value, int max_value, const char* format, const char* format_max, int32_t flags);
    bool (*drag_scalar)(const char* label, int32_t data_type, void* data, float speed, const void* min_value, const void* max_value, const char* format, int32_t flags);
    bool (*drag_scalar_n)(const char* label, int32_t data_type, void* data, int components, float speed, const void* min_value, const void* max_value, const char* format, int32_t flags);

    bool (*slider_float)(const char* label, float* value, float min_value, float max_value, const char* format, int32_t flags);
    bool (*slider_float2)(const char* label, float value[2], float min_value, float max_value, const char* format, int32_t flags);
    bool (*slider_float3)(const char* label, float value[3], float min_value, float max_value, const char* format, int32_t flags);
    bool (*slider_float4)(const char* label, float value[4], float min_value, float max_value, const char* format, int32_t flags);
    bool (*slider_angle)(const char* label, float* radians, float degrees_min, float degrees_max, const char* format, int32_t flags);
    bool (*slider_int)(const char* label, int* value, int min_value, int max_value, const char* format, int32_t flags);
    bool (*slider_int2)(const char* label, int value[2], int min_value, int max_value, const char* format, int32_t flags);
    bool (*slider_int3)(const char* label, int value[3], int min_value, int max_value, const char* format, int32_t flags);
    bool (*slider_int4)(const char* label, int value[4], int min_value, int max_value, const char* format, int32_t flags);
    bool (*slider_scalar)(const char* label, int32_t data_type, void* data, const void* min_value, const void* max_value, const char* format, int32_t flags);
    bool (*slider_scalar_n)(const char* label, int32_t data_type, void* data, int components, const void* min_value, const void* max_value, const char* format, int32_t flags);
    bool (*vslider_float)(const char* label, const z_imgui_vec2_t* size, float* value, float min_value, float max_value, const char* format, int32_t flags);
    bool (*vslider_int)(const char* label, const z_imgui_vec2_t* size, int* value, int min_value, int max_value, const char* format, int32_t flags);
    bool (*vslider_scalar)(const char* label, const z_imgui_vec2_t* size, int32_t data_type, void* data, const void* min_value, const void* max_value, const char* format, int32_t flags);

    bool (*input_text)(const char* label, char* buffer, size_t buffer_size, int32_t flags, z_imgui_input_text_callback_t callback, void* user_data);
    bool (*input_text_multiline)(const char* label, char* buffer, size_t buffer_size, const z_imgui_vec2_t* size, int32_t flags, z_imgui_input_text_callback_t callback, void* user_data);
    bool (*input_text_with_hint)(const char* label, const char* hint, char* buffer, size_t buffer_size, int32_t flags, z_imgui_input_text_callback_t callback, void* user_data);
    bool (*input_float)(const char* label, float* value, float step, float step_fast, const char* format, int32_t flags);
    bool (*input_float2)(const char* label, float value[2], const char* format, int32_t flags);
    bool (*input_float3)(const char* label, float value[3], const char* format, int32_t flags);
    bool (*input_float4)(const char* label, float value[4], const char* format, int32_t flags);
    bool (*input_int)(const char* label, int* value, int step, int step_fast, int32_t flags);
    bool (*input_int2)(const char* label, int value[2], int32_t flags);
    bool (*input_int3)(const char* label, int value[3], int32_t flags);
    bool (*input_int4)(const char* label, int value[4], int32_t flags);
    bool (*input_double)(const char* label, double* value, double step, double step_fast, const char* format, int32_t flags);
    bool (*input_scalar)(const char* label, int32_t data_type, void* data, const void* step, const void* step_fast, const char* format, int32_t flags);
    bool (*input_scalar_n)(const char* label, int32_t data_type, void* data, int components, const void* step, const void* step_fast, const char* format, int32_t flags);

    bool (*color_edit3)(const char* label, float color[3], int32_t flags);
    bool (*color_edit4)(const char* label, float color[4], int32_t flags);
    bool (*color_picker3)(const char* label, float color[3], int32_t flags);
    bool (*color_picker4)(const char* label, float color[4], int32_t flags, const float* ref_color);
    bool (*color_button)(const char* id, const z_imgui_vec4_t* color, int32_t flags, const z_imgui_vec2_t* size);

    bool (*tree_node)(const char* label);
    bool (*tree_node_fmt)(const char* id, const char* format, ...);
    bool (*tree_node_fmt_v)(const char* id, const char* format, va_list args);
    bool (*tree_node_ptr_fmt)(const void* id, const char* format, ...);
    bool (*tree_node_ptr_fmt_v)(const void* id, const char* format, va_list args);
    bool (*tree_node_ex)(const char* label, int32_t flags);
    bool (*tree_node_ex_fmt)(const char* id, int32_t flags, const char* format, ...);
    bool (*tree_node_ex_fmt_v)(const char* id, int32_t flags, const char* format, va_list args);
    bool (*tree_node_ex_ptr_fmt)(const void* id, int32_t flags, const char* format, ...);
    bool (*tree_node_ex_ptr_fmt_v)(const void* id, int32_t flags, const char* format, va_list args);
    void (*tree_push)(const char* id);
    void (*tree_push_ptr)(const void* id);
    void (*tree_pop)(void);
    float (*get_tree_node_to_label_spacing)(void);
    bool (*collapsing_header)(const char* label, int32_t flags);
    bool (*collapsing_header_visible)(const char* label, bool* visible, int32_t flags);
    void (*set_next_item_open)(bool is_open, int32_t condition);
    void (*set_next_item_storage_id)(uint32_t storage_id);
    bool (*tree_node_get_open)(uint32_t storage_id, int32_t flags);

    bool (*selectable)(const char* label, bool selected, int32_t flags, const z_imgui_vec2_t* size);
    bool (*selectable_ptr)(const char* label, bool* selected, int32_t flags, const z_imgui_vec2_t* size);
    z_imgui_multi_select_io_t* (*begin_multi_select)(int32_t flags, int selection_size, int items_count);
    z_imgui_multi_select_io_t* (*end_multi_select)(void);
    void (*set_next_item_selection_user_data)(int64_t user_data);
    bool (*is_item_toggled_selection)(void);

    bool (*begin_list_box)(const char* label, const z_imgui_vec2_t* size);
    void (*end_list_box)(void);
    bool (*list_box_items)(const char* label, int* current_item, const char* const items[], int items_count, int height_in_items);
    bool (*list_box_getter)(const char* label, int* current_item, z_imgui_getter_t getter, void* user_data, int items_count, int height_in_items);
    void (*plot_lines)(const char* label, const float* values, int values_count, int values_offset, const char* overlay, float scale_min, float scale_max, const z_imgui_vec2_t* graph_size, int stride);
    void (*plot_lines_getter)(const char* label, z_imgui_plot_getter_t getter, void* user_data, int values_count, int values_offset, const char* overlay, float scale_min, float scale_max, const z_imgui_vec2_t* graph_size);
    void (*plot_histogram)(const char* label, const float* values, int values_count, int values_offset, const char* overlay, float scale_min, float scale_max, const z_imgui_vec2_t* graph_size, int stride);
    void (*plot_histogram_getter)(const char* label, z_imgui_plot_getter_t getter, void* user_data, int values_count, int values_offset, const char* overlay, float scale_min, float scale_max, const z_imgui_vec2_t* graph_size);
    void (*value_bool)(const char* prefix, bool value);
    void (*value_int)(const char* prefix, int value);
    void (*value_uint)(const char* prefix, unsigned int value);
    void (*value_float)(const char* prefix, float value, const char* format);

    bool (*begin_menu_bar)(void);
    void (*end_menu_bar)(void);
    bool (*begin_main_menu_bar)(void);
    void (*end_main_menu_bar)(void);
    bool (*begin_menu)(const char* label, bool enabled);
    void (*end_menu)(void);
    bool (*menu_item)(const char* label, const char* shortcut, bool selected, bool enabled);
    bool (*menu_item_ptr)(const char* label, const char* shortcut, bool* selected, bool enabled);
    bool (*begin_tooltip)(void);
    void (*end_tooltip)(void);
    void (*set_tooltip)(const char* format, ...);
    void (*set_tooltip_v)(const char* format, va_list args);
    bool (*begin_item_tooltip)(void);
    void (*set_item_tooltip)(const char* format, ...);
    void (*set_item_tooltip_v)(const char* format, va_list args);

    bool (*begin_popup)(const char* id, int32_t window_flags);
    bool (*begin_popup_modal)(const char* name, bool* open, int32_t window_flags);
    void (*end_popup)(void);
    bool (*open_popup)(const char* id, int32_t popup_flags);
    bool (*open_popup_id)(uint32_t id, int32_t popup_flags);
    bool (*open_popup_on_item_click)(const char* id, int32_t popup_flags);
    void (*close_current_popup)(void);
    bool (*begin_popup_context_item)(const char* id, int32_t popup_flags);
    bool (*begin_popup_context_window)(const char* id, int32_t popup_flags);
    bool (*begin_popup_context_void)(const char* id, int32_t popup_flags);
    bool (*is_popup_open)(const char* id, int32_t flags);

    const char* (*get_system_keyboard_text)(void);
} z_imgui_api_t;

