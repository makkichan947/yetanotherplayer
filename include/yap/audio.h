/**
 * @file audio.h
 * @brief 音频处理模块头文件
 * @author Yaku Makki
 * @version 1.0.0
 */

#ifndef YAP_AUDIO_H
#define YAP_AUDIO_H

#include "core.h"

/* 音频设备参数 */
#define YAP_AUDIO_DEVICE_DEFAULT "default"
#define YAP_AUDIO_LATENCY_MS    50
#define YAP_AUDIO_BUFFER_COUNT  4

/* 音频处理标志 */
#define YAP_AUDIO_FLAG_NORMALIZE  (1 << 0)
#define YAP_AUDIO_FLAG_EQ         (1 << 1)
#define YAP_AUDIO_FLAG_COMPRESS   (1 << 2)
#define YAP_AUDIO_FLAG_LIMITER    (1 << 3)

/* 均衡器类型 */
typedef enum {
    YAP_EQ_FLAT       = 0,
    YAP_EQ_ROCK       = 1,
    YAP_EQ_POP        = 2,
    YAP_EQ_JAZZ       = 3,
    YAP_EQ_CLASSICAL  = 4,
    YAP_EQ_ELECTRONIC = 5,
    YAP_EQ_CUSTOM     = 6
} yap_eq_preset_t;

/* 音频设备信息 */
typedef struct {
    char name[256];        /* 设备名称 */
    char description[256]; /* 设备描述 */
    int max_channels;      /* 最大声道数 */
    int sample_rates[16];  /* 支持的采样率 */
    int rate_count;        /* 采样率数量 */
    bool is_default;       /* 是否为默认设备 */
} yap_audio_device_t;

/* 音频处理上下文 */
typedef struct {
    yap_audio_device_t device;     /* 音频设备 */
    int sample_rate;       /* 采样率 */
    int channels;          /* 声道数 */
    int buffer_size;       /* 缓冲区大小 */
    int flags;             /* 处理标志 */
    yap_eq_preset_t eq_preset;     /* 均衡器预设 */
    float eq_gains[10];    /* 均衡器增益 */
    float volume;          /* 音量(0.0-1.0) */
    float fade_in_time;    /* 淡入时间 */
    float fade_out_time;   /* 淡出时间 */
    bool fade_enabled;     /* 淡入淡出使能 */
    void *device_handle;   /* 设备句柄 */
    void *buffer;          /* 音频缓冲区 */
} yap_audio_context_t;

/* 频谱分析上下文 */
typedef struct {
    int fft_size;          /* FFT大小 */
    int window_size;       /* 窗口大小 */
    int hop_size;          /* 跳跃大小 */
    float *window_buffer;  /* 窗口缓冲区 */
    float *fft_input;      /* FFT输入缓冲区 */
    float *fft_output;     /* FFT输出缓冲区 */
    float *spectrum_data;  /* 频谱数据 */
    int spectrum_size;     /* 频谱数据大小 */
    float *window_function; /* 窗函数 */
    int frame_count;       /* 帧计数 */
} yap_spectrum_context_t;

/* 音频处理函数声明 */
int yap_audio_init(yap_audio_context_t *ctx);
void yap_audio_cleanup(yap_audio_context_t *ctx);
int yap_audio_open_device(yap_audio_context_t *ctx, const char *device_name);
void yap_audio_close_device(yap_audio_context_t *ctx);
int yap_audio_start(yap_audio_context_t *ctx);
int yap_audio_stop(yap_audio_context_t *ctx);

/* 音频数据处理 */
int yap_audio_process_frame(yap_audio_context_t *ctx, yap_audio_frame_t *frame);
int yap_audio_apply_effects(yap_audio_context_t *ctx, float *buffer, int frame_count);
int yap_audio_apply_fade(yap_audio_context_t *ctx, float *buffer, int frame_count,
                        bool is_start, bool is_end);

/* 频谱分析 */
int yap_spectrum_init(yap_spectrum_context_t *ctx, int fft_size, int window_size);
void yap_spectrum_cleanup(yap_spectrum_context_t *ctx);
int yap_spectrum_process(yap_spectrum_context_t *ctx, const float *audio_data,
                        yap_spectrum_data_t *output);
int yap_spectrum_compute_fft(yap_spectrum_context_t *ctx, const float *input,
                           float *magnitude);

/* 设备管理 */
int yap_audio_get_devices(yap_audio_device_t **devices, int *count);
void yap_audio_free_devices(yap_audio_device_t *devices);
const yap_audio_device_t *yap_audio_get_default_device(void);

/* 音量控制 */
int yap_audio_set_volume(yap_audio_context_t *ctx, float volume);
float yap_audio_get_volume(yap_audio_context_t *ctx);

/* 均衡器控制 */
int yap_audio_set_eq_preset(yap_audio_context_t *ctx, yap_eq_preset_t preset);
int yap_audio_set_eq_gains(yap_audio_context_t *ctx, const float *gains);
int yap_audio_get_eq_gains(yap_audio_context_t *ctx, float *gains);

/* 淡入淡出控制 */
int yap_audio_enable_fade(yap_audio_context_t *ctx, bool enable);
int yap_audio_set_fade_times(yap_audio_context_t *ctx, float fade_in, float fade_out);

/* 音频格式检测和转换 */
yap_audio_format_t yap_audio_detect_format(const char *file_path);
int yap_audio_convert_format(const yap_audio_frame_t *input, yap_audio_frame_t *output,
                           yap_audio_format_t target_format);

/* 音频文件读取 */
int yap_audio_load_file(const char *file_path, yap_audio_frame_t *frame);
int yap_audio_save_file(const char *file_path, const yap_audio_frame_t *frame);

/* 性能优化函数（汇编实现） */
void yap_audio_normalize_fast(float *buffer, int sample_count);
void yap_audio_apply_gain_fast(float *buffer, int sample_count, float gain);
void yap_audio_mix_buffers_fast(float *dst, const float *src, int sample_count);

/* SIMD优化版本 */
#ifdef YAP_SIMD_SUPPORT
void yap_audio_process_simd(yap_audio_context_t *ctx, float *buffer, int frame_count);
void yap_spectrum_compute_simd(yap_spectrum_context_t *ctx, const float *audio_data);
#endif

#endif /* YAP_AUDIO_H */