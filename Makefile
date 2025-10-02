# ============================================================================
# YetAnotherPlayer - 主构建文件
# ============================================================================
# 作者: Yaku Makki
# 版本: 1.0.0
# ============================================================================

# 项目信息
PROJECT_NAME = yetanotherplayer
VERSION = 1.0.0
AUTHOR = Yaku Makki

# 编译器和工具
CC = gcc
CXX = g++
AS = nasm
AR = ar
LD = ld

# 编译标志
CFLAGS = -Wall -Wextra -Werror -O3 -march=native -mtune=native
CFLAGS += -DYAP_VERSION=\"$(VERSION)\"
CFLAGS += -Iinclude -Isrc

# 汇编标志
ASFLAGS = -f elf64 -g -F dwarf

# 链接标志
LDFLAGS = -lc -lm -lpthread -lasound -lncurses -lcurl

# 调试标志
DEBUG_CFLAGS = -g -DDEBUG -O0
RELEASE_CFLAGS = -O3 -DNDEBUG -flto

# 目录
SRC_DIR = src
ASM_DIR = asm
INCLUDE_DIR = include
BUILD_DIR = build
DIST_DIR = dist
DOC_DIR = docs

# 源文件分类
C_SOURCES = $(shell find $(SRC_DIR) -name "*.c")
ASM_SOURCES = $(shell find $(ASM_DIR) -name "*.asm")
HEADERS = $(shell find $(INCLUDE_DIR) -name "*.h")

# 对象文件
C_OBJECTS = $(patsubst $(SRC_DIR)/%.c, $(BUILD_DIR)/%.o, $(C_SOURCES))
ASM_OBJECTS = $(patsubst $(ASM_DIR)/%.asm, $(BUILD_DIR)/%.o, $(ASM_SOURCES))
OBJECTS = $(C_OBJECTS) $(ASM_OBJECTS)

# 可执行文件
TARGET = $(DIST_DIR)/$(PROJECT_NAME)

# 默认目标
.PHONY: all clean install uninstall debug release test docs help

all: release

# 调试版本
debug: CFLAGS += $(DEBUG_CFLAGS)
debug: $(TARGET)

# 发布版本
release: CFLAGS += $(RELEASE_CFLAGS)
release: $(TARGET)

# 主目标
$(TARGET): $(OBJECTS) | $(DIST_DIR)
	@echo "链接 $(PROJECT_NAME)..."
	$(CC) $(OBJECTS) -o $(TARGET) $(LDFLAGS)
	@echo "构建完成: $(TARGET)"

# 编译C源文件
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c $(HEADERS) | $(BUILD_DIR)
	@echo "编译 $<"
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# 编译汇编源文件
$(BUILD_DIR)/%.o: $(ASM_DIR)/%.asm | $(BUILD_DIR)
	@echo "汇编 $<"
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) $< -o $@

# 创建目录
$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

$(DIST_DIR):
	@mkdir -p $(DIST_DIR)

# 清理
clean:
	@echo "清理构建文件..."
	@rm -rf $(BUILD_DIR) $(DIST_DIR)
	@echo "清理完成"

# 完全清理
distclean: clean
	@rm -rf $(DOC_DIR)/html $(DOC_DIR)/latex

# 安装
install: release
	@echo "安装 $(PROJECT_NAME)..."
	@mkdir -p $(DESTDIR)/usr/bin
	@mkdir -p $(DESTDIR)/usr/share/$(PROJECT_NAME)
	@mkdir -p $(DESTDIR)/usr/share/man/man1
	@mkdir -p $(DESTDIR)/etc/$(PROJECT_NAME)
	@cp $(TARGET) $(DESTDIR)/usr/bin/
	@cp -r config/* $(DESTDIR)/etc/$(PROJECT_NAME)/
	@cp -r themes $(DESTDIR)/usr/share/$(PROJECT_NAME)/
	@gzip -c docs/$(PROJECT_NAME).1 > $(DESTDIR)/usr/share/man/man1/$(PROJECT_NAME).1.gz
	@echo "安装完成"

# 卸载
uninstall:
	@echo "卸载 $(PROJECT_NAME)..."
	@rm -f $(DESTDIR)/usr/bin/$(PROJECT_NAME)
	@rm -rf $(DESTDIR)/usr/share/$(PROJECT_NAME)
	@rm -f $(DESTDIR)/usr/share/man/man1/$(PROJECT_NAME).1.gz
	@rm -rf $(DESTDIR)/etc/$(PROJECT_NAME)
	@echo "卸载完成"

# 测试
test: debug
	@echo "运行测试..."
	@./scripts/test.sh

# 文档
docs:
	@echo "生成文档..."
	@doxygen $(DOC_DIR)/Doxyfile
	@mkdir -p $(DOC_DIR)/html $(DOC_DIR)/latex
	@echo "文档生成完成"

# 代码统计
stats:
	@echo "代码统计:"
	@echo "C源文件: $(words $(C_SOURCES))"
	@echo "汇编源文件: $(words $(ASM_SOURCES))"
	@echo "头文件: $(words $(HEADERS))"
	@echo "总源代码行数:"
	@find $(SRC_DIR) $(ASM_DIR) $(INCLUDE_DIR) -name "*.c" -o -name "*.asm" -o -name "*.h" | xargs wc -l | tail -1
	@echo "汇编代码占比:"
	@asm_lines=$$(find $(ASM_DIR) -name "*.asm" | xargs wc -l | tail -1 | awk '{print $$1}'); \
	 total_lines=$$(find $(SRC_DIR) $(ASM_DIR) $(INCLUDE_DIR) -name "*.c" -o -name "*.asm" -o -name "*.h" | xargs wc -l | tail -1 | awk '{print $$1}'); \
	 echo "scale=2; $$asm_lines * 100 / $$total_lines" | bc -l

# 依赖检查
deps:
	@echo "检查依赖..."
	@which $(CC) > /dev/null || (echo "错误: 未安装gcc" && exit 1)
	@which $(AS) > /dev/null || (echo "错误: 未安装nasm" && exit 1)
	@pkg-config --exists alsa || (echo "错误: 未安装alsa-lib" && exit 1)
	@pkg-config --exists ncurses || (echo "错误: 未安装ncurses" && exit 1)
	@which curl > /dev/null || (echo "警告: 未安装curl，可能影响网络功能")
	@echo "依赖检查完成"

# 格式化代码
format:
	@echo "格式化代码..."
	@find $(SRC_DIR) $(INCLUDE_DIR) -name "*.c" -o -name "*.h" | xargs clang-format -i
	@echo "格式化完成"

# 静态分析
analyze:
	@echo "静态分析..."
	@which cppcheck > /dev/null && cppcheck --enable=all --std=c99 $(SRC_DIR) $(INCLUDE_DIR) || echo "警告: 未安装cppcheck"
	@echo "分析完成"

# 帮助
help:
	@echo "$(PROJECT_NAME) v$(VERSION)"
	@echo "可用目标:"
	@echo "  all       - 构建发布版本 (默认)"
	@echo "  debug     - 构建调试版本"
	@echo "  release   - 构建发布版本"
	@echo "  clean     - 清理构建文件"
	@echo "  install   - 安装程序"
	@echo "  uninstall - 卸载程序"
	@echo "  test      - 运行测试"
	@echo "  docs      - 生成文档"
	@echo "  stats     - 显示代码统计"
	@echo "  deps      - 检查依赖"
	@echo "  format    - 格式化代码"
	@echo "  analyze   - 静态分析"
	@echo "  help      - 显示此帮助"

# 版本信息
version:
	@echo "$(PROJECT_NAME) v$(VERSION)"
	@echo "作者: $(AUTHOR)"

# 默认目标
.DEFAULT_GOAL := all

# 包含依赖文件
-include $(OBJECTS:.o=.d)