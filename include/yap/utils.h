/**
 * @file utils.h
 * @brief 工具函数模块头文件
 * @author Yaku Makki
 * @version 1.0.0
 */

#ifndef YAP_UTILS_H
#define YAP_UTILS_H

#include "core.h"

/* 日志级别 */
#define YAP_LOG_LEVEL_ERROR  0
#define YAP_LOG_LEVEL_WARN   1
#define YAP_LOG_LEVEL_INFO   2
#define YAP_LOG_LEVEL_DEBUG  3

/* 日志颜色 */
#define YAP_LOG_COLOR_ERROR  "\033[31m"  /* 红色 */
#define YAP_LOG_COLOR_WARN   "\033[33m"  /* 黄色 */
#define YAP_LOG_COLOR_INFO   "\033[32m"  /* 绿色 */
#define YAP_LOG_COLOR_DEBUG  "\033[36m"  /* 青色 */
#define YAP_LOG_COLOR_RESET  "\033[0m"   /* 重置 */

/* 字符串操作宏 */
#define YAP_STR_EMPTY(str)    ((str) == NULL || (str)[0] == '\0')
#define YAP_STR_EQUAL(s1, s2) (strcmp(s1, s2) == 0)
#define YAP_STR_STARTS_WITH(str, prefix) (strncmp(str, prefix, strlen(prefix)) == 0)
#define YAP_STR_ENDS_WITH(str, suffix) \
    (strlen(str) >= strlen(suffix) && \
     strcmp(str + strlen(str) - strlen(suffix), suffix) == 0)

/* 数学宏 */
#define YAP_MIN(a, b)         ((a) < (b) ? (a) : (b))
#define YAP_MAX(a, b)         ((a) > (b) ? (a) : (b))
#define YAP_CLAMP(x, min, max) ((x) < (min) ? (min) : ((x) > (max) ? (max) : (x)))
#define YAP_ABS(x)           ((x) < 0 ? -(x) : (x))

/* 内存操作宏 */
#define YAP_ZERO_MEMORY(ptr, size)    memset(ptr, 0, size)
#define YAP_COPY_MEMORY(dst, src, size) memcpy(dst, src, size)
#define YAP_MOVE_MEMORY(dst, src, size) memmove(dst, src, size)

/* 路径操作宏 */
#define YAP_PATH_SEPARATOR   '/'
#define YAP_IS_PATH_SEPARATOR(c) ((c) == '/')
#define YAP_PATH_CURRENT     "."
#define YAP_PATH_PARENT      ".."

/* 字符串缓冲区大小 */
#define YAP_STRING_BUFFER_SIZE  1024
#define YAP_PATH_BUFFER_SIZE    512
#define YAP_URL_BUFFER_SIZE     1024

/* 日志上下文 */
typedef struct {
    int level;                     /* 日志级别 */
    char *file_path;               /* 日志文件路径 */
    FILE *file_handle;             /* 文件句柄 */
    bool use_colors;               /* 是否使用颜色 */
    bool show_timestamp;           /* 是否显示时间戳 */
    bool show_file_line;           /* 是否显示文件和行号 */
    char time_format[32];          /* 时间格式 */
} yap_logger_t;

/* 字符串工具函数 */
char *yap_str_copy(const char *src);
char *yap_str_copy_len(const char *src, size_t len);
char *yap_str_concat(const char *str1, const char *str2);
char *yap_str_concat_multi(const char *str1, ...);
char *yap_str_replace(const char *str, const char *old, const char *new);
char *yap_str_trim(const char *str);
char *yap_str_trim_left(const char *str);
char *yap_str_trim_right(const char *str);
char **yap_str_split(const char *str, const char *delimiter, int *count);
void yap_str_split_free(char **parts, int count);
int yap_str_count_char(const char *str, char c);
bool yap_str_contains(const char *str, const char *substr);
bool yap_str_is_numeric(const char *str);
char *yap_str_to_lower(char *str);
char *yap_str_to_upper(char *str);
char *yap_str_format(const char *format, ...);

/* 路径工具函数 */
char *yap_path_join(const char *path1, const char *path2);
char *yap_path_normalize(const char *path);
char *yap_path_dirname(const char *path);
char *yap_path_basename(const char *path);
char *yap_path_extension(const char *path);
bool yap_path_exists(const char *path);
bool yap_path_is_dir(const char *path);
bool yap_path_is_file(const char *path);
bool yap_path_is_absolute(const char *path);
char *yap_path_absolute(const char *path);
char *yap_path_relative(const char *from, const char *to);
int yap_path_mkdir(const char *path, int mode);
int yap_path_mkdir_recursive(const char *path, int mode);

/* 文件工具函数 */
size_t yap_file_size(const char *file_path);
time_t yap_file_modify_time(const char *file_path);
int yap_file_copy(const char *src, const char *dst);
int yap_file_move(const char *src, const char *dst);
int yap_file_delete(const char *file_path);
char *yap_file_read_all(const char *file_path, size_t *size);
int yap_file_write_all(const char *file_path, const void *data, size_t size);
char **yap_file_list_dir(const char *dir_path, int *count);
void yap_file_list_free(char **files, int count);

/* 网络工具函数 */
bool yap_net_is_url(const char *str);
char *yap_net_url_encode(const char *url);
char *yap_net_url_decode(const char *url);
char *yap_net_download_string(const char *url);
int yap_net_download_file(const char *url, const char *file_path);
char *yap_net_get_ip_address(void);

/* 日志工具函数 */
int yap_logger_init(yap_logger_t *logger, const char *file_path, int level);
void yap_logger_cleanup(yap_logger_t *logger);
void yap_logger_set_level(yap_logger_t *logger, int level);
void yap_logger_set_colors(yap_logger_t *logger, bool use_colors);
void yap_logger_log(yap_logger_t *logger, int level, const char *file, int line,
                   const char *format, ...);
void yap_logger_error(yap_logger_t *logger, const char *file, int line,
                     const char *format, ...);
void yap_logger_warn(yap_logger_t *logger, const char *file, int line,
                    const char *format, ...);
void yap_logger_info(yap_logger_t *logger, const char *file, int line,
                    const char *format, ...);
void yap_logger_debug(yap_logger_t *logger, const char *file, int line,
                     const char *format, ...);

/* 时间工具函数 */
char *yap_time_format_duration(int seconds);
char *yap_time_format_timestamp(time_t timestamp, const char *format);
time_t yap_time_parse_duration(const char *duration_str);
double yap_time_get_seconds(void);
void yap_time_sleep(double seconds);

/* 数学工具函数 */
float yap_math_lerp(float a, float b, float t);
float yap_math_smoothstep(float a, float b, float t);
float yap_math_map(float value, float from_min, float from_max, float to_min, float to_max);
int yap_math_round_to_int(float value);
float yap_math_db_to_linear(float db);
float yap_math_linear_to_db(float linear);

/* 编码转换工具 */
char *yap_encoding_utf8_to_gbk(const char *utf8_str);
char *yap_encoding_gbk_to_utf8(const char *gbk_str);
char *yap_encoding_detect(const char *str, size_t len);

/* 哈希和校验 */
uint32_t yap_hash_string(const char *str);
uint32_t yap_hash_data(const void *data, size_t size);
uint32_t yap_hash_file(const char *file_path);
char *yap_hash_md5_string(const char *str);
char *yap_hash_md5_file(const char *file_path);

/* 压缩和解压缩 */
int yap_compress_gzip(const void *input, size_t input_size,
                     void **output, size_t *output_size);
int yap_decompress_gzip(const void *input, size_t input_size,
                       void **output, size_t *output_size);

/* 快速排序算法 */
void yap_sort_quick_sort(void *array, size_t count, size_t size,
                        int (*compare)(const void *, const void *));

/* 二分查找算法 */
void *yap_search_binary_search(void *array, size_t count, size_t size,
                              const void *key, int (*compare)(const void *, const void *));

/* 内存池管理 */
typedef struct yap_mem_pool_t yap_mem_pool_t;
yap_mem_pool_t *yap_mem_pool_create(size_t block_size, size_t block_count);
void yap_mem_pool_destroy(yap_mem_pool_t *pool);
void *yap_mem_pool_alloc(yap_mem_pool_t *pool, size_t size);
void yap_mem_pool_free(yap_mem_pool_t *pool, void *ptr);
void yap_mem_pool_reset(yap_mem_pool_t *pool);

/* 线程池管理 */
typedef struct yap_thread_pool_t yap_thread_pool_t;
yap_thread_pool_t *yap_thread_pool_create(int thread_count);
void yap_thread_pool_destroy(yap_thread_pool_t *pool);
int yap_thread_pool_add_task(yap_thread_pool_t *pool,
                           void (*function)(void *), void *argument);
void yap_thread_pool_wait(yap_thread_pool_t *pool);

/* 信号处理工具 */
void yap_signal_init(void);
void yap_signal_cleanup(void);
void yap_signal_register_handler(int signal, void (*handler)(int));
void yap_signal_ignore(int signal);

/* 环境信息获取 */
char *yap_env_get(const char *name);
int yap_env_set(const char *name, const char *value);
char *yap_env_expand_variables(const char *str);

/* 系统信息获取 */
int yap_sys_get_cpu_count(void);
size_t yap_sys_get_memory_size(void);
char *yap_sys_get_os_name(void);
char *yap_sys_get_user_name(void);

/* 便捷宏定义 */
#define YAP_LOG_ERROR(logger, ...) \
    yap_logger_error(logger, __FILE__, __LINE__, __VA_ARGS__)
#define YAP_LOG_WARN(logger, ...) \
    yap_logger_warn(logger, __FILE__, __LINE__, __VA_ARGS__)
#define YAP_LOG_INFO(logger, ...) \
    yap_logger_info(logger, __FILE__, __LINE__, __VA_ARGS__)
#define YAP_LOG_DEBUG(logger, ...) \
    yap_logger_debug(logger, __FILE__, __LINE__, __VA_ARGS__)

#define YAP_ARRAY_SIZE(arr) (sizeof(arr) / sizeof(arr[0]))

#define YAP_SAFE_FREE(ptr) \
    do { \
        if (ptr) { \
            free(ptr); \
            ptr = NULL; \
        } \
    } while (0)

#define YAP_SAFE_CLOSE(fd) \
    do { \
        if (fd >= 0) { \
            close(fd); \
            fd = -1; \
        } \
    } while (0)

#endif /* YAP_UTILS_H */