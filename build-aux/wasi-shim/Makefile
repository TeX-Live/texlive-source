# Builds libwasi_compat.a (the mkstemp() shim) with wasi-sdk for wasm32-wasip1.
#
#   make            ->  libwasi_compat.a
#   make clean

WASI_SDK_HOME ?= /opt/wasi-sdk-34.0-x86_64-linux
WASI_SHIM_SRC_DIR ?= 
WASI_TARGET   ?= wasm32-wasip1
SYSROOT       ?= $(WASI_SDK_HOME)/share/wasi-sysroot


#CC ?= $(WASI_SDK_HOME)/bin/clang --target=wasm32-wasip1 --sysroot=$(WASI_SDK_HOME)/share/wasi-sysroot
#AR ?= $(WASI_SDK_HOME)/bin/llvm-ar
#RANLIB ?= $(WASI_SDK_HOME)/bin/llvm-ranlib

ifeq ($(origin CC),default)
CC := $(WASI_SDK_HOME)/bin/clang
endif
ifeq ($(origin AR),default)
AR := $(WASI_SDK_HOME)/bin/llvm-ar
endif
ifeq ($(strip $(RANLIB)),)
RANLIB := $(WASI_SDK_HOME)/bin/llvm-ranlib
endif



TARGET_FLAGS ?= --target=$(WASI_TARGET) --sysroot=$(SYSROOT)
CPPFLAGS += -DWASI_SHIM_ENABLE_STAT_WRAPPERS
CFLAGS ?= -O2 -fno-lto
WARNINGS     ?= 
STD          ?= 


WASI_COMPAT_SRC = $(WASI_SHIM_SRC_DIR)/wasi_compat.c
WASI_COMPAT_HEADER = $(WASI_SHIM_SRC_DIR)/wasi_compat.h
WASI_COMPAT_OBJ = wasi_compat.o
WASI_COMPAT_LIB = libwasi_compat.a


.PHONY: all clean

all: $(WASI_COMPAT_LIB)

$(WASI_COMPAT_OBJ): $(WASI_COMPAT_HEADER) $(WASI_COMPAT_SRC)
	$(CC) $(TARGET_FLAGS) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) $(STD) -I$(WASI_SHIM_SRC_DIR) -c $(WASI_COMPAT_SRC) -o $@

$(WASI_COMPAT_LIB): $(WASI_COMPAT_OBJ)
	$(AR) rcs $@ $^
	$(RANLIB) $@


clean:
	rm -f $(WASI_COMPAT_OBJ) $(WASI_COMPAT_LIB)
