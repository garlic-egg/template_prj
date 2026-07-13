# 工具链
PREFIX = arm-none-eabi
CC = $(PREFIX)-gcc
LD = $(PREFIX)-gcc
OBJCOPY = $(PREFIX)-objcopy
SIZE = $(PREFIX)-size

# 芯片参数
TARGET = template
MCU = -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16
DEFINES = -DGD32F30X_CL -DUSE_STDPERIPH_DRIVER

# 目录
SRC_DIR   = src
LIB_DIR   = lib
BUILD_DIR = build
LD_DIR = ldscripts
INC_DIR = inc
OBJ_DIR   = $(BUILD_DIR)/obj

# 源文件收集
C_SRCS  = $(wildcard $(SRC_DIR)/*.c)
C_SRCS += $(wildcard $(LIB_DIR)/CMSIS/GD/GD32F30x/Source/*.c)
C_SRCS += $(wildcard $(LIB_DIR)/GD32F30x_standard_peripheral/Source/*.c)
ASM_SRCS = $(LIB_DIR)/startup/startup_gd32f30x_cl.S

# 头文件搜索路径
INC_DIRS  = -I$(SRC_DIR)
INC_DIRS += -I$(LIB_DIR)/CMSIS/GD/GD32F30x/Include
INC_DIRS += -I$(LIB_DIR)/CMSIS
INC_DIRS += -I$(INC_DIR)
INC_DIRS += -I$(LIB_DIR)/GD32F30x_standard_peripheral/Include

# C 编译选项
CFLAGS  = $(MCU) $(DEFINES) $(INC_DIRS)
CFLAGS += -O0 -g -Wall -ffunction-sections -fdata-sections
CFLAGS += -MMD -MP
CFLAGS += -std=c11

# 链接选项
LDFLAGS  = $(MCU) -T $(LD_DIR)/gd32f307xC_flash.ld
LDFLAGS += -Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref
LDFLAGS += -Wl,--gc-sections
LDFLAGS += -specs=nosys.specs -specs=nano.specs

# ── 构建规则 ──────────────────────────────────────
# patsubst 保留源文件目录结构，镜像到 build/obj/ 下
#   src/main.c                                → build/obj/src/main.o
#   lib/.../Source/gd32f30x_gpio.c            → build/obj/lib/.../Source/gd32f30x_gpio.o
#   lib/startup/startup_gd32f30x_cl.S         → build/obj/lib/startup/startup_gd32f30x_cl.o

C_OBJS   = $(patsubst %.c, $(OBJ_DIR)/%.o, $(C_SRCS))
ASM_OBJS = $(patsubst %.S, $(OBJ_DIR)/%.o, $(ASM_SRCS))
OBJS     = $(C_OBJS) $(ASM_OBJS)

all: $(BUILD_DIR)/$(TARGET).elf
	$(SIZE) $<

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/$(TARGET).elf: $(OBJS) | $(BUILD_DIR)
	$(LD) $(LDFLAGS) $(OBJS) -o $@

# .hex 和 .bin 独立成规则，不依赖副作用，改代码后 make flash 会自动重新编译
$(BUILD_DIR)/$(TARGET).hex: $(BUILD_DIR)/$(TARGET).elf
	$(OBJCOPY) -O ihex $< $@

$(BUILD_DIR)/$(TARGET).bin: $(BUILD_DIR)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

# % 捕获完整子路径，自动创建目标目录后编译
$(OBJ_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/%.o: %.S
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# 烧录 / 清理
flash: $(BUILD_DIR)/$(TARGET).bin
	openocd -f openocd.cfg -c "program $(BUILD_DIR)/$(TARGET).bin 0x08000000 verify reset exit"

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all flash clean

-include $(C_OBJS:.o=.d)
