build:
	idf.py build

log:
	idf.py monitor

gdbserver:
	openocd -f interface/jlink.cfg -c "adapter speed 5000" -f target/esp32s3.cfg

debug:
	xtensa-esp32-elf-gdb -ex "target extended-remote localhost:3333" -x gdbinit build/drumbeam.elf

flash:
	xtensa-esp32-elf-gdb -x gdbinit -ex "target remote localhost:3333" build/drumbeam.elf -ex "mon program build/drumbeam.bin 0x10000"