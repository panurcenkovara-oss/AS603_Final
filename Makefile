##################################################################################
## AS603                                                                        ##
## RISC-V SWIN Embedded Program 1st                                             ##
##################################################################################
## Copyright (c) 2025 by Smart Energy-Efficient Design Lab. (SEED), KAIST       ##
## All rights reserved.                                                         ##
##                                                                              ##
##                            Written by Seokhyun Jung    (jsh8186@kaist.ac.kr) ##
##                                       Minyoung Choi    (myconejo@kaist.ac.kr)##
##                                       JeongSeop Park   (eddie020@kaist.ac.kr)##
##                            Supervised by Wanyeong Jung (wanyeong@kaist.ac.kr)##
##################################################################################

# Toolchains
TOOLCHAIN = /opt/riscv/bin/riscv32-unknown-elf-

CC       = $(TOOLCHAIN)gcc
OBJDUMP  = $(TOOLCHAIN)objdump
OBJCOPY  = $(TOOLCHAIN)objcopy
ELF2HEX  = ./common/b2h_converter

# Output directories 
OUT_DIR  			= ./out

TARGET  ?= swin_tiny
INPUT   ?= data_input

# ELF files 
ELF      		= $(OUT_DIR)/$(TARGET)_riscv.elf

# Flags for using pooled input images 
SERVER_DEFS := -D SERVER
RISCV_DEFS  := -D RISCV

##############################################################################################
# Note: you have to re-write the whole make commands if willing to use your own software. 
##############################################################################################

# Checks whether target and input are valid. 
ifeq ($(TARGET),swin_head)
ifneq ($(INPUT),prelogit)
$(warning swin_head takes prelogit.c as input. changing INPUT to prelogit...)
endif
override INPUT := prelogit
endif

ifneq ($(TARGET),swin_head)
ifeq ($(INPUT),prelogit)
$(warning prelogit.c is for swin_head.c only. changing INPUT to data_input...)
override INPUT := data_input
endif
endif

# add POOLED_INPUT flag when using pooled_input.c as swin-tiny's input.
ifeq ($(INPUT),pooled_input)
SERVER_DEFS += -D POOLED_INPUT
RISCV_DEFS  += -D POOLED_INPUT
endif

.PHONY: \
 riscv riscv_qemu riscv_head \
 hex imemhex dmemhex inputhex resulthex \
 server \
 clean

##############################################################################################
# [1] riscv: compile to risc-v
# To run with 10 full-size image (default): make riscv TARGET=swin_tiny
# To run with 1 pooled (resized) image: 	make riscv TARGET=swin_tiny INPUT=pooled_input
# To run the last layer (swin head): 		make riscv TARGET=swin_head INPUT=prelogit
##############################################################################################

riscv:
	$(shell mkdir -p $(OUT_DIR))
	$(CC) -march=rv32i_zicsr -mabi=ilp32 -Wl,-Bstatic,-Tcommon/sections_tb.lds,-Map=$(OUT_DIR)/mem.map -ffreestanding -nostartfiles \
	      -o $(ELF) \
	      ./common/start.s \
	      ./test_code/$(TARGET).c \
	      ./test_code/arena.c \
		  ./test_code/result.c \
		  ./test_code/$(INPUT).c \
		  ./test_code/swin_weights.c \
	      -lm $(RISCV_DEFS)
	$(OBJDUMP) --disassemble-all -d $(ELF) > $(OUT_DIR)/$(TARGET)_riscv.dis



##############################################################################################
# [2] convert elf to hex
# make hex TARGET=swin_tiny (for both full swin_tiny & pooled)
# make hex TARGET=swin_head (for swin_head)
##############################################################################################
MEMORY_BYTE_WIDTH ?= 4
IMEM_SIZE = 524288			# 	2MB (512k Words)
DMEM_SIZE = 134217728		# 512MB (128M Words)

imemhex: $(ELF)
	$(OBJCOPY) -O binary -j .text $< $(OUT_DIR)/$(TARGET)_imem.bin
	$(ELF2HEX) $(OUT_DIR)/$(TARGET)_imem.bin $(OUT_DIR)/$(TARGET)_imem.hex $(MEMORY_BYTE_WIDTH) $(DMEM_SIZE)

dmemhex: $(ELF)
	$(OBJCOPY) -O binary \
	    -j .data -j .sdata -j .weights -j .label \
	    $< $(OUT_DIR)/$(TARGET)_dmem.bin
	$(ELF2HEX) $(OUT_DIR)/$(TARGET)_dmem.bin $(OUT_DIR)/$(TARGET)_dmem.hex $(MEMORY_BYTE_WIDTH) $(DMEM_SIZE)

inputhex: $(ELF)
	$(OBJCOPY) --dump-section .input=$(OUT_DIR)/$(TARGET)_input.bin $(ELF)
	$(ELF2HEX) $(OUT_DIR)/$(TARGET)_input.bin $(OUT_DIR)/$(TARGET)_input.hex $(MEMORY_BYTE_WIDTH) $(DMEM_SIZE)	

resulthex: $(ELF)
	$(OBJCOPY) --dump-section .result=$(OUT_DIR)/$(TARGET)_result.bin $(ELF)
	$(ELF2HEX) $(OUT_DIR)/$(TARGET)_result.bin $(OUT_DIR)/$(TARGET)_result.hex $(MEMORY_BYTE_WIDTH) $(DMEM_SIZE)

hex: imemhex dmemhex inputhex resulthex	



##############################################################################################
# [3] riscv_qemu: compile to risc-v
# To run with 10 full-size image (default): make riscv_qemu TARGET=swin_tiny
# To run with 1 pooled (resized) image: 	make riscv_qemu TARGET=swin_tiny INPUT=pooled_input
# To run the last layer (swin head): 		make riscv_qemu TARGET=swin_head INPUT=prelogit
##############################################################################################
riscv_qemu:
	$(shell mkdir -p $(OUT_DIR))
	$(CC) -march=rv32i_zicsr -mabi=ilp32 -Wl,-Bstatic,-Tcommon/sections_qemu.lds,-Map=$(OUT_DIR)/mem.map -ffreestanding -nostartfiles \
	      -o $(ELF) \
	      ./common/start.s \
	      ./test_code/$(TARGET).c \
	      ./test_code/arena.c \
		  ./test_code/result.c \
		  ./test_code/$(INPUT).c \
		  ./test_code/swin_weights.c \
	      -lm $(RISCV_DEFS)
	$(OBJDUMP) --disassemble-all -d $(ELF) > $(OUT_DIR)/$(TARGET)_riscv.dis



##############################################################################################
# [4] server: compile and run natively on server
# To run with 10 full-size image (default): make server TARGET=swin_tiny
# To run with 1 pooled (resized) image: 	make server TARGET=swin_tiny INPUT=pooled_input
# To run the last layer (swin head): 		make server TARGET=swin_head INPUT=prelogit
##############################################################################################
server:
	$(shell mkdir -p $(OUT_DIR))
	gcc  ./test_code/$(TARGET).c \
		./test_code/arena.c \
		./test_code/result.c \
		./test_code/$(INPUT).c \
		./test_code/swin_weights.c \
		./test_code/util.c \
	    -lm \
		-o $(OUT_DIR)/$(TARGET)_server $(SERVER_DEFS)
	$(OUT_DIR)/$(TARGET)_server

##############################################################################################
# [5] clean: Clean up compiled outputs in ./out folder
##############################################################################################
clean:
	rm -f $(OUT_DIR)/*.elf $(OUT_DIR)/*.hex $(OUT_DIR)/*.dis $(OUT_DIR)/*.bin $(OUT_DIR)/mem.map