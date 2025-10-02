/**
 * @file core.h
 * @brief YetAnotherPlayer核心类型定义和常量
 * @author Yaku Makki
 * @version 1.0.0
 */

#ifndef YAP_CORE_H
#define YAP_CORE_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "arch/x86_64.h"

/* 版本信息 */
#define YAP_VERSION_MAJOR 1
#define YAP_VERSION_MINOR 0
#define YAP_VERSION_PATCH 0
#define YAP_VERSION_STRING "1.0.0"

/* 程序信息 */
#define YAP_NAME "YetAnotherPlayer"
#define YAP_NAME_SHORT "yap"
#define YAP_DESCRIPTION "终端音乐播放器，支持多种音频源和频谱可视化"

/* 编译特性 */
#define YAP_ENABLE_SPECTRUM 1
#define YAP_ENABLE_FADE     1
#define YAP_ENABLE_THEMES   1
#define YAP_ENABLE_SOURCES  1

/* 音频参数 */
#define YAP_SAMPLE_RATE     44100
#define YAP_CHANNELS        2
#define YAP_BIT_DEPTH       16
#define YAP_BUFFER_SIZE     4096
#define YAP_MAX_AUDIO_FILES 10000

/* 频谱分析参数 */
#define YAP_SPECTRUM_BANDS  64
#define YAP_SPECTRUM_MIN_FREQ 20
#define YAP_SPECTRUM_MAX_FREQ 20000
#define YAP_SPECTRUM_WINDOW_SIZE 2048

/* UI参数 */
#define YAP_UI_MIN_WIDTH    80
#define YAP_UI_MIN_HEIGHT   24
#define YAP_UI_SIDEBAR_WIDTH 30
#define YAP_UI_SPECTRUM_WIDTH 50
#define YAP_UI_INFO_HEIGHT  5

/* 颜色定义 */
#define YAP_COLOR_BLACK     0
#define YAP_COLOR_RED       1
#define YAP_COLOR_GREEN     2
#define YAP_COLOR_YELLOW    3
#define YAP_COLOR_BLUE      4
#define YAP_COLOR_MAGENTA   5
#define YAP_COLOR_CYAN      6
#define YAP_COLOR_WHITE     7

/* 标签颜色 */
#define YAP_TAG_RED         1
#define YAP_TAG_ORANGE      (1 | 2)  /* Red + Green */
#define YAP_TAG_YELLOW      (2 | 3)  /* Green + Yellow */
#define YAP_TAG_GREEN       2
#define YAP_TAG_BLUE        4
#define YAP_TAG_PURPLE      (4 | 5)  /* Blue + Magenta */

/* 播放状态 */
typedef enum {
    YAP_STATE_STOPPED = 0,
    YAP_STATE_PLAYING = 1,
    YAP_STATE_PAUSED  = 2,
    YAP_STATE_LOADING = 3,
    YAP_STATE_ERROR   = 4
} yap_playback_state_t;

/* 音频格式 */
typedef enum {
    YAP_FORMAT_UNKNOWN = 0,
    YAP_FORMAT_MP3     = 1,
    YAP_FORMAT_WAV     = 2,
    YAP_FORMAT_FLAC    = 3,
    YAP_FORMAT_OGG     = 4,
    YAP_FORMAT_M4A     = 5
} yap_audio_format_t;

/* 媒体源类型 */
typedef enum {
    YAP_SOURCE_LOCAL   = 0,
    YAP_SOURCE_NETEASE = 1,
    YAP_SOURCE_QQMUSIC = 2,
    YAP_SOURCE_KUGOU   = 3
} yap_source_type_t;

/* 播放模式 */
typedef enum {
    YAP_MODE_LOOP_ALL    = 0,
    YAP_MODE_LOOP_SINGLE = 1,
    YAP_MODE_SHUFFLE     = 2,
    YAP_MODE_RANDOM      = 3
} yap_playback_mode_t;

/* 错误码 */
typedef enum {
    YAP_SUCCESS         = 0,
    YAP_ERROR_FILE_NOT_FOUND = -1,
    YAP_ERROR_AUDIO_DECODE   = -2,
    YAP_ERROR_NETWORK        = -3,
    YAP_ERROR_CONFIG         = -4,
    YAP_ERROR_UI_INIT        = -5,
    YAP_ERROR_AUDIO_INIT     = -6,
    YAP_ERROR_MEMORY         = -7,
    YAP_ERROR_PERMISSION     = -8,
    YAP_ERROR_FORMAT         = -9,
    YAP_ERROR_BUSY           = -10
} yap_error_t;

/* 音频帧结构 */
typedef struct {
    float *data;           /* 音频数据 */
    int sample_count;      /* 采样点数量 */
    int channels;          /* 声道数 */
    int sample_rate;       /* 采样率 */
    yap_audio_format_t format; /* 音频格式 */
} yap_audio_frame_t;

/* 频谱数据结构 */
typedef struct {
    float *bands;          /* 频谱数据 */
    int band_count;        /* 频段数量 */
    float max_value;       /* 最大值 */
    float min_value;       /* 最小值 */
    float average;         /* 平均值 */
} yap_spectrum_data_t;

/* 音乐文件信息 */
typedef struct {
    char title[256];       /* 标题 */
    char artist[256];      /* 艺术家 */
    char album[256];       /* 专辑 */
    char file_path[512];   /* 文件路径 */
    yap_audio_format_t format; /* 音频格式 */
    int duration;          /* 时长(秒) */
    int bitrate;           /* 比特率 */
    int sample_rate;       /* 采样率 */
    int channels;          /* 声道数 */
    size_t file_size;      /* 文件大小 */
    yap_source_type_t source_type; /* 来源类型 */
    int quality_score;     /* 质量评分 */
} yap_music_info_t;

/* 文件夹信息 */
typedef struct yap_folder_t {
    char name[256];        /* 文件夹名称 */
    char path[512];        /* 文件夹路径 */
    int color_tag;         /* 颜色标签 */
    struct yap_folder_t *parent; /* 父文件夹 */
    struct yap_folder_t **children; /* 子文件夹列表 */
    int child_count;       /* 子文件夹数量 */
    yap_music_info_t **files; /* 文件列表 */
    int file_count;        /* 文件数量 */
    bool expanded;         /* 是否展开 */
    bool has_music;        /* 是否包含音乐文件 */
} yap_folder_t;

/* 播放队列项 */
typedef struct yap_queue_item_t {
    yap_music_info_t *music_info; /* 音乐信息 */
    struct yap_queue_item_t *next; /* 下一项 */
    struct yap_queue_item_t *prev; /* 上一项 */
    int queue_position;    /* 队列位置 */
} yap_queue_item_t;

/* 播放器状态 */
typedef struct {
    yap_playback_state_t state;    /* 播放状态 */
    yap_playback_mode_t mode;      /* 播放模式 */
    yap_music_info_t *current_music; /* 当前音乐 */
    yap_queue_item_t *playlist;    /* 播放列表 */
    yap_queue_item_t *current_item; /* 当前播放项 */
    int volume;            /* 音量(0-100) */
    int position;          /* 当前播放位置(秒) */
    int duration;          /* 总时长(秒) */
    bool spectrum_enabled; /* 是否启用频谱显示 */
    bool fade_enabled;     /* 是否启用淡入淡出 */
    float fade_in_time;    /* 淡入时间(秒) */
    float fade_out_time;   /* 淡出时间(秒) */
} yap_player_state_t;

/* 全局状态 */
extern yap_player_state_t yap_player_state;
extern yap_folder_t *yap_folder_root;
extern yap_spectrum_data_t yap_spectrum_data;

/* 核心函数声明 */
int yap_init(void);
void yap_cleanup(void);
int yap_main_loop(void);
void yap_signal_handler(int signal);

/* 播放控制 */
int yap_play(void);
int yap_pause(void);
int yap_stop(void);
int yap_next(void);
int yap_previous(void);
int yap_next_album(void);
int yap_previous_album(void);
int yap_set_position(int position);

/* 音量和淡入淡出控制 */
int yap_set_volume(int volume);
int yap_set_fade_times(float fade_in, float fade_out);

/* 文件夹管理 */
yap_folder_t *yap_folder_load_from_config(const char *config_path);
void yap_folder_free(yap_folder_t *folder);
void yap_folder_expand(yap_folder_t *folder);
void yap_folder_collapse(yap_folder_t *folder);
void yap_folder_expand_all(yap_folder_t *folder);
void yap_folder_collapse_all(yap_folder_t *folder);

/* 播放列表管理 */
int yap_playlist_add(yap_music_info_t *music);
int yap_playlist_remove(int position);
void yap_playlist_clear(void);
int yap_playlist_get_count(void);

/* 错误处理 */
const char *yap_error_string(yap_error_t error);
void yap_log_error(const char *file, int line, yap_error_t error, const char *message);

/* 内存管理宏 */
#define YAP_MALLOC(size) malloc(size)
#define YAP_CALLOC(count, size) calloc(count, size)
#define YAP_FREE(ptr) do { if(ptr) { free(ptr); ptr = NULL; } } while(0)

/* 日志宏 */
#define YAP_LOG_ERROR(msg) yap_log_error(__FILE__, __LINE__, YAP_SUCCESS, msg)
#define YAP_LOG_INFO(msg)  printf("[INFO] " msg "\n")
#define YAP_LOG_DEBUG(msg) printf("[DEBUG] " msg "\n")

/* 断言宏 */
#ifdef YAP_DEBUG
#define YAP_ASSERT(condition, message) \
    do { \
        if(!(condition)) { \
            yap_log_error(__FILE__, __LINE__, YAP_SUCCESS, "Assertion failed: " message); \
            exit(EXIT_FAILURE); \
        } \
    } while(0)
#else
#define YAP_ASSERT(condition, message) ((void)0)
#endif

#endif /* YAP_CORE_H */