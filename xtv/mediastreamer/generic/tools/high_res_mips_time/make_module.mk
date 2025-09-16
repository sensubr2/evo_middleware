
.PHONY : all

FILES := high_res_time.o 
TEST_APP := test_high_res_time

GCC_INC := .

# linux - pc
#KERNEL_DIR := /lib/modules/`uname -r`/build
#CFLAGS += -O2 -fomit-frame-pointer -I$(KERNEL_INC_DIR) -I/usr/include -I/usr/lib/bcc/include/ -nostdinc

# linux - bcm
#KERNEL_DIR  := inc/bcm_kernel_headers
#CC := /opt/toolchains/uclibc-crosstools/bin/mips-linux-uclibc-gcc
KERNEL_DIR  := /opt/brcm/linux-2.6.x/
CC := /opt/toolchains/uclibc-crosstools_linux-2.6.12.0_gcc-3.4.2_uclibc-20050502-20050915/bin/mips-linux-uclibc-gcc

# for adding stdarg.h
#GCC_INC := /opt/toolchains/uclibc-crosstools/lib/gcc-lib/mips-linux-uclibc/3.3.5/install-tools/include
GCC_INC :=/opt/toolchains/uclibc-crosstools_linux-2.6.12.0_gcc-3.4.2_uclibc-20050502-20050915/mips-linux-uclibc/include/linux -I/opt/brcm/linux-2.6.x/include/asm-mips/mach-generic -I/opt/toolchains/uclibc-crosstools_linux-2.6.12.0_gcc-3.4.2_uclibc-20050502-20050915/lib/gcc/mips-linux-uclibc/3.4.2/include/

# linux - bcm help
CFLAGS +=  -Wall -Wstrict-prototypes -Wno-trigraphs -fno-strict-aliasing -fno-common -G 0 -mno-abicalls -fno-pic -pipe  -finline-limit=100000 -mabi=32 -march=mips32 -Wa,-32 -Wa,-march=mips32 -Wa,-mips32 -Wa,--trap -DMODULE -mlong-calls -D__KERNEL__



KERNEL_INC_DIR := $(KERNEL_DIR)/include

CFLAGS += -O2 -fomit-frame-pointer -I$(KERNEL_INC_DIR) -I$(GCC_INC) -nostdinc
 
all: 	$(FILES) $(TEST_APP)
	cp $? /home/nfs/bcm97038_C0/rootfs/build/ymirsky/
	cp  test_high_res_time.c /home/nfs/bcm97038_C0/rootfs/build/ymirsky/
	@echo
	@echo Files were copied to /build/ymirsky on the STB!!!
	@echo

$(TEST_APP) : test_high_res_time.c
	$(CC) -g $< -o $@

clean: 
