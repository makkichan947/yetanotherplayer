/**
 * @file input.h
 * @brief 输入处理模块头文件
 * @author Yaku Makki
 * @version 1.0.0
 */

#ifndef YAP_INPUT_H
#define YAP_INPUT_H

#include "core.h"

/* 输入模式 */
typedef enum {
    YAP_INPUT_MODE_NORMAL    = 0,  /* 普通模式 */
    YAP_INPUT_MODE_NAVIGATION = 1, /* 导航模式 */
    YAP_INPUT_MODE_COMMAND   = 2,  /* 命令模式 */
    YAP_INPUT_MODE_SEARCH    = 3,  /* 搜索模式 */
    YAP_INPUT_MODE_CONFIG    = 4   /* 配置模式 */
} yap_input_mode_t;

/* 键盘修饰键 */
#define YAP_KEY_MOD_NONE     0x0000
#define YAP_KEY_MOD_CTRL     0x0001
#define YAP_KEY_MOD_ALT      0x0002
#define YAP_KEY_MOD_SHIFT    0x0004
#define YAP_KEY_MOD_META     0x0008

/* 特殊键值 */
#define YAP_KEY_ESCAPE       27
#define YAP_KEY_ENTER        10
#define YAP_KEY_TAB          9
#define YAP_KEY_BACKSPACE    127
#define YAP_KEY_SPACE        32
#define YAP_KEY_UP           259
#define YAP_KEY_DOWN         258
#define YAP_KEY_LEFT         260
#define YAP_KEY_RIGHT        261
#define YAP_KEY_PAGE_UP      339
#define YAP_KEY_PAGE_DOWN    338
#define YAP_KEY_HOME         262
#define YAP_KEY_END          263
#define YAP_KEY_INSERT       331
#define YAP_KEY_DELETE       330
#define YAP_KEY_F1           265
#define YAP_KEY_F2           266
#define YAP_KEY_F3           267
#define YAP_KEY_F4           268
#define YAP_KEY_F5           269
#define YAP_KEY_F6           270
#define YAP_KEY_F7           271
#define YAP_KEY_F8           272
#define YAP_KEY_F9           273
#define YAP_KEY_F10          274
#define YAP_KEY_F11          275
#define YAP_KEY_F12          276

/* 鼠标事件 */
#define YAP_MOUSE_BUTTON_LEFT    1
#define YAP_MOUSE_BUTTON_MIDDLE  2
#define YAP_MOUSE_BUTTON_RIGHT   3
#define YAP_MOUSE_WHEEL_UP       4
#define YAP_MOUSE_WHEEL_DOWN     5

/* 输入事件类型 */
typedef enum {
    YAP_EVENT_KEY_PRESS    = 1,    /* 按键按下 */
    YAP_EVENT_KEY_RELEASE  = 2,    /* 按键释放 */
    YAP_EVENT_MOUSE_CLICK  = 3,    /* 鼠标点击 */
    YAP_EVENT_MOUSE_MOVE   = 4,    /* 鼠标移动 */
    YAP_EVENT_MOUSE_WHEEL  = 5,    /* 鼠标滚轮 */
    YAP_EVENT_RESIZE       = 6,    /* 窗口大小改变 */
    YAP_EVENT_FOCUS_GAIN   = 7,    /* 获得焦点 */
    YAP_EVENT_FOCUS_LOSE   = 8     /* 失去焦点 */
} yap_event_type_t;

/* 按键事件 */
typedef struct {
    int key;                       /* 键值 */
    int mods;                      /* 修饰键 */
    bool repeat;                   /* 是否重复 */
} yap_key_event_t;

/* 鼠标事件 */
typedef struct {
    int button;                    /* 鼠标按钮 */
    int x, y;                      /* 鼠标位置 */
    int mods;                      /* 修饰键 */
} yap_mouse_event_t;

/* 调整大小事件 */
typedef struct {
    int width;                     /* 新宽度 */
    int height;                    /* 新高度 */
} yap_resize_event_t;

/* 输入事件联合体 */
typedef struct yap_event_t {
    yap_event_type_t type;         /* 事件类型 */
    union {
        yap_key_event_t key;       /* 按键事件 */
        yap_mouse_event_t mouse;   /* 鼠标事件 */
        yap_resize_event_t resize; /* 调整大小事件 */
    } data;
} yap_event_t;

/* 输入处理器上下文 */
typedef struct {
    yap_input_mode_t mode;         /* 当前输入模式 */
    bool mouse_enabled;            /* 鼠标使能 */
    bool keyboard_enabled;         /* 键盘使能 */
    int mouse_x, mouse_y;          /* 鼠标位置 */
    int last_key;                  /* 上次按键 */
    bool key_repeat;               /* 按键重复使能 */
    int repeat_delay;              /* 重复延迟 */
    int repeat_interval;           /* 重复间隔 */
    void *ncurses_window;          /* ncurses窗口指针 */
} yap_input_context_t;

/* 快捷键动作 */
typedef enum {
    YAP_ACTION_NONE         = 0,
    YAP_ACTION_PLAY_PAUSE   = 1,
    YAP_ACTION_NEXT         = 2,
    YAP_ACTION_PREVIOUS     = 3,
    YAP_ACTION_NEXT_ALBUM   = 4,
    YAP_ACTION_PREV_ALBUM   = 5,
    YAP_ACTION_VOLUME_UP    = 6,
    YAP_ACTION_VOLUME_DOWN  = 7,
    YAP_ACTION_FORWARD      = 8,
    YAP_ACTION_BACKWARD     = 9,
    YAP_ACTION_TOGGLE_SPECTRUM = 10,
    YAP_ACTION_EXPAND       = 11,
    YAP_ACTION_COLLAPSE     = 12,
    YAP_ACTION_EXPAND_ALL   = 13,
    YAP_ACTION_COLLAPSE_ALL = 14,
    YAP_ACTION_QUIT         = 15,
    YAP_ACTION_HELP         = 16,
    YAP_ACTION_SEARCH       = 17,
    YAP_ACTION_COMMAND      = 18,
    YAP_ACTION_CONFIG       = 19,
    YAP_ACTION_SAVE         = 20,
    YAP_ACTION_LOAD         = 21,
    YAP_ACTION_TOGGLE_UI    = 22,
    YAP_ACTION_SCREENSHOT   = 23,
    YAP_ACTION_CUSTOM       = 1000
} yap_action_t;

/* 快捷键绑定 */
typedef struct yap_shortcut_t {
    int key;                       /* 键值 */
    int mods;                      /* 修饰键 */
    yap_action_t action;           /* 动作 */
    char *command;                 /* 命令（用于自定义动作） */
    struct yap_shortcut_t *next;   /* 下一个快捷键 */
} yap_shortcut_t;

/* 输入处理函数声明 */
int yap_input_init(yap_input_context_t *ctx);
void yap_input_cleanup(yap_input_context_t *ctx);
int yap_input_poll_event(yap_input_context_t *ctx, yap_event_t *event);
int yap_input_wait_event(yap_input_context_t *ctx, yap_event_t *event);
void yap_input_flush(yap_input_context_t *ctx);

/* 模式管理 */
void yap_input_set_mode(yap_input_context_t *ctx, yap_input_mode_t mode);
yap_input_mode_t yap_input_get_mode(yap_input_context_t *ctx);

/* 快捷键管理 */
int yap_input_load_shortcuts(yap_input_context_t *ctx, const char *file_path);
int yap_input_save_shortcuts(yap_input_context_t *ctx, const char *file_path);
yap_shortcut_t *yap_input_find_shortcut(yap_input_context_t *ctx, int key, int mods);
int yap_input_add_shortcut(yap_input_context_t *ctx, int key, int mods, yap_action_t action);
int yap_input_remove_shortcut(yap_input_context_t *ctx, int key, int mods);
void yap_input_clear_shortcuts(yap_input_context_t *ctx);

/* 动作处理 */
int yap_input_execute_action(yap_input_context_t *ctx, yap_action_t action);
int yap_input_execute_command(yap_input_context_t *ctx, const char *command);

/* 导航控制 */
int yap_input_navigate_folder(yap_input_context_t *ctx, int direction);
int yap_input_navigate_playlist(yap_input_context_t *ctx, int direction);
int yap_input_navigate_album(yap_input_context_t *ctx, int direction);

/* 文本输入 */
int yap_input_start_text_input(yap_input_context_t *ctx, char *buffer, int max_length);
int yap_input_stop_text_input(yap_input_context_t *ctx);

/* 鼠标处理 */
void yap_input_enable_mouse(yap_input_context_t *ctx, bool enable);
bool yap_input_is_mouse_enabled(yap_input_context_t *ctx);
void yap_input_get_mouse_pos(yap_input_context_t *ctx, int *x, int *y);

/* 键盘状态查询 */
bool yap_input_is_key_pressed(yap_input_context_t *ctx, int key);
bool yap_input_are_mods_pressed(yap_input_context_t *ctx, int mods);

/* 事件过滤 */
void yap_input_set_event_filter(yap_input_context_t *ctx, yap_event_type_t *filter, int count);
void yap_input_clear_event_filter(yap_input_context_t *ctx);

/* 多路复用 */
int yap_input_add_fd(yap_input_context_t *ctx, int fd, void (*callback)(int fd, void *data));
int yap_input_remove_fd(yap_input_context_t *ctx, int fd);

/* 宏定义快捷键 */
#define YAP_SHORTCUT(key, mods, action) \
    { key, mods, action, NULL, NULL }

#define YAP_IS_NAVIGATION_KEY(key) \
    (key == YAP_KEY_UP || key == YAP_KEY_DOWN || \
     key == YAP_KEY_LEFT || key == YAP_KEY_RIGHT || \
     key == YAP_KEY_PAGE_UP || key == YAP_KEY_PAGE_DOWN || \
     key == YAP_KEY_HOME || key == YAP_KEY_END)

#define YAP_IS_MODIFIER_KEY(key) \
    (key == KEY_CTRL || key == KEY_ALT || key == KEY_SHIFT)

#endif /* YAP_INPUT_H */