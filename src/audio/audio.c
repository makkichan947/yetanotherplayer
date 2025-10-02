/**
 * @file audio.c
 * @brief 音频处理主模块实现
 * @author Yaku Makki
 * @version 1.0.0
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <alsa/asoundlib.h>

#include "yap/core.h"
#include "yap/audio.h"
#include "yap/utils.h"

/* ALSA设备句柄 */
static snd_pcm_t *alsa_handle = NULL;
static snd_pcm_hw_params_t *alsa_params = NULL;
static snd_pcm_sw_params_t *alsa_swparams = NULL;

/* 音频缓冲区 */
static float *audio_buffer = NULL;
static size_t buffer_size = 0;

/* 音频处理标志 */
static bool audio_initialized = false;

/**
 * 初始化音频系统
 */
int yap_audio_init(yap_audio_context_t *ctx) {
    if (!ctx) {
        return YAP_ERROR_INVALID_PARAM;
    }

    YAP_LOG_INFO(&logger, "初始化音频系统");

    /* 设置默认参数 */
    memset(ctx, 0, sizeof(yap_audio_context_t));
    strcpy(ctx->device.name, "默认设备");
    strcpy(ctx->device.description, "默认ALSA音频设备");
    ctx->device.max_channels = 2;
    ctx->device.sample_rates[0] = 44100;
    ctx->device.sample_rates[1] = 48000;
    ctx->device.sample_rates[2] = 96000;
    ctx->device.rate_count = 3;
    ctx->device.is_default = true;

    ctx->sample_rate = YAP_SAMPLE_RATE;
    ctx->channels = YAP_CHANNELS;
    ctx->buffer_size = YAP_BUFFER_SIZE;
    ctx->flags = YAP_AUDIO_FLAG_NORMALIZE;
    ctx->eq_preset = YAP_EQ_FLAT;
    ctx->volume = 0.5f;
    ctx->fade_in_time = 2.0f;
    ctx->fade_out_time = 3.0f;
    ctx->fade_enabled = true;

    /* 设置默认均衡器增益 */
    for (int i = 0; i < 10; i++) {
        ctx->eq_gains[i] = 0.0f;
    }

    /* 分配音频缓冲区 */
    buffer_size = ctx->buffer_size * ctx->channels * sizeof(float);
    audio_buffer = YAP_MALLOC(buffer_size);
    if (!audio_buffer) {
        YAP_LOG_ERROR(&logger, "无法分配音频缓冲区");
        return YAP_ERROR_MEMORY;
    }

    audio_initialized = true;
    YAP_LOG_INFO(&logger, "音频系统初始化完成");
    return YAP_SUCCESS;
}

/**
 * 清理音频系统
 */
void yap_audio_cleanup(yap_audio_context_t *ctx) {
    YAP_LOG_INFO(&logger, "清理音频系统");

    if (alsa_handle) {
        snd_pcm_close(alsa_handle);
        alsa_handle = NULL;
    }

    if (alsa_params) {
        snd_pcm_hw_params_free(alsa_params);
        alsa_params = NULL;
    }

    if (alsa_swparams) {
        snd_pcm_sw_params_free(alsa_swparams);
        alsa_swparams = NULL;
    }

    if (audio_buffer) {
        YAP_FREE(audio_buffer);
        audio_buffer = NULL;
        buffer_size = 0;
    }

    audio_initialized = false;
    YAP_LOG_INFO(&logger, "音频系统清理完成");
}

/**
 * 打开音频设备
 */
int yap_audio_open_device(yap_audio_context_t *ctx, const char *device_name) {
    int ret;
    snd_pcm_format_t format = SND_PCM_FORMAT_FLOAT_LE;

    if (!ctx || !device_name) {
        return YAP_ERROR_INVALID_PARAM;
    }

    YAP_LOG_INFO(&logger, "打开音频设备: %s", device_name);

    /* 关闭已打开的设备 */
    if (alsa_handle) {
        snd_pcm_close(alsa_handle);
        alsa_handle = NULL;
    }

    /* 打开PCM设备 */
    ret = snd_pcm_open(&alsa_handle, device_name, SND_PCM_STREAM_PLAYBACK, 0);
    if (ret < 0) {
        YAP_LOG_ERROR(&logger, "无法打开音频设备 %s: %s", device_name, snd_strerror(ret));
        return YAP_ERROR_AUDIO_DEVICE;
    }

    /* 分配硬件参数结构 */
    snd_pcm_hw_params_malloc(&alsa_params);

    /* 初始化硬件参数 */
    ret = snd_pcm_hw_params_any(alsa_handle, alsa_params);
    if (ret < 0) {
        YAP_LOG_ERROR(&logger, "无法初始化硬件参数: %s", snd_strerror(ret));
        goto error;
    }

    /* 设置访问类型 */
    ret = snd_pcm_hw_params_set_access(alsa_handle, alsa_params, SND_PCM_ACCESS_RW_INTERLEAVED);
    if (ret < 0) {
        YAP_LOG_ERROR(&logger, "无法设置访问类型: %s", snd_strerror(ret));
        goto error;
    }

    /* 设置音频格式 */
    ret = snd_pcm_hw_params_set_format(alsa_handle, alsa_params, format);
    if (ret < 0) {
        YAP_LOG_ERROR(&logger, "无法设置音频格式: %s", snd_strerror(ret));
        goto error;
    }

    /* 设置采样率 */
    ret = snd_pcm_hw_params_set_rate(alsa_handle, alsa_params, ctx->sample_rate, 0);
    if (ret < 0) {
        YAP_LOG_ERROR(&logger, "无法设置采样率 %d: %s", ctx->sample_rate, snd_strerror(ret));
        goto error;
    }

    /* 设置声道数 */
    ret = snd_pcm_hw_params_set_channels(alsa_handle, alsa_params, ctx->channels);
    if (ret < 0) {
        YAP_LOG_ERROR(&logger, "无法设置声道数 %d: %s", ctx->channels, snd_strerror(ret));
        goto error;
    }

    /* 设置缓冲区大小 */
    snd_pcm_uframes_t buffer_frames = ctx->buffer_size;
    ret = snd_pcm_hw_params_set_buffer_size_near(alsa_handle, alsa_params, &buffer_frames);
    if (ret < 0) {
        YAP_LOG_ERROR(&logger, "无法设置缓冲区大小: %s", snd_strerror(ret));
        goto error;
    }

    /* 设置周期大小 */
    snd_pcm_uframes_t period_frames = ctx->buffer_size / 4;
    ret = snd_pcm_hw_params_set_period_size_near(alsa_handle, alsa_params, &period_frames, NULL);
    if (ret < 0) {
        YAP_LOG_ERROR(&logger, "无法设置周期大小: %s", snd_strerror(ret));
        goto error;
    }

    /* 应用硬件参数 */
    ret = snd_pcm_hw_params(alsa_handle, alsa_params);
    if (ret < 0) {
        YAP_LOG_ERROR(&logger, "无法应用硬件参数: %s", snd_strerror(ret));
        goto error;
    }

    /* 分配软件参数结构 */
    snd_pcm_sw_params_malloc(&alsa_swparams);

    /* 获取软件参数 */
    ret = snd_pcm_sw_params_current(alsa_handle, alsa_swparams);
    if (ret < 0) {
        YAP_LOG_ERROR(&logger, "无法获取软件参数: %s", snd_strerror(ret));
        goto error;
    }

    /* 设置启动阈值 */
    ret = snd_pcm_sw_params_set_start_threshold(alsa_handle, alsa_swparams, buffer_frames / 2);
    if (ret < 0) {
        YAP_LOG_ERROR(&logger, "无法设置启动阈值: %s", snd_strerror(ret));
        goto error;
    }

    /* 设置可用最小大小 */
    ret = snd_pcm_sw_params_set_avail_min(alsa_handle, alsa_swparams, period_frames);
    if (ret < 0) {
        YAP_LOG_ERROR(&logger, "无法设置可用最小大小: %s", snd_strerror(ret));
        goto error;
    }

    /* 应用软件参数 */
    ret = snd_pcm_sw_params(alsa_handle, alsa_swparams);
    if (ret < 0) {
        YAP_LOG_ERROR(&logger, "无法应用软件参数: %s", snd_strerror(ret));
        goto error;
    }

    /* 更新上下文 */
    ctx->device_handle = alsa_handle;
    strcpy(ctx->device.name, device_name);

    YAP_LOG_INFO(&logger, "音频设备打开成功: %s", device_name);
    return YAP_SUCCESS;

error:
    if (alsa_handle) {
        snd_pcm_close(alsa_handle);
        alsa_handle = NULL;
    }
    return YAP_ERROR_AUDIO_DEVICE;
}

/**
 * 关闭音频设备
 */
void yap_audio_close_device(yap_audio_context_t *ctx) {
    if (alsa_handle) {
        snd_pcm_close(alsa_handle);
        alsa_handle = NULL;
        ctx->device_handle = NULL;
        YAP_LOG_INFO(&logger, "音频设备已关闭");
    }
}

/**
 * 启动音频播放
 */
int yap_audio_start(yap_audio_context_t *ctx) {
    int ret;

    if (!alsa_handle) {
        return YAP_ERROR_AUDIO_DEVICE;
    }

    /* 准备PCM设备 */
    ret = snd_pcm_prepare(alsa_handle);
    if (ret < 0) {
        YAP_LOG_ERROR(&logger, "无法准备PCM设备: %s", snd_strerror(ret));
        return YAP_ERROR_AUDIO_DEVICE;
    }

    YAP_LOG_INFO(&logger, "音频播放已启动");
    return YAP_SUCCESS;
}

/**
 * 停止音频播放
 */
int yap_audio_stop(yap_audio_context_t *ctx) {
    int ret;

    if (!alsa_handle) {
        return YAP_SUCCESS;
    }

    /* 清空缓冲区 */
    ret = snd_pcm_drop(alsa_handle);
    if (ret < 0) {
        YAP_LOG_WARN(&logger, "清空缓冲区失败: %s", snd_strerror(ret));
    }

    YAP_LOG_INFO(&logger, "音频播放已停止");
    return YAP_SUCCESS;
}

/**
 * 处理音频帧
 */
int yap_audio_process_frame(yap_audio_context_t *ctx, yap_audio_frame_t *frame) {
    int ret;
    snd_pcm_sframes_t frames_written;

    if (!ctx || !frame || !frame->data) {
        return YAP_ERROR_INVALID_PARAM;
    }

    /* 复制帧数据到缓冲区 */
    memcpy(audio_buffer, frame->data, frame->sample_count * ctx->channels * sizeof(float));

    /* 应用音量 */
    yap_audio_apply_gain_fast(audio_buffer, frame->sample_count * ctx->channels, ctx->volume);

    /* 应用均衡器 */
    if (ctx->eq_preset != YAP_EQ_FLAT) {
        /* TODO: 应用均衡器效果 */
    }

    /* 应用淡入淡出 */
    if (ctx->fade_enabled) {
        /* TODO: 应用淡入淡出效果 */
    }

    /* 写入音频设备 */
    frames_written = snd_pcm_writei(alsa_handle, audio_buffer,
                                   frame->sample_count * ctx->channels);
    if (frames_written < 0) {
        /* 处理缓冲区欠载 */
        if (frames_written == -EPIPE) {
            YAP_LOG_WARN(&logger, "缓冲区欠载，重新准备设备");
            snd_pcm_prepare(alsa_handle);
            return YAP_ERROR_AUDIO_UNDERFLOW;
        } else {
            YAP_LOG_ERROR(&logger, "音频写入失败: %s", snd_strerror(frames_written));
            return YAP_ERROR_AUDIO_WRITE;
        }
    }

    if (frames_written != frame->sample_count * ctx->channels) {
        YAP_LOG_WARN(&logger, "音频写入不完整: %ld/%d",
                    frames_written, frame->sample_count * ctx->channels);
    }

    return YAP_SUCCESS;
}

/**
 * 设置音量
 */
int yap_audio_set_volume(yap_audio_context_t *ctx, float volume) {
    if (!ctx) {
        return YAP_ERROR_INVALID_PARAM;
    }

    ctx->volume = YAP_CLAMP(volume, 0.0f, 1.0f);
    YAP_LOG_DEBUG(&logger, "音频音量设置为: %.2f", ctx->volume);
    return YAP_SUCCESS;
}

/**
 * 获取音量
 */
float yap_audio_get_volume(yap_audio_context_t *ctx) {
    if (!ctx) {
        return 0.0f;
    }

    return ctx->volume;
}

/**
 * 设置均衡器预设
 */
int yap_audio_set_eq_preset(yap_audio_context_t *ctx, yap_eq_preset_t preset) {
    if (!ctx) {
        return YAP_ERROR_INVALID_PARAM;
    }

    ctx->eq_preset = preset;

    /* 根据预设设置增益 */
    switch (preset) {
        case YAP_EQ_FLAT:
            for (int i = 0; i < 10; i++) {
                ctx->eq_gains[i] = 0.0f;
            }
            break;
        case YAP_EQ_ROCK:
            ctx->eq_gains[0] = -2.0f;  /* 低频衰减 */
            ctx->eq_gains[1] = 2.0f;   /* 中低频提升 */
            ctx->eq_gains[2] = 3.0f;   /* 中频提升 */
            ctx->eq_gains[3] = -1.0f;  /* 中高频衰减 */
            ctx->eq_gains[4] = 1.0f;   /* 高频提升 */
            break;
        case YAP_EQ_POP:
            ctx->eq_gains[0] = 2.0f;   /* 低频提升 */
            ctx->eq_gains[1] = 1.0f;   /* 中低频提升 */
            ctx->eq_gains[2] = -1.0f;  /* 中频衰减 */
            ctx->eq_gains[3] = 2.0f;   /* 中高频提升 */
            ctx->eq_gains[4] = 3.0f;   /* 高频提升 */
            break;
        case YAP_EQ_JAZZ:
            ctx->eq_gains[0] = 3.0f;   /* 低频提升 */
            ctx->eq_gains[1] = 2.0f;   /* 中低频提升 */
            ctx->eq_gains[2] = 0.0f;   /* 中频平直 */
            ctx->eq_gains[3] = 2.0f;   /* 中高频提升 */
            ctx->eq_gains[4] = 1.0f;   /* 高频提升 */
            break;
        case YAP_EQ_CLASSICAL:
            ctx->eq_gains[0] = 1.0f;   /* 低频提升 */
            ctx->eq_gains[1] = 0.0f;   /* 中低频平直 */
            ctx->eq_gains[2] = -1.0f;  /* 中频衰减 */
            ctx->eq_gains[3] = 1.0f;   /* 中高频提升 */
            ctx->eq_gains[4] = 2.0f;   /* 高频提升 */
            break;
        case YAP_EQ_ELECTRONIC:
            ctx->eq_gains[0] = 4.0f;   /* 低频大幅提升 */
            ctx->eq_gains[1] = 2.0f;   /* 中低频提升 */
            ctx->eq_gains[2] = -2.0f;  /* 中频衰减 */
            ctx->eq_gains[3] = 1.0f;   /* 中高频提升 */
            ctx->eq_gains[4] = 3.0f;   /* 高频提升 */
            break;
        case YAP_EQ_CUSTOM:
            /* 保持当前增益设置 */
            break;
    }

    YAP_LOG_INFO(&logger, "均衡器设置为: %d", preset);
    return YAP_SUCCESS;
}

/**
 * 设置均衡器增益
 */
int yap_audio_set_eq_gains(yap_audio_context_t *ctx, const float *gains) {
    if (!ctx || !gains) {
        return YAP_ERROR_INVALID_PARAM;
    }

    memcpy(ctx->eq_gains, gains, sizeof(float) * 10);
    ctx->eq_preset = YAP_EQ_CUSTOM;

    YAP_LOG_DEBUG(&logger, "均衡器增益已更新");
    return YAP_SUCCESS;
}

/**
 * 获取均衡器增益
 */
int yap_audio_get_eq_gains(yap_audio_context_t *ctx, float *gains) {
    if (!ctx || !gains) {
        return YAP_ERROR_INVALID_PARAM;
    }

    memcpy(gains, ctx->eq_gains, sizeof(float) * 10);
    return YAP_SUCCESS;
}

/**
 * 启用淡入淡出
 */
int yap_audio_enable_fade(yap_audio_context_t *ctx, bool enable) {
    if (!ctx) {
        return YAP_ERROR_INVALID_PARAM;
    }

    ctx->fade_enabled = enable;
    YAP_LOG_INFO(&logger, "淡入淡出%s", enable ? "启用" : "禁用");
    return YAP_SUCCESS;
}

/**
 * 设置淡入淡出时间
 */
int yap_audio_set_fade_times(yap_audio_context_t *ctx, float fade_in, float fade_out) {
    if (!ctx) {
        return YAP_ERROR_INVALID_PARAM;
    }

    ctx->fade_in_time = YAP_MAX(fade_in, 0.0f);
    ctx->fade_out_time = YAP_MAX(fade_out, 0.0f);

    YAP_LOG_DEBUG(&logger, "淡入淡出时间设置为: %.1f秒 -> %.1f秒",
                 ctx->fade_in_time, ctx->fade_out_time);
    return YAP_SUCCESS;
}

/**
 * 应用增益（快速版本，使用汇编优化）
 */
void yap_audio_apply_gain_fast(float *buffer, int sample_count, float gain) {
    if (!buffer || sample_count <= 0 || gain < 0.0f) {
        return;
    }

    /* 使用汇编优化的增益应用 */
    __asm__ volatile (
        "movss %2, %%xmm1\n"           /* 将gain加载到xmm1 */
        "shufps $0, %%xmm1, %%xmm1\n"  /* 复制到xmm1的所有通道 */
        "1:\n"
        "movaps (%0), %%xmm0\n"        /* 加载4个float样本 */
        "mulps %%xmm1, %%xmm0\n"       /* 乘以增益 */
        "movaps %%xmm0, (%0)\n"        /* 保存回内存 */
        "add $16, %0\n"                /* 移动到下一个4样本组 */
        "sub $4, %1\n"                 /* 减少计数 */
        "jg 1b\n"                      /* 如果还有样本，继续循环 */
        : "+r" (buffer), "+r" (sample_count)
        : "x" (gain)
        : "xmm0", "xmm1", "memory"
    );
}

/**
 * 混合缓冲区（快速版本，使用汇编优化）
 */
void yap_audio_mix_buffers_fast(float *dst, const float *src, int sample_count) {
    if (!dst || !src || sample_count <= 0) {
        return;
    }

    /* 使用汇编优化的缓冲区混合 */
    __asm__ volatile (
        "1:\n"
        "movaps (%0), %%xmm0\n"        /* 加载dst的4个样本 */
        "movaps (%1), %%xmm1\n"        /* 加载src的4个样本 */
        "addps %%xmm1, %%xmm0\n"       /* 相加 */
        "movaps %%xmm0, (%0)\n"        /* 保存回dst */
        "add $16, %0\n"                /* 移动到下一个4样本组 */
        "add $16, %1\n"                /* 移动到下一个4样本组 */
        "sub $4, %2\n"                 /* 减少计数 */
        "jg 1b\n"                      /* 如果还有样本，继续循环 */
        : "+r" (dst), "+r" (src), "+r" (sample_count)
        :
        : "xmm0", "xmm1", "memory"
    );
}

/**
 * 归一化音频数据（快速版本，使用汇编优化）
 */
void yap_audio_normalize_fast(float *buffer, int sample_count) {
    if (!buffer || sample_count <= 0) {
        return;
    }

    float max_val = 0.0f;

    /* 查找最大值 */
    for (int i = 0; i < sample_count; i++) {
        float abs_val = YAP_ABS(buffer[i]);
        if (abs_val > max_val) {
            max_val = abs_val;
        }
    }

    if (max_val > 0.0f) {
        float scale = 0.95f / max_val;  /* 留出5%的余量 */

        /* 应用缩放 */
        yap_audio_apply_gain_fast(buffer, sample_count, scale);
    }
}

/**
 * 获取可用音频设备列表
 */
int yap_audio_get_devices(yap_audio_device_t **devices, int *count) {
    snd_ctl_t *ctl;
    snd_ctl_card_info_t *card_info;
    int card = -1;
    int dev = 0;
    int total_devices = 0;

    if (!devices || !count) {
        return YAP_ERROR_INVALID_PARAM;
    }

    /* 首先计算设备数量 */
    while (true) {
        if (snd_card_next(&card) < 0 || card < 0) {
            break;
        }

        char name[32];
        snprintf(name, sizeof(name), "hw:%d", card);

        if (snd_ctl_open(&ctl, name, 0) < 0) {
            continue;
        }

        snd_ctl_card_info_malloc(&card_info);
        snd_ctl_card_info(ctl, card_info);

        /* 检查PCM设备数量 */
        snd_pcm_info_t *pcm_info;
        snd_pcm_info_malloc(&pcm_info);

        for (dev = 0; dev < 32; dev++) {
            snd_pcm_info_set_device(pcm_info, dev);
            snd_pcm_info_set_subdevice(pcm_info, 0);
            snd_pcm_info_set_stream(pcm_info, SND_PCM_STREAM_PLAYBACK);

            if (snd_ctl_pcm_info(ctl, pcm_info) < 0) {
                break;
            }

            total_devices++;
        }

        snd_pcm_info_free(pcm_info);
        snd_ctl_card_info_free(card_info);
        snd_ctl_close(ctl);
    }

    if (total_devices == 0) {
        *devices = NULL;
        *count = 0;
        return YAP_SUCCESS;
    }

    /* 分配设备数组 */
    *devices = YAP_CALLOC(total_devices, sizeof(yap_audio_device_t));
    if (!*devices) {
        return YAP_ERROR_MEMORY;
    }

    /* 重新遍历并填充设备信息 */
    card = -1;
    int device_index = 0;

    while (true) {
        if (snd_card_next(&card) < 0 || card < 0) {
            break;
        }

        char name[32];
        snprintf(name, sizeof(name), "hw:%d", card);

        if (snd_ctl_open(&ctl, name, 0) < 0) {
            continue;
        }

        snd_ctl_card_info_malloc(&card_info);
        snd_ctl_card_info(ctl, card_info);

        snd_pcm_info_t *pcm_info;
        snd_pcm_info_malloc(&pcm_info);

        for (dev = 0; dev < 32; dev++) {
            snd_pcm_info_set_device(pcm_info, dev);
            snd_pcm_info_set_subdevice(pcm_info, 0);
            snd_pcm_info_set_stream(pcm_info, SND_PCM_STREAM_PLAYBACK);

            if (snd_ctl_pcm_info(ctl, pcm_info) < 0) {
                break;
            }

            yap_audio_device_t *device = &(*devices)[device_index++];
            snprintf(device->name, sizeof(device->name), "hw:%d,%d", card, dev);
            snprintf(device->description, sizeof(device->description), "%s - %s",
                    snd_ctl_card_info_get_name(card_info),
                    snd_pcm_info_get_name(pcm_info));
            device->max_channels = 2;  /* 默认值 */
            device->sample_rates[0] = 44100;
            device->sample_rates[1] = 48000;
            device->rate_count = 2;
            device->is_default = (card == 0 && dev == 0);
        }

        snd_pcm_info_free(pcm_info);
        snd_ctl_card_info_free(card_info);
        snd_ctl_close(ctl);
    }

    *count = total_devices;
    return YAP_SUCCESS;
}

/**
 * 释放设备列表
 */
void yap_audio_free_devices(yap_audio_device_t *devices) {
    YAP_SAFE_FREE(devices);
}

/**
 * 获取默认音频设备
 */
const yap_audio_device_t *yap_audio_get_default_device(void) {
    static yap_audio_device_t default_device;

    strcpy(default_device.name, YAP_AUDIO_DEVICE_DEFAULT);
    strcpy(default_device.description, "默认ALSA音频设备");
    default_device.max_channels = 2;
    default_device.sample_rates[0] = 44100;
    default_device.sample_rates[1] = 48000;
    default_device.rate_count = 2;
    default_device.is_default = true;

    return &default_device;
}