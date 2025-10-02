; ============================================================================
; YetAnotherPlayer - 频谱计算汇编优化
; ============================================================================
; 作者: Yaku Makki
; 版本: 1.0.0
; 描述: 优化的频谱计算，使用SIMD指令进行快速计算
; ============================================================================

section .text
    global yap_spectrum_compute
    global yap_spectrum_simd

; 函数: yap_spectrum_compute
; 描述: 计算音频频谱（主接口）
; 参数:
;   - rdi: 音频数据指针 (const float*)
;   - rsi: 频谱输出指针 (float*)
;   - rdx: 帧大小
;   - rcx: 频谱大小
yap_spectrum_compute:
    push rbp
    mov rbp, rsp
    push rbx
    push r12
    push r13
    push r14
    push r15

    ; 保存参数
    mov r12, rdi          ; 音频数据
    mov r13, rsi          ; 频谱输出
    mov r14, rdx          ; 帧大小
    mov r15, rcx          ; 频谱大小

    ; 检测SIMD支持并选择最佳实现
    call detect_simd_support

    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pop rbp
    ret

; 函数: detect_simd_support
; 描述: 检测SIMD支持并调用相应函数
detect_simd_support:
    ; 检查AVX支持
    mov eax, 1
    cpuid
    test ecx, (1 << 28)   ; AVX
    jnz .use_avx

    ; 检查SSE4.1支持
    test ecx, (1 << 19)   ; SSE4.1
    jnz .use_sse

    ; 回退到标准实现
    jmp .use_fallback

.use_avx:
    call yap_spectrum_simd
    ret

.use_sse:
    call yap_spectrum_sse
    ret

.use_fallback:
    call yap_spectrum_fallback
    ret

; 函数: yap_spectrum_simd (AVX版本)
; 描述: 使用AVX指令的频谱计算
yap_spectrum_simd:
    push rbp
    mov rbp, rsp

    ; AVX频谱计算实现
    xor rax, rax          ; 频谱索引

.avx_spectrum_loop:
    cmp rax, r15          ; 检查是否完成所有频段
    jge .avx_done

    ; 计算当前频段的能量
    call calculate_band_energy_avx

    ; 保存频谱值
    vmovss [r13 + rax*4], xmm0

    inc rax
    jmp .avx_spectrum_loop

.avx_done:
    pop rbp
    ret

; 函数: calculate_band_energy_avx
; 描述: 使用AVX计算单个频段的能量
calculate_band_energy_avx:
    ; 计算频段范围
    mov rcx, rax          ; 当前频段
    imul rcx, rcx, YAP_BAND_WIDTH

    ; 计算频段结束位置
    mov rdx, rcx
    add rdx, YAP_BAND_WIDTH

    ; 确保不超出帧大小
    cmp rdx, r14
    jle .avx_band_ok
    mov rdx, r14

.avx_band_ok:
    ; 初始化能量累加器
    vxorps xmm0, xmm0, xmm0       ; 能量和
    vxorps xmm1, xmm1, xmm1       ; 样本计数

.avx_energy_loop:
    cmp rcx, rdx
    jge .avx_energy_done

    ; 加载8个音频样本
    vmovups ymm2, [r12 + rcx*4]

    ; 计算平方和（能量）
    vmulps ymm2, ymm2, ymm2       ; 平方
    vaddps xmm0, xmm0, ymm2       ; 累加到能量和

    ; 更新计数
    vaddps xmm1, xmm1, [rel ones]

    ; 更新索引
    add rcx, 8
    jmp .avx_energy_loop

.avx_energy_done:
    ; 计算平均能量
    vdivps xmm0, xmm0, xmm1

    ret

; 函数: yap_spectrum_sse (SSE版本)
; 描述: 使用SSE指令的频谱计算
yap_spectrum_sse:
    push rbp
    mov rbp, rsp

    ; SSE频谱计算实现
    xor rax, rax          ; 频谱索引

.sse_spectrum_loop:
    cmp rax, r15
    jge .sse_done

    ; 计算当前频段的能量
    call calculate_band_energy_sse

    ; 保存频谱值
    movss [r13 + rax*4], xmm0

    inc rax
    jmp .sse_spectrum_loop

.sse_done:
    pop rbp
    ret

; 函数: calculate_band_energy_sse
; 描述: 使用SSE计算单个频段的能量
calculate_band_energy_sse:
    ; 计算频段范围
    mov rcx, rax
    imul rcx, rcx, YAP_BAND_WIDTH

    mov rdx, rcx
    add rdx, YAP_BAND_WIDTH

    cmp rdx, r14
    jle .sse_band_ok
    mov rdx, r14

.sse_band_ok:
    ; 初始化能量累加器
    xorps xmm0, xmm0              ; 能量和
    xorps xmm1, xmm1              ; 样本计数

.sse_energy_loop:
    cmp rcx, rdx
    jge .sse_energy_done

    ; 加载4个音频样本
    movups xmm2, [r12 + rcx*4]

    ; 计算平方和
    mulps xmm2, xmm2              ; 平方
    addps xmm0, xmm0, xmm2        ; 累加到能量和

    ; 更新计数
    addps xmm1, [rel ones_sse]

    add rcx, 4
    jmp .sse_energy_loop

.sse_energy_done:
    ; 计算平均能量
    divps xmm0, xmm0, xmm1

    ret

; 函数: yap_spectrum_fallback
; 描述: 标准频谱计算实现（回退版本）
yap_spectrum_fallback:
    push rbp
    mov rbp, rsp

    ; 标准频谱计算实现
    xor rax, rax          ; 频谱索引

.fallback_spectrum_loop:
    cmp rax, r15
    jge .fallback_done

    ; 计算当前频段的能量
    call calculate_band_energy_fallback

    ; 保存频谱值
    movss [r13 + rax*4], xmm0

    inc rax
    jmp .fallback_spectrum_loop

.fallback_done:
    pop rbp
    ret

; 函数: calculate_band_energy_fallback
; 描述: 标准方式计算单个频段的能量
calculate_band_energy_fallback:
    ; 计算频段范围
    mov rcx, rax
    imul rcx, rcx, YAP_BAND_WIDTH

    mov rdx, rcx
    add rdx, YAP_BAND_WIDTH

    cmp rdx, r14
    jle .fallback_band_ok
    mov rdx, r14

.fallback_band_ok:
    ; 初始化能量累加器
    fldz                      ; 能量和
    xor rbx, rbx              ; 样本计数

.fallback_energy_loop:
    cmp rcx, rdx
    jge .fallback_energy_done

    ; 加载音频样本
    fld dword [r12 + rcx*4]

    ; 计算平方
    fld st0
    fmul st0, st1

    ; 累加到能量和
    faddp st1, st0

    ; 更新计数
    inc rbx

    inc rcx
    jmp .fallback_energy_loop

.fallback_energy_done:
    ; 计算平均能量
    mov rax, rbx
    cvtsi2ss xmm0, rax
    fstp dword [temp_var]
    movss xmm1, [temp_var]
    divss xmm0, xmm0, xmm1

    ret

; ============================================================================
; 数据段
; ============================================================================

section .data align=32

    ; 常量定义
    YAP_BAND_WIDTH equ 16         ; 每个频段的样本数

    ; 全1向量（AVX）
    ones: times 8 dd 1.0

    ; 全1向量（SSE）
    ones_sse: times 4 dd 1.0

; ============================================================================
; BSS段
; ============================================================================

section .bss align=32

    ; 临时变量
    temp_var: resd 1
    temp_buffer: resq 256