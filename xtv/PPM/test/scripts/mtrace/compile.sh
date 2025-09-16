#!/bin/bash

rm -f evo_mtrace.so

#check if any argument is provided
if [ $# -eq 0 ]; then
	#default
    CHIPSET="x86-64"
else
	CHIPSET=$1
fi

if [ $CHIPSET == "mips" ]; then
	CC=/vobs/MOROS/BLD_CISCO_BCM_MIPS4K_LNUX_MEGACABLE_01/platform_cfg/linux/compiler/brcm_gcc_x86_linux_01/bin/mipsel-linux-uclibc-gcc
else
    CC=gcc
fi


CFLAGS+="-O0 "
CFLAGS+="-g "
CFLAGS+="-fasynchronous-unwind-tables "
CFLAGS+="-Wall "

echo "$CC $CFLAGS -fPIC -shared -o evo_mtrace.so  evo_mtrace.c  -ldl"
$CC $CFLAGS -fPIC -shared -o evo_mtrace.so  evo_mtrace.c  -ldl

file evo_mtrace.so

