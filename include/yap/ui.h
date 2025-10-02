/**
 * @file ui.h
 * @brief 用户界面模块头文件
 * @author Yaku Makki
 * @version 1.0.0
 */

#ifndef YAP_UI_H
#define YAP_UI_H

#include "core.h"

/* UI组件类型 */
#define YAP_UI_COMPONENT_WINDOW    1
#define YAP_UI_COMPONENT_SIDEBAR   2
#define YAP_UI_COMPONENT_SPECTRUM  3
#define YAP_UI_COMPONENT_PROGRESS  4
#define YAP_UI_COMPONENT_TEXT      5
#define YAP_UI_COMPONENT_BUTTON    6

/* UI布局常量 */
#define YAP_UI_MARGIN          1
#define YAP_UI_PADDING         1
#define YAP_UI_BORDER_WIDTH    1
#define YAP_UI_TITLE_HEIGHT    2
#define YAP_UI_STATUS_HEIGHT   3

/* ASCII艺术字符 */
#define YAP_ASCII_BLOCK_FULL   "█"
#define YAP_ASCII_BLOCK_UPPER  "▀"
#define YAP_ASCII_BLOCK_LOWER  "▄"
#define YAP_ASCII_BLOCK_LEFT   "▌"
#define YAP_ASCII_BLOCK_RIGHT  "▐"
#define YAP_ASCII_BLOCK_LIGHT  "░"
#define YAP_ASCII_BLOCK_MEDIUM "▒"
#define YAP_ASCII_BLOCK_DARK   "▓"

/* 边框字符 */
#define YAP_BORDER_HORIZONTAL  "─"
#define YAP_BORDER_VERTICAL    "│"
#define YAP_BORDER_CORNER_TL   "┌"
#define YAP_BORDER_CORNER_TR   "┐"
#define YAP_BORDER_CORNER_BL   "└"
#define YAP_BORDER_CORNER_BR   "┘"
#define YAP_BORDER_TEE_DOWN    "┬"
#define YAP_BORDER_TEE_UP      "┴"
#define YAP_BORDER_TEE_LEFT    "├"
#define YAP_BORDER_TEE_RIGHT   "┤"
#define YAP_BORDER_CROSS       "┼"

/* 树状结构字符 */
#define YAP_TREE_BRANCH        "├─"
#define YAP_TREE_BRANCH_LAST   "└─"
#define YAP_TREE_VERTICAL      "│ "
#define YAP_TREE_SPACE         "  "

/* 进度条字符 */
#define YAP_PROGRESS_FULL      "█"
#define YAP_PROGRESS_PARTIAL   "▓"
#define YAP_PROGRESS_EMPTY     "░"

/* 颜色主题 */
typedef struct {
    int background;        /* 背景色 */
    int foreground;        /* 前景色 */
    int accent;           /* 强调色 */
    int highlight;        /* 高亮色 */
    int spectrum_low;     /* 频谱低频色 */
    int spectrum_mid;     /* 频谱中频色 */
    int spectrum_high;    /* 频谱高频色 */
    int folder_normal;    /* 文件夹普通色 */
    int folder_selected;  /* 文件夹选中色 */
    int tag_colors[6];    /* 标签颜色数组 */
    char name[32];        /* 主题名称 */
} yap_color_theme_t;

/* UI组件基类 */
typedef struct yap_ui_component_t {
    int id;               /* 组件ID */
    int type;             /* 组件类型 */
    int x, y;             /* 位置 */
    int width, height;    /* 尺寸 */
    bool visible;         /* 是否可见 */
    bool enabled;         /* 是否启用 */
    bool focused;         /* 是否获得焦点 */
    void *data;           /* 组件数据 */
    void (*draw)(struct yap_ui_component_t *);     /* 绘制函数 */
    void (*update)(struct yap_ui_component_t *);   /* 更新函数 */
    void (*handle_input)(struct yap_ui_component_t *, int); /* 输入处理 */
    struct yap_ui_component_t *parent;             /* 父组件 */
    struct yap_ui_component_t **children;          /* 子组件列表 */
    int child_count;      /* 子组件数量 */
} yap_ui_component_t;

/* 窗口组件 */
typedef struct {
    yap_ui_component_t base;       /* 基类 */
    char *title;                   /* 窗口标题 */
    bool has_border;               /* 是否有边框 */
    bool resizable;                /* 是否可调整大小 */
    yap_color_theme_t *theme;      /* 颜色主题 */
} yap_window_t;

/* 侧边栏组件 */
typedef struct {
    yap_ui_component_t base;       /* 基类 */
    yap_folder_t *root_folder;     /* 根文件夹 */
    yap_folder_t *selected_folder; /* 选中的文件夹 */
    yap_music_info_t *selected_file; /* 选中的文件 */
    int scroll_offset;             /* 滚动偏移 */
    int max_visible_items;         /* 最大可见项目数 */
    yap_color_theme_t *theme;      /* 颜色主题 */
} yap_sidebar_t;

/* 频谱显示组件 */
typedef struct {
    yap_ui_component_t base;       /* 基类 */
    yap_spectrum_data_t *spectrum; /* 频谱数据 */
    int bar_count;                 /* 柱状图数量 */
    int bar_width;                 /* 柱状图宽度 */
    int bar_spacing;               /* 柱状图间距 */
    float peak_decay;              /* 峰值衰减率 */
    float *peak_values;            /* 峰值数组 */
    yap_color_theme_t *theme;      /* 颜色主题 */
} yap_spectrum_display_t;

/* 进度条组件 */
typedef struct {
    yap_ui_component_t base;       /* 基类 */
    float progress;                /* 进度(0.0-1.0) */
    float duration;                /* 总时长 */
    float position;                /* 当前位置 */
    char *format_string;           /* 格式化字符串 */
    yap_color_theme_t *theme;      /* 颜色主题 */
} yap_progress_bar_t;

/* UI管理器 */
typedef struct {
    yap_window_t *main_window;     /* 主窗口 */
    yap_sidebar_t *sidebar;        /* 侧边栏 */
    yap_spectrum_display_t *spectrum; /* 频谱显示 */
    yap_progress_bar_t *progress;  /* 进度条 */
    yap_ui_component_t **components; /* 所有组件列表 */
    int component_count;           /* 组件数量 */
    int focused_component;         /* 焦点组件索引 */
    int screen_width;              /* 屏幕宽度 */
    int screen_height;             /* 屏幕高度 */
    bool needs_redraw;             /* 需要重绘标志 */
    yap_color_theme_t *current_theme; /* 当前主题 */
} yap_ui_manager_t;

/* UI函数声明 */
int yap_ui_init(yap_ui_manager_t *ui);
void yap_ui_cleanup(yap_ui_manager_t *ui);
int yap_ui_resize(yap_ui_manager_t *ui, int width, int height);
void yap_ui_draw(yap_ui_manager_t *ui);
void yap_ui_update(yap_ui_manager_t *ui);
void yap_ui_handle_input(yap_ui_manager_t *ui, int input);

/* 组件管理 */
yap_ui_component_t *yap_ui_create_component(int type, int x, int y, int width, int height);
void yap_ui_destroy_component(yap_ui_component_t *component);
int yap_ui_add_component(yap_ui_manager_t *ui, yap_ui_component_t *component);
void yap_ui_remove_component(yap_ui_manager_t *ui, int component_id);

/* 窗口管理 */
yap_window_t *yap_ui_create_window(const char *title, int x, int y, int width, int height);
void yap_ui_draw_window(yap_window_t *window);

/* 侧边栏管理 */
yap_sidebar_t *yap_ui_create_sidebar(int x, int y, int width, int height);
void yap_ui_draw_sidebar(yap_sidebar_t *sidebar);
void yap_ui_update_sidebar(yap_sidebar_t *sidebar);
void yap_ui_sidebar_navigate(yap_sidebar_t *sidebar, int direction);
void yap_ui_sidebar_toggle_expand(yap_sidebar_t *sidebar);

/* 频谱显示管理 */
yap_spectrum_display_t *yap_ui_create_spectrum(int x, int y, int width, int height);
void yap_ui_draw_spectrum(yap_spectrum_display_t *spectrum);
void yap_ui_update_spectrum(yap_spectrum_display_t *spectrum);

/* 进度条管理 */
yap_progress_bar_t *yap_ui_create_progress(int x, int y, int width, int height);
void yap_ui_draw_progress(yap_progress_bar_t *progress);
void yap_ui_update_progress(yap_progress_bar_t *progress, float position, float duration);

/* 主题管理 */
yap_color_theme_t *yap_ui_load_theme(const char *theme_path);
void yap_ui_free_theme(yap_color_theme_t *theme);
int yap_ui_set_theme(yap_ui_manager_t *ui, yap_color_theme_t *theme);
yap_color_theme_t *yap_ui_get_default_theme(void);

/* 颜色操作 */
int yap_ui_color_pair(int foreground, int background);
void yap_ui_init_colors(void);
void yap_ui_color_blend(int color1, int color2, float ratio, int *result);

/* ASCII艺术渲染 */
void yap_ui_draw_ascii_art(int x, int y, const char *art, int color);
int yap_ui_load_ascii_art(const char *file_path, char **art_data);

/* 快速绘制函数（汇编优化） */
void yap_ui_draw_rect(int x, int y, int width, int height, char fill_char, int color);
void yap_ui_draw_text(int x, int y, const char *text, int color);
void yap_ui_draw_line(int x1, int y1, int x2, int y2, char line_char, int color);

/* 动画效果 */
void yap_ui_animate_spectrum(yap_spectrum_display_t *spectrum, float delta_time);
void yap_ui_animate_progress(yap_progress_bar_t *progress, float delta_time);

/* 焦点管理 */
void yap_ui_set_focus(yap_ui_manager_t *ui, int component_id);
yap_ui_component_t *yap_ui_get_focused_component(yap_ui_manager_t *ui);

#endif /* YAP_UI_H */