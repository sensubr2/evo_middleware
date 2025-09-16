# To build, just run make. 
# You may want to update KERNEL_DIR and/or CC
ifneq ($(KERNELRELEASE),)

obj-m += xdebug.o

else
    
KERNEL_DIR :=$(HOME)/kernel/stblinux-2.6.12-4.0/
CC := mipsel-linux-uclibc-gcc

CFLAGS := -Wall -Werror -O2

.PHONY: module

module:
	$(MAKE) -C $(KERNEL_DIR) M=`pwd` 

clean:
	$(MAKE) -C $(KERNEL_DIR) M=`pwd` $@

endif
