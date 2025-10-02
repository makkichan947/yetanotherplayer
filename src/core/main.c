/**
 * @file main.c
 * @brief YetAnotherPlayer主程序入口
 * @author Yaku Makki
 * @version 1.0.0
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <locale.h>
#include <getopt.h>

#include "yap/core.h"
#include "yap/audio.h"
#include "yap/ui.h"
#include "yap/sources.h"
#include "yap/config.h"
#include "yap/input.h"
#include "yap/utils.h"

/* 全局状态变量 */
yap_player_state_t yap_player_state;
yap_folder_t *yap_folder_root = NULL;
yap_spectrum_data_t yap_spectrum_data;

/* 全局上下文 */
static yap_audio_context_t audio_ctx;
static yap_ui_manager_t ui_manager;
static yap_source_manager_t source_manager;
static yap_input_context_t input_ctx;
static yap_logger_t logger;

/* 程序选项 */
typedef struct {
    char *config_dir;              /* 配置文件目录 */
    char *log_file;                /* 日志文件 */
    int log_level;                 /* 日志级别 */
    bool daemon_mode;              /* 守护进程模式 */
    bool no_audio;                 /* 无音频模式 */
    bool no_ui;                    /* 无UI模式 */
    char *audio_device;            /* 音频设备 */
    char *theme;                   /* 主题名称 */
} yap_options_t;

/* 默认选项 */
static yap_options_t default_options = {
    .config_dir = NULL,
    .log_file = NULL,
    .log_level = YAP_LOG_LEVEL_INFO,
    .daemon_mode = false,
    .no_audio = false,
    .no_ui = false,
    .audio_device = NULL,
    .theme = NULL
};

/**
 * 打印帮助信息
 */
static void print_help(const char *program_name) {
    printf("%s - %s %s\n", YAP_NAME, YAP_DESCRIPTION, YAP_VERSION_STRING);
    printf("用法: %s [选项]\n", program_name);
    printf("\n选项:\n");
    printf("  -c, --config=DIR       配置文件目录 (默认: ~/.config/yap)\n");
    printf("  -l, --log-file=FILE    日志文件路径\n");
    printf("  -v, --log-level=LEVEL  日志级别 (0=ERROR, 1=WARN, 2=INFO, 3=DEBUG)\n");
    printf("  -d, --daemon           守护进程模式\n");
    printf("  -A, --no-audio         无音频模式\n");
    printf("  -U, --no-ui            无UI模式\n");
    printf("  -D, --device=DEVICE    指定音频设备\n");
    printf("  -t, --theme=THEME      指定主题名称\n");
    printf("  -h, --help             显示此帮助信息\n");
    printf("  -V, --version          显示版本信息\n");
    printf("\n示例:\n");
    printf("  %s -c ~/.config/yap -l /var/log/yap.log\n", program_name);
    printf("  %s --daemon --no-ui --device hw:0,0\n", program_name);
    printf("  %s --theme cyberpunk -v 3\n", program_name);
}

/**
 * 打印版本信息
 */
static void print_version(void) {
    printf("%s %s\n", YAP_NAME, YAP_VERSION_STRING);
    printf("编译时间: %s %s\n", __DATE__, __TIME__);
#ifdef __x86_64__
    printf("架构: x86-64\n");
#endif
    printf("版权所有 (C) 2025 Yaku Makki\n");
}

/**
 * 解析命令行参数
 */
static int parse_arguments(int argc, char *argv[], yap_options_t *options) {
    static struct option long_options[] = {
        {"config",    required_argument, 0, 'c'},
        {"log-file",  required_argument, 0, 'l'},
        {"log-level", required_argument, 0, 'v'},
        {"daemon",    no_argument,       0, 'd'},
        {"no-audio",  no_argument,       0, 'A'},
        {"no-ui",     no_argument,       0, 'U'},
        {"device",    required_argument, 0, 'D'},
        {"theme",     required_argument, 0, 't'},
        {"help",      no_argument,       0, 'h'},
        {"version",   no_argument,       0, 'V'},
        {0, 0, 0, 0}
    };

    int opt;
    while ((opt = getopt_long(argc, argv, "c:l:v:dAU D:t:hV", long_options, NULL)) != -1) {
        switch (opt) {
            case 'c':
                options->config_dir = yap_str_copy(optarg);
                break;
            case 'l':
                options->log_file = yap_str_copy(optarg);
                break;
            case 'v':
                options->log_level = atoi(optarg);
                break;
            case 'd':
                options->daemon_mode = true;
                break;
            case 'A':
                options->no_audio = true;
                break;
            case 'U':
                options->no_ui = true;
                break;
            case 'D':
                options->audio_device = yap_str_copy(optarg);
                break;
            case 't':
                options->theme = yap_str_copy(optarg);
                break;
            case 'h':
                print_help(argv[0]);
                exit(EXIT_SUCCESS);
            case 'V':
                print_version();
                exit(EXIT_SUCCESS);
            default:
                print_help(argv[0]);
                exit(EXIT_FAILURE);
        }
    }

    return YAP_SUCCESS;
}

/**
 * 初始化所有模块
 */
static int initialize_modules(const yap_options_t *options) {
    int ret;

    /* 设置区域 */
    setlocale(LC_ALL, "");

    /* 初始化信号处理 */
    yap_signal_init();

    /* 初始化日志系统 */
    if (yap_logger_init(&logger, options->log_file, options->log_level) != YAP_SUCCESS) {
        fprintf(stderr, "无法初始化日志系统\n");
        return YAP_ERROR_LOGGER;
    }

    YAP_LOG_INFO(&logger, "正在初始化YetAnotherPlayer v%s", YAP_VERSION_STRING);

    /* 初始化配置管理 */
    char *config_dir = options->config_dir ?
                      yap_str_copy(options->config_dir) :
                      yap_str_copy(YAP_CONFIG_DIR);

    /* 确保配置目录存在 */
    yap_path_mkdir_recursive(config_dir, 0755);

    /* 初始化音频系统 */
    if (!options->no_audio) {
        if (yap_audio_init(&audio_ctx) != YAP_SUCCESS) {
            YAP_LOG_ERROR(&logger, "音频系统初始化失败");
            return YAP_ERROR_AUDIO_INIT;
        }

        if (options->audio_device) {
            if (yap_audio_open_device(&audio_ctx, options->audio_device) != YAP_SUCCESS) {
                YAP_LOG_WARN(&logger, "无法打开音频设备 %s，使用默认设备", options->audio_device);
                yap_audio_open_device(&audio_ctx, YAP_AUDIO_DEVICE_DEFAULT);
            }
        } else {
            yap_audio_open_device(&audio_ctx, YAP_AUDIO_DEVICE_DEFAULT);
        }

        YAP_LOG_INFO(&logger, "音频系统初始化完成");
    }

    /* 初始化UI系统 */
    if (!options->no_ui) {
        if (yap_ui_init(&ui_manager) != YAP_SUCCESS) {
            YAP_LOG_ERROR(&logger, "UI系统初始化失败");
            return YAP_ERROR_UI_INIT;
        }

        /* 加载主题 */
        if (options->theme) {
            /* TODO: 加载指定主题 */
            YAP_LOG_INFO(&logger, "使用主题: %s", options->theme);
        }

        YAP_LOG_INFO(&logger, "UI系统初始化完成");
    }

    /* 初始化媒体源管理 */
    if (yap_sources_init(&source_manager) != YAP_SUCCESS) {
        YAP_LOG_ERROR(&logger, "媒体源管理初始化失败");
        return YAP_ERROR_SOURCES_INIT;
    }

    /* 加载配置 */
    if (yap_sources_load_config(&source_manager, NULL) != YAP_SUCCESS) {
        YAP_LOG_WARN(&logger, "无法加载媒体源配置，使用默认配置");
    }

    /* 初始化输入处理 */
    if (yap_input_init(&input_ctx) != YAP_SUCCESS) {
        YAP_LOG_ERROR(&logger, "输入处理初始化失败");
        return YAP_ERROR_INPUT_INIT;
    }

    YAP_LOG_INFO(&logger, "所有模块初始化完成");

    /* 释放配置目录字符串 */
    if (config_dir) {
        free(config_dir);
    }

    return YAP_SUCCESS;
}

/**
 * 清理所有模块
 */
static void cleanup_modules(void) {
    YAP_LOG_INFO(&logger, "正在清理模块");

    /* 清理输入处理 */
    yap_input_cleanup(&input_ctx);

    /* 清理媒体源管理 */
    yap_sources_cleanup(&source_manager);

    /* 清理UI系统 */
    yap_ui_cleanup(&ui_manager);

    /* 清理音频系统 */
    yap_audio_cleanup(&audio_ctx);

    /* 清理日志系统 */
    yap_logger_cleanup(&logger);

    YAP_LOG_INFO(&logger, "模块清理完成");
}

/**
 * 主循环
 */
static int main_loop(void) {
    yap_event_t event;
    int ret;

    YAP_LOG_INFO(&logger, "进入主循环");

    while (true) {
        /* 处理输入事件 */
        if (yap_input_poll_event(&input_ctx, &event)) {
            switch (event.type) {
                case YAP_EVENT_KEY_PRESS:
                    /* 处理键盘输入 */
                    if (event.data.key.key == 'q' || event.data.key.key == YAP_KEY_ESCAPE) {
                        goto exit_loop;
                    }

                    /* 将输入传递给UI管理器 */
                    yap_ui_handle_input(&ui_manager, event.data.key.key);
                    break;

                case YAP_EVENT_RESIZE:
                    /* 处理窗口大小改变 */
                    yap_ui_resize(&ui_manager, event.data.resize.width, event.data.resize.height);
                    break;

                default:
                    break;
            }
        }

        /* 更新UI */
        yap_ui_update(&ui_manager);

        /* 更新音频处理 */
        /* TODO: 音频处理更新 */

        /* 小延迟避免CPU占用过高 */
        yap_time_sleep(0.01);
    }

exit_loop:
    YAP_LOG_INFO(&logger, "退出主循环");
    return YAP_SUCCESS;
}

/**
 * 守护进程模式
 */
static int daemon_mode(void) {
    pid_t pid;

    /* 创建子进程 */
    pid = fork();
    if (pid < 0) {
        perror("fork");
        return YAP_ERROR_FORK;
    }

    if (pid > 0) {
        /* 父进程退出 */
        exit(EXIT_SUCCESS);
    }

    /* 子进程继续执行 */
    if (setsid() < 0) {
        perror("setsid");
        return YAP_ERROR_SETSID;
    }

    /* 关闭标准输入输出 */
    close(STDIN_FILENO);
    close(STDOUT_FILENO);
    close(STDERR_FILENO);

    /* 进入主循环 */
    return main_loop();
}

/**
 * 信号处理函数
 */
void yap_signal_handler(int signal) {
    switch (signal) {
        case SIGINT:
        case SIGTERM:
            YAP_LOG_INFO(&logger, "收到退出信号");
            exit(EXIT_SUCCESS);
            break;
        case SIGSEGV:
            YAP_LOG_ERROR(&logger, "段错误，程序崩溃");
            exit(EXIT_FAILURE);
            break;
        default:
            break;
    }
}

/**
 * 主函数
 */
int main(int argc, char *argv[]) {
    yap_options_t options = default_options;
    int ret;

    /* 解析命令行参数 */
    if (parse_arguments(argc, argv, &options) != YAP_SUCCESS) {
        fprintf(stderr, "参数解析失败\n");
        return EXIT_FAILURE;
    }

    /* 注册信号处理 */
    signal(SIGINT, yap_signal_handler);
    signal(SIGTERM, yap_signal_handler);
    signal(SIGSEGV, yap_signal_handler);

    /* 初始化所有模块 */
    ret = initialize_modules(&options);
    if (ret != YAP_SUCCESS) {
        fprintf(stderr, "初始化失败: %d\n", ret);
        cleanup_modules();
        return EXIT_FAILURE;
    }

    /* 根据模式运行 */
    if (options.daemon_mode) {
        ret = daemon_mode();
    } else {
        ret = main_loop();
    }

    /* 清理资源 */
    cleanup_modules();

    /* 释放选项字符串 */
    YAP_SAFE_FREE(options.config_dir);
    YAP_SAFE_FREE(options.log_file);
    YAP_SAFE_FREE(options.audio_device);
    YAP_SAFE_FREE(options.theme);

    return ret == YAP_SUCCESS ? EXIT_SUCCESS : EXIT_FAILURE;
}

/* 核心函数实现 */
int yap_init(void) {
    /* 初始化全局状态 */
    memset(&yap_player_state, 0, sizeof(yap_player_state));
    yap_player_state.state = YAP_STATE_STOPPED;
    yap_player_state.volume = 50;
    yap_player_state.spectrum_enabled = true;
    yap_player_state.fade_enabled = true;
    yap_player_state.fade_in_time = 2.0f;
    yap_player_state.fade_out_time = 3.0f;

    /* 初始化频谱数据 */
    memset(&yap_spectrum_data, 0, sizeof(yap_spectrum_data));

    return YAP_SUCCESS;
}

void yap_cleanup(void) {
    /* 清理播放列表 */
    if (yap_player_state.playlist) {
        yap_queue_item_t *item = yap_player_state.playlist;
        while (item) {
            yap_queue_item_t *next = item->next;
            YAP_SAFE_FREE(item->music_info);
            YAP_SAFE_FREE(item);
            item = next;
        }
        yap_player_state.playlist = NULL;
    }

    /* 清理文件夹树 */
    if (yap_folder_root) {
        yap_folder_free(yap_folder_root);
        yap_folder_root = NULL;
    }
}

int yap_main_loop(void) {
    return main_loop();
}

void yap_signal_handler(int signal) {
    /* 调用全局信号处理 */
    yap_signal_handler(signal);
}