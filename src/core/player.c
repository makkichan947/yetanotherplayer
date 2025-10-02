/**
 * @file player.c
 * @brief 播放器核心逻辑实现
 * @author Yaku Makki
 * @version 1.0.0
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>

#include "yap/core.h"
#include "yap/audio.h"
#include "yap/ui.h"
#include "yap/sources.h"
#include "yap/config.h"
#include "yap/utils.h"

/* 播放线程 */
static pthread_t playback_thread;
static bool playback_thread_running = false;
static pthread_mutex_t playback_mutex = PTHREAD_MUTEX_INITIALIZER;

/* 播放控制标志 */
static bool seek_requested = false;
static int seek_position = 0;
static bool stop_requested = false;
static bool pause_requested = false;

/**
 * 播放线程函数
 */
static void *playback_thread_func(void *arg) {
    yap_audio_frame_t frame;
    int ret;

    YAP_LOG_INFO(&logger, "播放线程启动");

    while (playback_thread_running && !stop_requested) {
        pthread_mutex_lock(&playback_mutex);

        /* 检查播放状态 */
        if (yap_player_state.state == YAP_STATE_STOPPED) {
            pthread_mutex_unlock(&playback_mutex);
            usleep(10000); /* 10ms */
            continue;
        }

        if (yap_player_state.state == YAP_STATE_PAUSED || pause_requested) {
            pthread_mutex_unlock(&playback_mutex);
            usleep(10000); /* 10ms */
            continue;
        }

        /* 处理跳转请求 */
        if (seek_requested) {
            yap_player_state.position = seek_position;
            seek_requested = false;
            /* TODO: 执行跳转操作 */
        }

        pthread_mutex_unlock(&playback_mutex);

        /* 获取音频帧 */
        memset(&frame, 0, sizeof(frame));
        /* TODO: 从当前音乐文件读取音频帧 */

        if (frame.data == NULL) {
            /* 文件播放完毕，播放下一首 */
            yap_next();
            continue;
        }

        /* 处理音频帧 */
        ret = yap_audio_process_frame(&audio_ctx, &frame);
        if (ret != YAP_SUCCESS) {
            YAP_LOG_ERROR(&logger, "音频帧处理失败: %d", ret);
            yap_player_state.state = YAP_STATE_ERROR;
            break;
        }

        /* 更新播放位置 */
        yap_player_state.position += frame.sample_count / YAP_SAMPLE_RATE;

        /* 释放帧数据 */
        if (frame.data) {
            free(frame.data);
        }

        /* 小延迟避免CPU占用过高 */
        usleep(1000); /* 1ms */
    }

    YAP_LOG_INFO(&logger, "播放线程退出");
    return NULL;
}

/**
 * 启动播放线程
 */
static int start_playback_thread(void) {
    int ret;

    if (playback_thread_running) {
        return YAP_SUCCESS;
    }

    playback_thread_running = true;
    stop_requested = false;
    pause_requested = false;

    ret = pthread_create(&playback_thread, NULL, playback_thread_func, NULL);
    if (ret != 0) {
        YAP_LOG_ERROR(&logger, "无法创建播放线程: %d", ret);
        playback_thread_running = false;
        return YAP_ERROR_THREAD;
    }

    return YAP_SUCCESS;
}

/**
 * 停止播放线程
 */
static void stop_playback_thread(void) {
    if (!playback_thread_running) {
        return;
    }

    stop_requested = true;
    pthread_join(playback_thread, NULL);
    playback_thread_running = false;
}

/**
 * 播放音乐
 */
int yap_play(void) {
    int ret;

    pthread_mutex_lock(&playback_mutex);

    if (yap_player_state.state == YAP_STATE_PLAYING) {
        pthread_mutex_unlock(&playback_mutex);
        return YAP_SUCCESS;
    }

    if (!yap_player_state.current_music) {
        pthread_mutex_unlock(&playback_mutex);
        YAP_LOG_ERROR(&logger, "没有选择音乐文件");
        return YAP_ERROR_NO_FILE;
    }

    /* 启动音频设备 */
    ret = yap_audio_start(&audio_ctx);
    if (ret != YAP_SUCCESS) {
        pthread_mutex_unlock(&playback_mutex);
        YAP_LOG_ERROR(&logger, "无法启动音频设备: %d", ret);
        return ret;
    }

    /* 设置播放状态 */
    yap_player_state.state = YAP_STATE_PLAYING;

    /* 启动播放线程 */
    if (!playback_thread_running) {
        ret = start_playback_thread();
        if (ret != YAP_SUCCESS) {
            pthread_mutex_unlock(&playback_mutex);
            return ret;
        }
    }

    pthread_mutex_unlock(&playback_mutex);

    YAP_LOG_INFO(&logger, "开始播放: %s - %s",
                yap_player_state.current_music->artist,
                yap_player_state.current_music->title);

    return YAP_SUCCESS;
}

/**
 * 暂停播放
 */
int yap_pause(void) {
    pthread_mutex_lock(&playback_mutex);

    if (yap_player_state.state != YAP_STATE_PLAYING) {
        pthread_mutex_unlock(&playback_mutex);
        return YAP_SUCCESS;
    }

    pause_requested = true;
    yap_player_state.state = YAP_STATE_PAUSED;

    pthread_mutex_unlock(&playback_mutex);

    YAP_LOG_INFO(&logger, "播放暂停");
    return YAP_SUCCESS;
}

/**
 * 停止播放
 */
int yap_stop(void) {
    pthread_mutex_lock(&playback_mutex);

    if (yap_player_state.state == YAP_STATE_STOPPED) {
        pthread_mutex_unlock(&playback_mutex);
        return YAP_SUCCESS;
    }

    stop_requested = true;
    yap_player_state.state = YAP_STATE_STOPPED;
    yap_player_state.position = 0;

    /* 停止音频设备 */
    yap_audio_stop(&audio_ctx);

    pthread_mutex_unlock(&playback_mutex);

    YAP_LOG_INFO(&logger, "播放停止");
    return YAP_SUCCESS;
}

/**
 * 播放下一首
 */
int yap_next(void) {
    yap_queue_item_t *next_item = NULL;

    pthread_mutex_lock(&playback_mutex);

    if (!yap_player_state.playlist || !yap_player_state.current_item) {
        pthread_mutex_unlock(&playback_mutex);
        YAP_LOG_WARN(&logger, "播放列表为空");
        return YAP_ERROR_NO_FILE;
    }

    /* 查找下一首 */
    next_item = yap_player_state.current_item->next;
    if (!next_item) {
        /* 到达列表末尾，回到开头 */
        next_item = yap_player_state.playlist;
    }

    if (next_item) {
        yap_player_state.current_item = next_item;
        yap_player_state.current_music = next_item->music_info;
        yap_player_state.position = 0;

        YAP_LOG_INFO(&logger, "切换到下一首: %s - %s",
                    yap_player_state.current_music->artist,
                    yap_player_state.current_music->title);
    }

    pthread_mutex_unlock(&playback_mutex);
    return YAP_SUCCESS;
}

/**
 * 播放上一首
 */
int yap_previous(void) {
    yap_queue_item_t *prev_item = NULL;

    pthread_mutex_lock(&playback_mutex);

    if (!yap_player_state.playlist || !yap_player_state.current_item) {
        pthread_mutex_unlock(&playback_mutex);
        YAP_LOG_WARN(&logger, "播放列表为空");
        return YAP_ERROR_NO_FILE;
    }

    /* 查找上一首 */
    prev_item = yap_player_state.current_item->prev;
    if (!prev_item) {
        /* 到达列表开头，回到末尾 */
        prev_item = yap_player_state.playlist;
        while (prev_item && prev_item->next) {
            prev_item = prev_item->next;
        }
    }

    if (prev_item) {
        yap_player_state.current_item = prev_item;
        yap_player_state.current_music = prev_item->music_info;
        yap_player_state.position = 0;

        YAP_LOG_INFO(&logger, "切换到上一首: %s - %s",
                    yap_player_state.current_music->artist,
                    yap_player_state.current_music->title);
    }

    pthread_mutex_unlock(&playback_mutex);
    return YAP_SUCCESS;
}

/**
 * 播放下一张专辑
 */
int yap_next_album(void) {
    if (!yap_player_state.current_music) {
        return YAP_ERROR_NO_FILE;
    }

    /* TODO: 根据专辑信息查找下一张专辑的第一首歌 */
    YAP_LOG_INFO(&logger, "切换到下一张专辑");
    return yap_next();
}

/**
 * 播放上一张专辑
 */
int yap_previous_album(void) {
    if (!yap_player_state.current_music) {
        return YAP_ERROR_NO_FILE;
    }

    /* TODO: 根据专辑信息查找上一张专辑的第一首歌 */
    YAP_LOG_INFO(&logger, "切换到上一张专辑");
    return yap_previous();
}

/**
 * 设置播放位置
 */
int yap_set_position(int position) {
    pthread_mutex_lock(&playback_mutex);

    if (position < 0 || position > yap_player_state.duration) {
        pthread_mutex_unlock(&playback_mutex);
        return YAP_ERROR_INVALID_PARAM;
    }

    seek_position = position;
    seek_requested = true;

    pthread_mutex_unlock(&playback_mutex);

    YAP_LOG_DEBUG(&logger, "设置播放位置: %d秒", position);
    return YAP_SUCCESS;
}

/**
 * 设置音量
 */
int yap_set_volume(int volume) {
    if (volume < 0 || volume > 100) {
        return YAP_ERROR_INVALID_PARAM;
    }

    pthread_mutex_lock(&playback_mutex);
    yap_player_state.volume = volume;
    pthread_mutex_unlock(&playback_mutex);

    /* 设置音频设备音量 */
    yap_audio_set_volume(&audio_ctx, volume / 100.0f);

    YAP_LOG_DEBUG(&logger, "设置音量: %d%%", volume);
    return YAP_SUCCESS;
}

/**
 * 设置淡入淡出时间
 */
int yap_set_fade_times(float fade_in, float fade_out) {
    pthread_mutex_lock(&playback_mutex);

    yap_player_state.fade_in_time = fade_in;
    yap_player_state.fade_out_time = fade_out;

    pthread_mutex_unlock(&playback_mutex);

    /* 更新音频设备淡入淡出设置 */
    yap_audio_set_fade_times(&audio_ctx, fade_in, fade_out);

    YAP_LOG_DEBUG(&logger, "设置淡入淡出时间: %.1f秒 -> %.1f秒", fade_in, fade_out);
    return YAP_SUCCESS;
}

/**
 * 添加音乐到播放列表
 */
int yap_playlist_add(yap_music_info_t *music) {
    yap_queue_item_t *item, *last_item;

    if (!music) {
        return YAP_ERROR_INVALID_PARAM;
    }

    item = YAP_MALLOC(sizeof(yap_queue_item_t));
    if (!item) {
        return YAP_ERROR_MEMORY;
    }

    item->music_info = music;
    item->next = NULL;
    item->prev = NULL;

    pthread_mutex_lock(&playback_mutex);

    if (!yap_player_state.playlist) {
        /* 第一个项目 */
        yap_player_state.playlist = item;
        item->queue_position = 1;
    } else {
        /* 找到最后一个项目 */
        last_item = yap_player_state.playlist;
        while (last_item->next) {
            last_item = last_item->next;
        }

        last_item->next = item;
        item->prev = last_item;
        item->queue_position = last_item->queue_position + 1;
    }

    pthread_mutex_unlock(&playback_mutex);

    YAP_LOG_INFO(&logger, "添加到播放列表: %s - %s", music->artist, music->title);
    return YAP_SUCCESS;
}

/**
 * 从播放列表移除音乐
 */
int yap_playlist_remove(int position) {
    yap_queue_item_t *item, *prev_item;

    pthread_mutex_lock(&playback_mutex);

    item = yap_player_state.playlist;
    while (item && item->queue_position != position) {
        item = item->next;
    }

    if (!item) {
        pthread_mutex_unlock(&playback_mutex);
        return YAP_ERROR_NOT_FOUND;
    }

    /* 从链表中移除 */
    if (item->prev) {
        item->prev->next = item->next;
    } else {
        yap_player_state.playlist = item->next;
    }

    if (item->next) {
        item->next->prev = item->prev;
    }

    /* 更新位置编号 */
    while (item->next) {
        item->next->queue_position--;
        item = item->next;
    }

    pthread_mutex_unlock(&playback_mutex);

    /* 释放音乐信息 */
    YAP_SAFE_FREE(item->music_info);
    YAP_SAFE_FREE(item);

    YAP_LOG_INFO(&logger, "从播放列表移除位置 %d", position);
    return YAP_SUCCESS;
}

/**
 * 清空播放列表
 */
void yap_playlist_clear(void) {
    yap_queue_item_t *item, *next;

    pthread_mutex_lock(&playback_mutex);

    item = yap_player_state.playlist;
    while (item) {
        next = item->next;
        YAP_SAFE_FREE(item->music_info);
        YAP_SAFE_FREE(item);
        item = next;
    }

    yap_player_state.playlist = NULL;
    yap_player_state.current_item = NULL;
    yap_player_state.current_music = NULL;

    pthread_mutex_unlock(&playback_mutex);

    YAP_LOG_INFO(&logger, "播放列表已清空");
}

/**
 * 获取播放列表歌曲数量
 */
int yap_playlist_get_count(void) {
    yap_queue_item_t *item;
    int count = 0;

    pthread_mutex_lock(&playback_mutex);

    item = yap_player_state.playlist;
    while (item) {
        count++;
        item = item->next;
    }

    pthread_mutex_unlock(&playback_mutex);

    return count;
}

/**
 * 获取当前播放进度
 */
float yap_get_progress(void) {
    if (yap_player_state.duration <= 0) {
        return 0.0f;
    }

    return (float)yap_player_state.position / yap_player_state.duration;
}

/**
 * 获取播放器状态字符串
 */
const char *yap_get_state_string(void) {
    switch (yap_player_state.state) {
        case YAP_STATE_STOPPED: return "停止";
        case YAP_STATE_PLAYING: return "播放中";
        case YAP_STATE_PAUSED:  return "暂停";
        case YAP_STATE_LOADING: return "加载中";
        case YAP_STATE_ERROR:   return "错误";
        default:                return "未知";
    }
}

/**
 * 初始化播放器
 */
int yap_player_init(void) {
    /* 初始化互斥锁 */
    if (pthread_mutex_init(&playback_mutex, NULL) != 0) {
        return YAP_ERROR_MUTEX;
    }

    /* 初始化播放状态 */
    memset(&yap_player_state, 0, sizeof(yap_player_state));
    yap_player_state.state = YAP_STATE_STOPPED;
    yap_player_state.volume = 50;
    yap_player_state.mode = YAP_MODE_LOOP_ALL;
    yap_player_state.spectrum_enabled = true;
    yap_player_state.fade_enabled = true;
    yap_player_state.fade_in_time = 2.0f;
    yap_player_state.fade_out_time = 3.0f;

    YAP_LOG_INFO(&logger, "播放器初始化完成");
    return YAP_SUCCESS;
}

/**
 * 清理播放器
 */
void yap_player_cleanup(void) {
    /* 停止播放线程 */
    stop_playback_thread();

    /* 销毁互斥锁 */
    pthread_mutex_destroy(&playback_mutex);

    /* 清空播放列表 */
    yap_playlist_clear();

    YAP_LOG_INFO(&logger, "播放器清理完成");
}