CC = arm-none-eabi-gcc
MCU = -mcpu=cortex-m0plus -mthumb
OCD_TARGET = target/stm32g0x.cfg
INCLUDE = -I../../third_party/cmsis_core/Include \
		  -I../../third_party/cmsis_device_g0/Include
CFLAGS = $(MCU) -O2 -ffunction-sections -fdata-sections
LDFLAGS = $(MCU) -nostartfiles --specs=nano.specs -T test.ld -Wl,-Map=test.map -Wl,--gc-sections

test.elf: startup.o test.o test.ld
	$(CC) $(LDFLAGS) test.o startup.o -o test.elf

startup.o: startup.c
	$(CC) -c $(CFLAGS) startup.c -o startup.o

test.o: test.c
	$(CC) -c $(CFLAGS) $(INCLUDE) test.c -o test.o


.PHONY: clean flash
clean:
	rm -f *.o *.elf *.map
flash: test.elf
	openocd -f interface/stlink.cfg -c "transport select swd" -f $(OCD_TARGET) -c "program test.elf verify reset exit"