###############################################################################
# Makefile for the Wordclock firmware
###############################################################################

PROJECT = main
MCU = atmega8
TARGET = main.elf
CC = avr-gcc
OBJCOPY = avr-objcopy
OBJDUMP = avr-objdump
SIZE = avr-size

COMMON = -mmcu=$(MCU) -mcall-prologues
CFLAGS = $(COMMON) -Wall -Wextra -Werror=implicit-function-declaration -Os -fsigned-char
CFLAGS += -flto -ffunction-sections -fdata-sections -MMD -MP
LDFLAGS = $(COMMON) -flto -Wl,--gc-sections -Wl,--relax

HEX_FLASH_FLAGS = -R .eeprom
HEX_EEPROM_FLAGS = -j .eeprom --set-section-flags=.eeprom=alloc,load
HEX_EEPROM_FLAGS += --change-section-lma .eeprom=0 --no-change-warnings

OBJECTS = main.o wordclock_logic.o clock_core.o menu.o config_eeprom.o display_control.o button_input.o

.PHONY: all clean size

all: $(TARGET) main.hex main.eep size

main.o: ../main.c
	$(CC) $(CFLAGS) -c $< -o $@

wordclock_logic.o: ../wordclock_logic.c ../wordclock_logic.h
	$(CC) $(CFLAGS) -c ../wordclock_logic.c -o $@

clock_core.o: ../clock_core.c ../clock_core.h
	$(CC) $(CFLAGS) -c ../clock_core.c -o $@

menu.o: ../menu.c ../menu.h ../clock_core.h ../wordclock_settings.h
	$(CC) $(CFLAGS) -c ../menu.c -o $@

config_eeprom.o: ../config_eeprom.c ../config_eeprom.h ../clock_core.h ../wordclock_settings.h
	$(CC) $(CFLAGS) -c ../config_eeprom.c -o $@

display_control.o: ../display_control.c ../display_control.h ../clock_core.h ../wordclock_settings.h
	$(CC) $(CFLAGS) -c ../display_control.c -o $@

button_input.o: ../button_input.c ../button_input.h
	$(CC) $(CFLAGS) -c ../button_input.c -o $@

$(TARGET): $(OBJECTS)
	$(CC) $(LDFLAGS) $(OBJECTS) -o $@

main.hex: $(TARGET)
	$(OBJCOPY) -O ihex $(HEX_FLASH_FLAGS) $< $@

main.eep: $(TARGET)
	-$(OBJCOPY) $(HEX_EEPROM_FLAGS) -O ihex $< $@ || true

main.lss: $(TARGET)
	$(OBJDUMP) -h -S $< > $@

size: $(TARGET)
	$(SIZE) -C --mcu=$(MCU) $(TARGET)

clean:
	rm -f $(OBJECTS) $(OBJECTS:.o=.d) main.elf main.hex main.eep main.lss

-include $(OBJECTS:.o=.d)
