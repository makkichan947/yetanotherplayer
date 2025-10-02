; ============================================================================
; YetAnotherPlayer - 快速傅里叶变换汇编优化
; ============================================================================
; 作者: Yaku Makki
; 版本: 1.0.0
; 描述: 优化的FFT实现，使用SSE/AVX指令集
; ============================================================================

section .text
    global yap_fft_float
    global yap_fft_simd

; 函数: yap_fft_float
; 描述: 浮点FFT变换（标准C实现接口）
; 参数:
;   - rdi: 输入缓冲区指针 (float*)
;   - rsi: 输出缓冲区指针 (float*)
;   - rdx: FFT大小
; 返回: 无
yap_fft_float:
    push rbp
    mov rbp, rsp
    push rbx
    push r12
    push r13
    push r14
    push r15

    ; 保存参数
    mov r12, rdi          ; 输入缓冲区
    mov r13, rsi          ; 输出缓冲区
    mov r14, rdx          ; FFT大小

    ; 检查SIMD支持
    mov eax, 1
    cpuid
    test ecx, (1 << 28)   ; AVX支持
    jz .no_avx

    ; 使用AVX版本
    call yap_fft_simd
    jmp .exit

.no_avx:
    ; 检查SSE4.1支持
    test ecx, (1 << 19)
    jz .no_sse

    ; 使用SSE版本
    call yap_fft_sse
    jmp .exit

.no_sse:
    ; 回退到标准实现
    call yap_fft_fallback

.exit:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pop rbp
    ret

; 函数: yap_fft_simd (AVX版本)
; 描述: 使用AVX指令的FFT实现
yap_fft_simd:
    push rbp
    mov rbp, rsp

    ; AVX实现
    ; 使用256位寄存器处理8个float同时处理

    ; 计算蝶形运算
    mov rax, r14          ; FFT大小
    shr rax, 1            ; 蝶形组数

.fft_loop:
    ; 加载数据到AVX寄存器
    vmovaps ymm0, [r12]           ; 加载输入数据
    vmovaps ymm1, [r12 + 32]      ; 加载下一组数据

    ; 执行蝶形运算
    vaddps ymm2, ymm0, ymm1       ; 实部相加
    vsubps ymm3, ymm0, ymm1       ; 实部相减

    ; 应用旋转因子（简化版本）
    vmulps ymm2, ymm2, [rel rotation_factors]

    ; 保存结果
    vmovaps [r13], ymm2
    vmovaps [r13 + 32], ymm3

    ; 更新指针
    add r12, 64
    add r13, 64

    dec rax
    jnz .fft_loop

    pop rbp
    ret

; 函数: yap_fft_sse (SSE版本)
; 描述: 使用SSE指令的FFT实现
yap_fft_sse:
    push rbp
    mov rbp, rsp

    ; SSE实现
    ; 使用128位寄存器处理4个float同时处理

    mov rax, r14          ; FFT大小
    shr rax, 2            ; 每组4个样本

.sse_loop:
    ; 加载数据到SSE寄存器
    movaps xmm0, [r12]            ; 加载4个float
    movaps xmm1, [r12 + 16]       ; 加载下一组4个float

    ; 执行蝶形运算
    addps xmm2, xmm0, xmm1        ; 实部相加
    subps xmm3, xmm0, xmm1        ; 实部相减

    ; 应用旋转因子
    mulps xmm2, [rel rotation_factors_sse]

    ; 保存结果
    movaps [r13], xmm2
    movaps [r13 + 16], xmm3

    ; 更新指针
    add r12, 32
    add r13, 32

    dec rax
    jnz .sse_loop

    pop rbp
    ret

; 函数: yap_fft_fallback
; 描述: 标准C风格FFT实现（回退版本）
yap_fft_fallback:
    push rbp
    mov rbp, rsp

    ; 标准蝶形FFT算法
    mov rcx, 1                ; 当前蝶形大小
    mov rax, r14              ; FFT大小

.fft_stages:
    cmp rcx, rax
    jge .done

    ; 计算旋转因子步长
    mov rdx, rax
    xor rdx, rcx
    shr rdx, 1

    ; 蝶形运算循环
    xor rbx, rbx              ; 蝶形组索引

.butterfly_loop:
    cmp rbx, rax
    jge .next_stage

    ; 计算蝶形对索引
    mov r8, rbx
    mov r9, rbx
    add r9, rcx

    ; 加载蝶形对数据
    movss xmm0, [r12 + r8*4]      ; 第一个数实部
    movss xmm1, [r12 + r9*4]      ; 第二个数实部

    ; 蝶形运算：加法
    addss xmm2, xmm0, xmm1

    ; 蝶形运算：减法
    subss xmm3, xmm0, xmm1

    ; 保存结果
    movss [r13 + r8*4], xmm2
    movss [r13 + r9*4], xmm3

    ; 更新索引
    add rbx, rcx
    add rbx, rcx

    jmp .butterfly_loop

.next_stage:
    ; 下一阶段
    shl rcx, 1
    jmp .fft_stages

.done:
    pop rbp
    ret

; ============================================================================
; 数据段
; ============================================================================

section .data align=32

    ; 旋转因子表（简化版本）
    rotation_factors:
        dd 1.0, 0.7071, 0.0, -0.7071    ; W_4^0, W_4^1, W_4^2, W_4^3
        dd 1.0, 0.9239, 0.7071, 0.3827  ; W_8^0, W_8^1, W_8^2, W_8^3
        dd 1.0, 0.9808, 0.9239, 0.8315  ; W_16^0, W_16^1, W_16^2, W_16^3
        dd 1.0, 0.9952, 0.9808, 0.9569  ; W_32^0, W_32^1, W_32^2, W_32^3

    rotation_factors_sse:
        dd 1.0, 0.7071, 0.0, -0.7071    ; SSE版本旋转因子

; ============================================================================
; BSS段
; ============================================================================

section .bss align=32

    ; 临时缓冲区
    temp_buffer: resq 1024