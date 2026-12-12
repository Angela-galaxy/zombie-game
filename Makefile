# Makefile —— Zombie Tsunami（Raylib 版）
#
# ★ 使用前請先安裝工具鏈（目前這台電腦還沒裝）：
#   1. GCC：MinGW-w64 或 MSYS2（提供 gcc 與 make）
#   2. Raylib：下載含標頭檔與函式庫的版本，並讓 gcc 找得到
#
# 常用指令：
#   make         編譯
#   make run     編譯並執行
#   make clean   清除編譯產物

CC     := gcc
CFLAGS := -std=c11 -Wall -Wextra -Iinclude

# 所有 .c 原始檔（依資料夾列舉）
SRC := $(wildcard src/*.c) \
       $(wildcard src/core/*.c) \
       $(wildcard src/objects/*.c) \
       $(wildcard src/media/*.c)
OBJ := $(SRC:.c=.o)

# 作業系統相關設定（Windows / Unix 自動切換）
ifeq ($(OS),Windows_NT)
  TARGET  := zombie.exe
  LDFLAGS := -lraylib -lopengl32 -lgdi32 -lwinmm
  RM      := del /Q
else
  TARGET  := zombie
  LDFLAGS := -lraylib -lm -lpthread -ldl -lrt -lX11
  RM      := rm -f
endif

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	-$(RM) $(OBJ) $(TARGET)