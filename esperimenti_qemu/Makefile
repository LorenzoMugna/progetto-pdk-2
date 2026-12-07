KERNEL_DIR ?= /lib/modules/`uname -r`/build

obj-m = 0-iniziale.o

compile_commands.json:
	make -C $(KERNEL_DIR) M=`pwd` compile_commands.json

all:
	make -C $(KERNEL_DIR) M=`pwd` compile_commands.json
	make -C $(KERNEL_DIR) M=`pwd` modules


clean:
	make -C $(KERNEL_DIR) M=`pwd` clean
