# Context switch test for setjmp/longjmp in ../esp32/locore.S.
CC      = /opt/xtensa-esp-elf/bin/xtensa-esp32-elf-gcc
CFLAGS  = -Os -Wall -ffreestanding -nostdlib -mtext-section-literals -I. -I../include
ESPTOOL = /home/keiki/esp/venv/bin/esptool
QEMU    = /opt/qemu-esp-9.2.2/bin/qemu-system-xtensa
OBJS    = locore0.o locore.o test.o

vpath %.S ../esp32

all: flash.bin

machine:
	ln -s ../include machine

$(OBJS): | machine

%.o: %.S
	$(CC) $(CFLAGS) -c $<
%.o: %.c
	$(CC) $(CFLAGS) -c $<

test.elf: $(OBJS) k.ld
	$(CC) $(CFLAGS) -T k.ld -o $@ $(OBJS)
test.bin: test.elf
	$(ESPTOOL) --chip esp32 elf2image --flash-mode dio --flash-freq 40m \
	    --flash-size 16MB -o $@ $< >/dev/null
flash.bin: test.bin
	dd if=/dev/zero bs=1M count=16 2>/dev/null | tr '\000' '\377' > $@
	dd if=test.bin of=$@ bs=4096 seek=1 conv=notrunc 2>/dev/null

run: flash.bin
	timeout --foreground 15 $(QEMU) -nographic -machine esp32 \
	    -drive file=flash.bin,if=mtd,format=raw; true

clean:
	rm -f *.o test.elf test.bin flash.bin machine
