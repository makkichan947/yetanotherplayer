#!/bin/bash

# ============================================================================
# YetAnotherPlayer 构建脚本
# ============================================================================
# 作者: Yaku Makki
# 版本: 1.0.0
# ============================================================================

set -e

# 项目信息
PROJECT_NAME="yetanotherplayer"
VERSION="1.0.0"
BUILD_DIR="build"
DIST_DIR="dist"

# 颜色输出
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# 日志函数
log_info() {
    echo -e "${BLUE}[INFO]${NC} $*"
}

log_warn() {
    echo -e "${YELLOW}[WARN]${NC} $*"
}

log_error() {
    echo -e "${RED}[ERROR]${NC} $*"
}

log_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $*"
}

# 检查依赖
check_dependencies() {
    log_info "检查构建依赖..."

    # 检查编译器
    if ! command -v gcc &> /dev/null; then
        log_error "未找到gcc编译器"
        exit 1
    fi

    # 检查汇编器
    if ! command -v nasm &> /dev/null; then
        log_error "未找到nasm汇编器"
        exit 1
    fi

    # 检查ALSA开发库
    if ! pkg-config --exists alsa; then
        log_error "未找到ALSA开发库"
        exit 1
    fi

    # 检查ncurses开发库
    if ! pkg-config --exists ncurses; then
        log_error "未找到ncurses开发库"
        exit 1
    fi

    # 检查curl开发库
    if ! pkg-config --exists libcurl; then
        log_warn "未找到libcurl开发库，网络功能将被禁用"
    fi

    log_success "依赖检查完成"
}

# 清理构建目录
clean_build() {
    log_info "清理构建目录..."
    rm -rf "$BUILD_DIR" "$DIST_DIR"
    log_success "清理完成"
}

# 创建目录
create_directories() {
    log_info "创建必要目录..."
    mkdir -p "$BUILD_DIR" "$DIST_DIR"
    log_success "目录创建完成"
}

# 编译汇编文件
compile_assembly() {
    log_info "编译汇编文件..."

    find asm -name "*.asm" | while read -r asm_file; do
        obj_file="$BUILD_DIR/${asm_file#asm/}"
        obj_file="${obj_file%.asm}.o"

        mkdir -p "$(dirname "$obj_file")"

        log_info "汇编: $asm_file -> $obj_file"
        if ! nasm -f elf64 -g -F dwarf "$asm_file" -o "$obj_file"; then
            log_error "汇编失败: $asm_file"
            exit 1
        fi
    done

    log_success "汇编文件编译完成"
}

# 编译C文件
compile_c_sources() {
    log_info "编译C源文件..."

    # 编译标志
    CFLAGS="-Wall -Wextra -Werror -O3 -march=native -mtune=native"
    CFLAGS="$CFLAGS -DYAP_VERSION=\\\"$VERSION\\\""
    CFLAGS="$CFLAGS -Iinclude -Isrc"
    CFLAGS="$CFLAGS $(pkg-config --cflags alsa ncurses)"
    CFLAGS="$CFLAGS $(pkg-config --cflags libcurl 2>/dev/null || true)"

    # 链接标志
    LDFLAGS="-lc -lm -lpthread"
    LDFLAGS="$LDFLAGS $(pkg-config --libs alsa ncurses)"
    LDFLAGS="$LDFLAGS $(pkg-config --libs libcurl 2>/dev/null || true)"

    find src -name "*.c" | while read -r c_file; do
        obj_file="$BUILD_DIR/${c_file#src/}"
        obj_file="${obj_file%.c}.o"

        mkdir -p "$(dirname "$obj_file")"

        log_info "编译: $c_file -> $obj_file"
        if ! gcc $CFLAGS -c "$c_file" -o "$obj_file"; then
            log_error "编译失败: $c_file"
            exit 1
        fi
    done

    log_success "C源文件编译完成"
}

# 链接目标文件
link_executable() {
    log_info "链接可执行文件..."

    # 收集所有目标文件
    objects=$(find "$BUILD_DIR" -name "*.o" | tr '\n' ' ')

    # 链接
    if ! gcc $objects -o "$DIST_DIR/$PROJECT_NAME" $LDFLAGS; then
        log_error "链接失败"
        exit 1
    fi

    # 设置可执行权限
    chmod +x "$DIST_DIR/$PROJECT_NAME"

    log_success "链接完成: $DIST_DIR/$PROJECT_NAME"
}

# 显示构建统计
show_stats() {
    log_info "构建统计:"

    # 可执行文件大小
    if [[ -f "$DIST_DIR/$PROJECT_NAME" ]]; then
        size=$(du -h "$DIST_DIR/$PROJECT_NAME" | cut -f1)
        echo "  可执行文件大小: $size"
    fi

    # 源代码统计
    c_lines=$(find src include -name "*.c" -o -name "*.h" | xargs wc -l 2>/dev/null | tail -1 | awk '{print $1}' || echo 0)
    asm_lines=$(find asm -name "*.asm" | xargs wc -l 2>/dev/null | tail -1 | awk '{print $1}' || echo 0)
    total_lines=$((c_lines + asm_lines))

    echo "  C/C++代码行数: $c_lines"
    echo "  汇编代码行数: $asm_lines"
    echo "  总代码行数: $total_lines"

    if [[ $total_lines -gt 0 ]]; then
        asm_percent=$((asm_lines * 100 / total_lines))
        echo "  汇编代码占比: $asm_percent%"
    fi

    # 目标文件统计
    obj_count=$(find "$BUILD_DIR" -name "*.o" | wc -l)
    echo "  目标文件数量: $obj_count"
}

# 主函数
main() {
    echo "========================================"
    echo "  YetAnotherPlayer 构建脚本 v$VERSION"
    echo "========================================"

    # 解析命令行参数
    BUILD_TYPE="release"
    CLEAN_BUILD=false

    while [[ $# -gt 0 ]]; do
        case $1 in
            --debug)
                BUILD_TYPE="debug"
                shift
                ;;
            --clean)
                CLEAN_BUILD=true
                shift
                ;;
            --help)
                echo "用法: $0 [--debug] [--clean] [--help]"
                echo ""
                echo "选项:"
                echo "  --debug    构建调试版本"
                echo "  --clean    清理构建目录后构建"
                echo "  --help     显示此帮助信息"
                exit 0
                ;;
            *)
                log_error "未知选项: $1"
                exit 1
                ;;
        esac
    done

    # 检查依赖
    check_dependencies

    # 清理构建目录（如果请求）
    if [[ "$CLEAN_BUILD" == true ]]; then
        clean_build
    fi

    # 创建目录
    create_directories

    # 编译汇编文件
    compile_assembly

    # 编译C文件
    compile_c_sources

    # 链接可执行文件
    link_executable

    # 显示统计信息
    show_stats

    echo ""
    log_success "构建完成！"
    echo "可执行文件位于: $DIST_DIR/$PROJECT_NAME"
    echo ""
    echo "运行方式:"
    echo "  ./$DIST_DIR/$PROJECT_NAME"
    echo "  或者"
    echo "  make install  # 安装到系统"
}

# 执行主函数
main "$@"