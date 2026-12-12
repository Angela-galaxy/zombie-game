# Makefile —— Zombie Tsunami（Raylib 版）
#
# ★ 工具鏈：MSYS2（C:\msys64）＋ ucrt64 環境的 GCC／make／Raylib。
#   請從開始功能表開「MSYS2 UCRT64」再 cd 到本目錄執行 make；
#   或在 PowerShell 先設：
#   $env:Path = 'C:\msys64\ucrt64\bin;C:\msys64\usr\bin;' + $env:Path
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
  RM      := rm -f
  # gcc 所在資料夾＝Raylib DLL 所在；連結後自動複製到 exe 旁邊，
  # 這樣雙擊 zombie.exe 就不會跳「找不到 libraylib.dll」
  GCC_BIN := $(shell dirname $(shell which gcc))/
  COPYDLL := cp "$(GCC_BIN)libraylib.dll" "$(GCC_BIN)glfw3.dll" .
else
  TARGET  := zombie
  LDFLAGS := -lraylib -lm -lpthread -ldl -lrt -lX11
  RM      := rm -f
  COPYDLL := @:
endif

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
	$(COPYDLL)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	-$(RM) $(OBJ) $(TARGET)