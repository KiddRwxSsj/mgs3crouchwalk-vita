TARGET = mgs3cw
CC = arm-vita-eabi-gcc
CFLAGS = -Wl,-q -Wall -O2 -nostartfiles -mcpu=cortex-a9 -mthumb -fno-builtin -std=gnu17
LIBS = -ltaihen_stub -lSceIofilemgr_stub -lSceCtrl_stub -lSceLibKernel_stub -lSceCtrl_stub

all: $(TARGET).suprx

$(TARGET).suprx: $(TARGET).velf
	vita-make-fself -c $< $@

$(TARGET).velf: $(TARGET).elf
	vita-elf-create -e exports.yml $< $@

$(TARGET).elf: main.c
	$(CC) $(CFLAGS) $< $(LIBS) -o $@

clean:
	rm -f $(TARGET).elf $(TARGET).velf $(TARGET).suprx
