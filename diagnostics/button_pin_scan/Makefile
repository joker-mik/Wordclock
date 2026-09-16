MCU = atmega8
CC = avr-gcc
OBJCOPY = avr-objcopy
SIZE = avr-size

CFLAGS = -mmcu=$(MCU) -DF_CPU=8000000UL -Wall -Wextra -Os
LDFLAGS = -mmcu=$(MCU)

all: button_pin_scan.hex size

button_pin_scan.elf: main.c
	$(CC) $(CFLAGS) $< -o $@ $(LDFLAGS)

button_pin_scan.hex: button_pin_scan.elf
	$(OBJCOPY) -O ihex -R .eeprom $< $@

size: button_pin_scan.elf
	$(SIZE) -C --mcu=$(MCU) $<

clean:
	rm -f button_pin_scan.elf button_pin_scan.hex

.PHONY: all size clean
