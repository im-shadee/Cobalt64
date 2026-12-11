BUILD_DIR ?= build
ROM_NAME  ?= cengine

# Build configuration: 'make debug' or 'make DEBUG=1'
DEBUG ?= 0
ifeq ($(DEBUG),1)
BUILD_DIR := $(BUILD_DIR)_debug
ROM_NAME  := $(ROM_NAME)_debug
endif

SRC_DIR    := engine
ASSETS_DIR ?= $(SRC_DIR)/assets
FS_DIR     := filesystem

N64_INST ?= $(HOME)/.local/n64_toolchain
export N64_INST
export PATH := $(N64_INST)/bin:$(PATH)

include $(N64_INST)/include/n64.mk
include $(N64_INST)/include/t3d.mk

DEBUG_OPT ?= -O2
OPT_FLAG  ?= -O2

ifeq ($(DEBUG),1)
N64_CFLAGS += -DDEBUG -g $(DEBUG_OPT)
else
N64_CFLAGS += $(OPT_FLAG)
endif

# Public headers are flat in engine/include; internal headers are nested under engine/internal
INC_DIRS := $(SRC_DIR)/include $(shell find $(SRC_DIR)/internal -type d)
N64_CFLAGS += $(addprefix -I,$(INC_DIRS))
N64_CFLAGS += -MMD -MP
N64_CFLAGS += -Wno-missing-braces

# Source and object files
SRC_FILES := $(shell find $(SRC_DIR) -name '*.c')
OBJS      := $(SRC_FILES:%.c=$(BUILD_DIR)/%.o)
DEPS      := $(OBJS:.o=.d)

# Assets
ASSETS_PNG := $(wildcard $(ASSETS_DIR)/*.png)
ASSETS_GLB := $(wildcard $(ASSETS_DIR)/models/*.glb)
ASSETS_WAV := $(wildcard $(ASSETS_DIR)/audio/*.wav)

ASSETS_CONV := $(ASSETS_PNG:$(ASSETS_DIR)/%.png=$(FS_DIR)/%.sprite) \
               $(ASSETS_GLB:$(ASSETS_DIR)/%.glb=$(FS_DIR)/%.t3dm) \
               $(ASSETS_WAV:$(ASSETS_DIR)/%.wav=$(FS_DIR)/%.wav64)

$(FS_DIR)/%.sprite: $(ASSETS_DIR)/%.png
	@mkdir -p $(dir $@)
	@echo "    [SPRITE] $@"
	$(N64_MKSPRITE) $(MKSPRITE_FLAGS) -o $(dir $@) "$<"

$(FS_DIR)/%.t3dm: $(ASSETS_DIR)/%.glb
	@mkdir -p $(dir $@)
	@echo "    [T3D-MODEL] $@"
	$(T3D_GLTF_TO_3D) "$<" $@ --asset-path=$(ASSETS_DIR) --verbose
	$(N64_BINDIR)/mkasset -c 1 -o $(dir $@) $@

$(FS_DIR)/%.wav64: $(ASSETS_DIR)/%.wav
	@mkdir -p $(dir $@)
	@echo "    [AUDIO] $@"
	$(N64_AUDIOCONV) $(AUDIOCONV_FLAGS) -o $(dir $@) "$<"

# Compile C sources into BUILD_DIR with generated .d dependency files
$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	@echo "    [CC] $<"
	$(N64_CC) $(N64_CFLAGS) -c "$<" -o "$@"

# Targets (relies on n64.mk rules for .elf, .dfs, and .z64)
all: $(ROM_NAME).z64

# '| filesystem' to ensure the filesystem directory exists before mkdfs runs
$(BUILD_DIR)/$(ROM_NAME).dfs: $(ASSETS_CONV) | $(FS_DIR)
$(BUILD_DIR)/$(ROM_NAME).elf: $(OBJS)

$(ROM_NAME).z64: N64_ROM_TITLE = "CEngine"
$(ROM_NAME).z64: $(BUILD_DIR)/$(ROM_NAME).elf $(BUILD_DIR)/$(ROM_NAME).dfs

$(FS_DIR):
	@mkdir -p $(FS_DIR)

debug:
	@$(MAKE) DEBUG=1

clean:
	rm -rf build build_debug $(FS_DIR) cengine.z64 cengine_debug.z64

run_debug: debug
	ares cengine_debug.z64

run: $(ROM_NAME).z64
	ares $(ROM_NAME).z64

-include $(DEPS)

.PHONY: all clean run run_debug debug
