/**
 * @file x86_64.h
 * @brief x86-64架构相关定义和内联汇编接口
 * @author Yaku Makki
 * @version 1.0.0
 */

#ifndef YAP_ARCH_X86_64_H
#define YAP_ARCH_X86_64_H

#ifdef __x86_64__

/* CPU特性检测 */
#define YAP_CPUID_AVX    (1 << 28)
#define YAP_CPUID_SSE4_1 (1 << 19)
#define YAP_CPUID_SSE4_2 (1 << 20)

/* SIMD数据类型对齐 */
#define YAP_SIMD_ALIGN  16
#define YAP_AVX_ALIGN   32

/* 内存屏障 */
#define YAP_MEMORY_BARRIER() __asm__ volatile("" ::: "memory")
#define YAP_SSE_FENCE()      __asm__ volatile("sfence" ::: "memory")
#define YAP_LFENCE()         __asm__ volatile("lfence" ::: "memory")

/* CPU暂停指令 */
#define YAP_CPU_PAUSE()      __asm__ volatile("pause\n\t" ::: "memory")

/* 快速系统调用 */
static inline long yap_syscall1(long syscall_num, long arg1) {
    long ret;
    __asm__ volatile(
        "syscall"
        : "=a"(ret)
        : "a"(syscall_num), "D"(arg1)
        : "rcx", "r11", "memory"
    );
    return ret;
}

static inline long yap_syscall3(long syscall_num, long arg1, long arg2, long arg3) {
    long ret;
    __asm__ volatile(
        "syscall"
        : "=a"(ret)
        : "a"(syscall_num), "D"(arg1), "S"(arg2), "d"(arg3)
        : "rcx", "r11", "memory"
    );
    return ret;
}

/* 原子操作 */
static inline int yap_atomic_inc(volatile int *ptr) {
    int old_val;
    __asm__ volatile(
        "lock; xaddl %0, %1"
        : "=r"(old_val), "=m"(*ptr)
        : "0"(1), "m"(*ptr)
        : "memory"
    );
    return old_val + 1;
}

static inline int yap_atomic_dec(volatile int *ptr) {
    int old_val;
    __asm__ volatile(
        "lock; xaddl %0, %1"
        : "=r"(old_val), "=m"(*ptr)
        : "0"(-1), "m"(*ptr)
        : "memory"
    );
    return old_val - 1;
}

/* 位操作 */
static inline int yap_bsf(uint64_t value) {
    int pos;
    __asm__ volatile(
        "bsf %1, %0"
        : "=r"(pos)
        : "r"(value)
        : "cc"
    );
    return pos;
}

static inline int yap_bsr(uint64_t value) {
    int pos;
    __asm__ volatile(
        "bsr %1, %0"
        : "=r"(pos)
        : "r"(value)
        : "cc"
    );
    return pos;
}

/* 性能计数器 */
static inline uint64_t yap_rdtsc(void) {
    uint32_t low, high;
    __asm__ volatile(
        "rdtsc"
        : "=a"(low), "=d"(high)
    );
    return ((uint64_t)high << 32) | low;
}

static inline uint64_t yap_rdtscp(void) {
    uint32_t low, high, aux;
    __asm__ volatile(
        "rdtscp"
        : "=a"(low), "=d"(high), "=c"(aux)
    );
    return ((uint64_t)high << 32) | low;
}

#else
#error "YetAnotherPlayer currently only supports x86-64 architecture"
#endif /* __x86_64__ */

#endif /* YAP_ARCH_X86_64_H */