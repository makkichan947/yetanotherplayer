/**
 * @file sources.h
 * @brief 媒体源管理模块头文件
 * @author Yaku Makki
 * @version 1.0.0
 */

#ifndef YAP_SOURCES_H
#define YAP_SOURCES_H

#include "core.h"

/* 媒体源配置 */
#define YAP_SOURCE_CONFIG_PATH "~/.config/yap/source/source.conf"
#define YAP_SOURCE_DATA_DIR    "~/.config/yap/source/source.d"
#define YAP_SOURCE_LIST_FILE   "sourcelist"
#define YAP_SOURCE_IGNORE_FILE ".sourceignore"

/* API密钥长度 */
#define YAP_API_KEY_LENGTH     64
#define YAP_COOKIE_LENGTH      512

/* 请求超时设置 */
#define YAP_REQUEST_TIMEOUT    30
#define YAP_RETRY_COUNT        3
#define YAP_RETRY_DELAY        1000

/* 媒体源状态 */
typedef enum {
    YAP_SOURCE_STATE_DISCONNECTED = 0,
    YAP_SOURCE_STATE_CONNECTING   = 1,
    YAP_SOURCE_STATE_CONNECTED    = 2,
    YAP_SOURCE_STATE_ERROR        = 3,
    YAP_SOURCE_STATE_AUTH_FAILED  = 4
} yap_source_state_t;

/* 音质等级 */
typedef enum {
    YAP_QUALITY_LOW      = 0,
    YAP_QUALITY_MEDIUM   = 1,
    YAP_QUALITY_HIGH     = 2,
    YAP_QUALITY_LOSSLESS = 3,
    YAP_QUALITY_HIFI     = 4
} yap_quality_level_t;

/* 网易云音乐API响应 */
typedef struct {
    char id[32];           /* 歌曲ID */
    char name[256];        /* 歌曲名称 */
    char artist[256];      /* 艺术家 */
    char album[256];       /* 专辑 */
    int duration;          /* 时长(毫秒) */
    yap_quality_level_t quality; /* 音质等级 */
    char url[512];         /* 播放地址 */
    char pic_url[512];     /* 封面地址 */
    int bitrate;           /* 比特率 */
    char format[16];       /* 音频格式 */
} yap_netease_track_t;

/* QQ音乐API响应 */
typedef struct {
    char songmid[32];      /* 歌曲MID */
    char songname[256];    /* 歌曲名称 */
    char singername[256];  /* 歌手名称 */
    char albumname[256];   /* 专辑名称 */
    int interval;          /* 时长(秒) */
    yap_quality_level_t quality; /* 音质等级 */
    char playurl[512];     /* 播放地址 */
    char albumpic[512];    /* 专辑封面 */
    int bitrate;           /* 比特率 */
    char format[16];       /* 音频格式 */
} yap_qqmusic_track_t;

/* 酷狗音乐API响应 */
typedef struct {
    char hash[64];         /* 歌曲哈希 */
    char songname[256];    /* 歌曲名称 */
    char singername[256];  /* 歌手名称 */
    char album_name[256];  /* 专辑名称 */
    int timelength;        /* 时长(秒) */
    yap_quality_level_t quality; /* 音质等级 */
    char play_url[512];    /* 播放地址 */
    char img_url[512];     /* 封面地址 */
    int bitrate;           /* 比特率 */
    int format;            /* 音频格式代码 */
} yap_kugou_track_t;

/* 本地文件信息 */
typedef struct {
    char file_path[512];   /* 文件路径 */
    char file_name[256];   /* 文件名 */
    char title[256];       /* 标题 */
    char artist[256];      /* 艺术家 */
    char album[256];       /* 专辑 */
    yap_audio_format_t format; /* 音频格式 */
    int duration;          /* 时长(秒) */
    int bitrate;           /* 比特率 */
    int sample_rate;       /* 采样率 */
    int channels;          /* 声道数 */
    size_t file_size;      /* 文件大小 */
    time_t modify_time;    /* 修改时间 */
} yap_local_file_t;

/* 媒体源基类 */
typedef struct yap_source_t {
    yap_source_type_t type;        /* 源类型 */
    char name[64];                 /* 源名称 */
    yap_source_state_t state;      /* 源状态 */
    bool enabled;                  /* 是否启用 */
    int priority;                  /* 优先级 */
    yap_quality_level_t min_quality; /* 最低音质要求 */
    void *api_data;                /* API相关数据 */
    struct yap_source_t *next;     /* 下一个源 */
} yap_source_t;

/* 网易云音乐源 */
typedef struct {
    yap_source_t base;             /* 基类 */
    char api_key[YAP_API_KEY_LENGTH]; /* API密钥 */
    char user_id[32];              /* 用户ID */
    char nickname[64];             /* 昵称 */
    yap_netease_track_t *playlist; /* 播放列表 */
    int playlist_size;             /* 播放列表大小 */
    int current_index;             /* 当前播放索引 */
} yap_netease_source_t;

/* QQ音乐源 */
typedef struct {
    yap_source_t base;             /* 基类 */
    char uin[16];                  /* QQ号 */
    char cookie[YAP_COOKIE_LENGTH]; /* Cookie */
    yap_qqmusic_track_t *playlist; /* 播放列表 */
    int playlist_size;             /* 播放列表大小 */
    int current_index;             /* 当前播放索引 */
} yap_qqmusic_source_t;

/* 酷狗音乐源 */
typedef struct {
    yap_source_t base;             /* 基类 */
    char token[128];               /* 访问令牌 */
    char userid[32];               /* 用户ID */
    yap_kugou_track_t *playlist;   /* 播放列表 */
    int playlist_size;             /* 播放列表大小 */
    int current_index;             /* 当前播放索引 */
} yap_kugou_source_t;

/* 本地文件源 */
typedef struct {
    yap_source_t base;             /* 基类 */
    char *watch_dirs;              /* 监视目录列表 */
    int watch_dir_count;           /* 监视目录数量 */
    yap_local_file_t *file_list;   /* 文件列表 */
    int file_count;                /* 文件数量 */
    time_t last_scan_time;         /* 最后扫描时间 */
} yap_local_source_t;

/* 媒体源管理器 */
typedef struct {
    yap_source_t *sources;         /* 源列表 */
    int source_count;              /* 源数量 */
    yap_source_t *active_source;   /* 当前活动源 */
    char config_path[512];         /* 配置文件路径 */
    char data_dir[512];            /* 数据目录 */
    bool auto_reload;              /* 自动重载 */
    time_t last_update;            /* 最后更新时间 */
} yap_source_manager_t;

/* 媒体源函数声明 */
int yap_sources_init(yap_source_manager_t *manager);
void yap_sources_cleanup(yap_source_manager_t *manager);
int yap_sources_load_config(yap_source_manager_t *manager, const char *config_path);
int yap_sources_save_config(yap_source_manager_t *manager);

/* 源管理 */
yap_source_t *yap_sources_create_source(yap_source_type_t type, const char *name);
void yap_sources_destroy_source(yap_source_t *source);
int yap_sources_add_source(yap_source_manager_t *manager, yap_source_t *source);
int yap_sources_remove_source(yap_source_manager_t *manager, const char *name);
yap_source_t *yap_sources_get_source(yap_source_manager_t *manager, const char *name);
yap_source_t *yap_sources_get_best_source(yap_source_manager_t *manager);

/* 搜索和播放列表 */
int yap_sources_search_music(yap_source_manager_t *manager, const char *keyword,
                           yap_music_info_t **results, int *count);
int yap_sources_get_playlist(yap_source_manager_t *manager, const char *playlist_id,
                           yap_music_info_t **tracks, int *count);
int yap_sources_get_similar_songs(yap_source_manager_t *manager, const yap_music_info_t *song,
                                yap_music_info_t **similar, int *count);

/* 网易云音乐源操作 */
yap_netease_source_t *yap_netease_create(const char *api_key);
void yap_netease_destroy(yap_netease_source_t *source);
int yap_netease_login(yap_netease_source_t *source, const char *phone, const char *password);
int yap_netease_search(yap_netease_source_t *source, const char *keyword,
                      yap_netease_track_t **results, int *count);
int yap_netease_get_track_url(yap_netease_source_t *source, const char *track_id,
                             yap_quality_level_t quality, char *url, int url_size);

/* QQ音乐源操作 */
yap_qqmusic_source_t *yap_qqmusic_create(const char *uin);
void yap_qqmusic_destroy(yap_qqmusic_source_t *source);
int yap_qqmusic_login(yap_qqmusic_source_t *source, const char *cookie);
int yap_qqmusic_search(yap_qqmusic_source_t *source, const char *keyword,
                      yap_qqmusic_track_t **results, int *count);
int yap_qqmusic_get_track_url(yap_qqmusic_source_t *source, const char *songmid,
                             yap_quality_level_t quality, char *url, int url_size);

/* 酷狗音乐源操作 */
yap_kugou_source_t *yap_kugou_create(const char *token);
void yap_kugou_destroy(yap_kugou_source_t *source);
int yap_kugou_login(yap_kugou_source_t *source, const char *username, const char *password);
int yap_kugou_search(yap_kugou_source_t *source, const char *keyword,
                    yap_kugou_track_t **results, int *count);
int yap_kugou_get_track_url(yap_kugou_source_t *source, const char *hash,
                           yap_quality_level_t quality, char *url, int url_size);

/* 本地文件源操作 */
yap_local_source_t *yap_local_create(void);
void yap_local_destroy(yap_local_source_t *source);
int yap_local_scan_directory(yap_local_source_t *source, const char *dir_path);
int yap_local_add_watch_dir(yap_local_source_t *source, const char *dir_path);
int yap_local_remove_watch_dir(yap_local_source_t *source, const char *dir_path);
int yap_local_get_files(yap_local_source_t *source, yap_local_file_t **files, int *count);

/* 音乐信息转换 */
yap_music_info_t *yap_netease_to_music_info(const yap_netease_track_t *track);
yap_music_info_t *yap_qqmusic_to_music_info(const yap_qqmusic_track_t *track);
yap_music_info_t *yap_kugou_to_music_info(const yap_kugou_track_t *track);
yap_music_info_t *yap_local_to_music_info(const yap_local_file_t *file);

/* 网络请求工具 */
int yap_http_get(const char *url, char *response, int max_size, int timeout);
int yap_http_post(const char *url, const char *data, char *response, int max_size, int timeout);
int yap_http_download(const char *url, const char *file_path, int timeout);

/* 缓存管理 */
int yap_cache_init(const char *cache_dir);
void yap_cache_cleanup(void);
int yap_cache_store(const char *key, const void *data, size_t size);
int yap_cache_load(const char *key, void *data, size_t size);
void yap_cache_clear(void);

/* 质量选择算法 */
yap_music_info_t *yap_sources_select_best_quality(yap_music_info_t **candidates, int count);
int yap_sources_compare_quality(const yap_music_info_t *a, const yap_music_info_t *b);

#endif /* YAP_SOURCES_H */