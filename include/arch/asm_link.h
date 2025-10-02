/**
 * @file asm_link.h
 * @brief 汇编函数声明和链接接口
 * @author Yaku Makki
 * @version 1.0.0
 */

#ifndef YAP_ARCH_ASM_LINK_H
#define YAP_ARCH_ASM_LINK_H

#ifdef __cplusplus
extern "C" {
#endif

/* 音频处理汇编函数声明 */
extern void yap_fft_float(float *input, float *output, int size);
extern void yap_spectrum_compute(const float *audio_data, float *spectrum,
                                int frame_size, int spectrum_size);
extern void yap_audio_resample(const float *input, float *output,
                              int input_rate, int output_rate, int frame_count);
extern void yap_apply_fade(float *audio_data, int sample_count,
                          float fade_in_time, float fade_out_time);

/* UI渲染汇编函数声明 */
extern void yap_draw_rect_fast(int x, int y, int width, int height,
                              char fill_char, int color_pair);
extern void yap_draw_text_fast(int x, int y, const char *text, int color_pair);
extern void yap_color_blend(int *colors, int count, float *weights, int *output);
extern void yap_ascii_render(const char *ascii_art, int *colors,
                           int x, int y, int width, int height);

/* 工具函数汇编声明 */
extern void yap_memcpy_fast(void *dest, const void *src, size_t size);
extern void yap_memset_fast(void *dest, int value, size_t size);
extern int yap_string_compare(const char *str1, const char *str2);
extern size_t yap_string_length(const char *str);
extern void yap_path_normalize(char *path);

/* SIMD优化版本 */
#ifdef YAP_SIMD_SUPPORT
extern void yap_fft_simd(float *input, float *output, int size);
extern void yap_spectrum_simd(const float *audio_data, float *spectrum,
                             int frame_size, int spectrum_size);
extern void yap_draw_simd(int x, int y, int width, int height,
                         char fill_char, int color_pair);
#endif

#ifdef __cplusplus
}
#endif

#endif /* YAP_ARCH_ASM_LINK_H */