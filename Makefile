# SPDX-License-Identifier: GPL-3.0-or-later
# SystemStateManager PS5 payload project.

PS5_HOST ?= ps5
PS5_PORT ?= 9021

include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk

CFLAGS  += -Wall -Wextra -g -O2 -fPIC -fno-stack-protector
CFLAGS  += -Iinclude
LDFLAGS += -lSceUserService -lSceSystemService -lpthread

SSM_LIB_SRC := src/SystemStateManager.c

.PHONY: all clean

all: SystemStateManager.elf

SystemStateManager.elf: payload/SystemStateManagerServer.c $(SSM_LIB_SRC) include/SystemStateManager.h
	$(CC) $(CFLAGS) -o $@ payload/SystemStateManagerServer.c $(SSM_LIB_SRC) $(LDFLAGS)

clean:
	rm -f SystemStateManager.elf
