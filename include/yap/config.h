/**
 * @file config.h
 * @brief 配置文件管理模块头文件
 * @author Yaku Makki
 * @version 1.0.0
 */

#ifndef YAP_CONFIG_H
#define YAP_CONFIG_H

#include "core.h"

/* 配置文件路径 */
#define YAP_CONFIG_DIR         "~/.config/yap"
#define YAP_CONFIG_MAIN_FILE   "mainconf.conf"
#define YAP_CONFIG_FOLDER_FILE "config/folder.conf"
#define YAP_CONFIG_KEYMAP_FILE "config/keymap.conf"
#define YAP_CONFIG_ETC_FILE    "config/etc.conf"
#define YAP_CONFIG_SOURCE_DIR  "source"
#define YAP_CONFIG_THEME_DIR   "themes"

/* 配置值类型 */
typedef enum {
    YAP_CONFIG_STRING  = 0,
    YAP_CONFIG_INT     = 1,
    YAP_CONFIG_FLOAT   = 2,
    YAP_CONFIG_BOOL    = 3,
    YAP_CONFIG_ARRAY   = 4,
    YAP_CONFIG_PATH    = 5
} yap_config_type_t;

/* 配置项结构 */
typedef struct yap_config_item_t {
    char key[128];                 /* 配置键 */
    yap_config_type_t type;        /* 值类型 */
    union {
        char *str_val;             /* 字符串值 */
        int int_val;               /* 整数值 */
        float float_val;           /* 浮点数值 */
        bool bool_val;             /* 布尔值 */
        char **array_val;          /* 数组值 */
    } value;
    char *description;             /* 配置描述 */
    struct yap_config_item_t *next; /* 下一个配置项 */
} yap_config_item_t;

/* 主配置文件结构 */
typedef struct {
    char *config_dir;              /* 配置目录 */
    yap_config_item_t *items;      /* 配置项列表 */
    bool modified;                 /* 是否被修改 */
    time_t last_load_time;         /* 最后加载时间 */
} yap_config_t;

/* 文件夹配置 */
typedef struct {
    char **folder_paths;           /* 文件夹路径列表 */
    int *folder_colors;            /* 文件夹颜色标签 */
    int folder_count;              /* 文件夹数量 */
    bool show_hidden;              /* 是否显示隐藏文件 */
    bool recursive_scan;           /* 是否递归扫描 */
    char **include_patterns;       /* 包含模式 */
    char **exclude_patterns;       /* 排除模式 */
    int pattern_count;             /* 模式数量 */
} yap_folder_config_t;

/* 按键映射配置 */
typedef struct {
    int key_next;                  /* 下一首键 */
    int key_prev;                  /* 上一首键 */
    int key_pause;                 /* 暂停键 */
    int key_volume_up;             /* 音量加键 */
    int key_volume_down;           /* 音量减键 */
    int key_forward;               /* 快进键 */
    int key_backward;              /* 快退键 */
    int key_next_album;            /* 下一专辑键 */
    int key_prev_album;            /* 上一专辑键 */
    int key_toggle_spectrum;       /* 切换频谱键 */
    int key_expand;                /* 展开键 */
    int key_collapse;              /* 收缩键 */
    int key_expand_all;            /* 展开全部键 */
    int key_collapse_all;          /* 收缩全部键 */
    int key_quit;                  /* 退出键 */
    int key_help;                  /* 帮助键 */
} yap_keymap_config_t;

/* 杂项配置 */
typedef struct {
    bool fade_enabled;             /* 淡入淡出使能 */
    float fade_in_time;            /* 淡入时间(秒) */
    float fade_out_time;           /* 淡出时间(秒) */
    bool spectrum_enabled;         /* 频谱显示使能 */
    int spectrum_style;            /* 频谱显示样式 */
    bool notifications;            /* 通知使能 */
    bool auto_play;                /* 自动播放 */
    int buffer_size;               /* 缓冲区大小 */
    int network_timeout;           /* 网络超时 */
    bool debug_mode;               /* 调试模式 */
    char *log_file;                /* 日志文件路径 */
    int log_level;                 /* 日志级别 */
} yap_etc_config_t;

/* 配置函数声明 */
int yap_config_init(yap_config_t *config, const char *config_dir);
void yap_config_cleanup(yap_config_t *config);
int yap_config_load(yap_config_t *config, const char *file_path);
int yap_config_save(yap_config_t *config, const char *file_path);
int yap_config_reload(yap_config_t *config);

/* 配置项操作 */
yap_config_item_t *yap_config_get_item(yap_config_t *config, const char *key);
int yap_config_set_string(yap_config_t *config, const char *key, const char *value);
int yap_config_set_int(yap_config_t *config, const char *key, int value);
int yap_config_set_float(yap_config_t *config, const char *key, float value);
int yap_config_set_bool(yap_config_t *config, const char *key, bool value);
const char *yap_config_get_string(yap_config_t *config, const char *key, const char *default_val);
int yap_config_get_int(yap_config_t *config, const char *key, int default_val);
float yap_config_get_float(yap_config_t *config, const char *key, float default_val);
bool yap_config_get_bool(yap_config_t *config, const char *key, bool default_val);

/* 文件夹配置管理 */
int yap_folder_config_init(yap_folder_config_t *config);
void yap_folder_config_cleanup(yap_folder_config_t *config);
int yap_folder_config_load(yap_folder_config_t *config, const char *file_path);
int yap_folder_config_save(yap_folder_config_t *config, const char *file_path);
int yap_folder_config_add_folder(yap_folder_config_t *config, const char *path, int color);
int yap_folder_config_remove_folder(yap_folder_config_t *config, const char *path);
bool yap_folder_config_matches(yap_folder_config_t *config, const char *file_path);

/* 按键映射配置管理 */
int yap_keymap_config_init(yap_keymap_config_t *config);
void yap_keymap_config_cleanup(yap_keymap_config_t *config);
int yap_keymap_config_load(yap_keymap_config_t *config, const char *file_path);
int yap_keymap_config_save(yap_keymap_config_t *config, const char *file_path);
int yap_keymap_config_set_key(yap_keymap_config_t *config, const char *action, int key);
int yap_keymap_config_get_key(yap_keymap_config_t *config, const char *action);

/* 杂项配置管理 */
int yap_etc_config_init(yap_etc_config_t *config);
void yap_etc_config_cleanup(yap_etc_config_t *config);
int yap_etc_config_load(yap_etc_config_t *config, const char *file_path);
int yap_etc_config_save(yap_etc_config_t *config, const char *file_path);

/* 默认配置 */
void yap_config_set_defaults(yap_config_t *config);
void yap_folder_config_set_defaults(yap_folder_config_t *config);
void yap_keymap_config_set_defaults(yap_keymap_config_t *config);
void yap_etc_config_set_defaults(yap_etc_config_t *config);

/* 配置验证 */
int yap_config_validate(yap_config_t *config);
int yap_folder_config_validate(yap_folder_config_t *config);
int yap_keymap_config_validate(yap_keymap_config_t *config);
int yap_etc_config_validate(yap_etc_config_t *config);

/* 路径处理 */
char *yap_config_expand_path(const char *path);
char *yap_config_get_config_dir(void);
char *yap_config_get_data_dir(void);

/* 配置监听 */
int yap_config_watch_file(const char *file_path, void (*callback)(const char *));
void yap_config_unwatch_file(const char *file_path);

/* 导入导出 */
int yap_config_export(yap_config_t *config, const char *file_path);
int yap_config_import(yap_config_t *config, const char *file_path);

#endif /* YAP_CONFIG_H */