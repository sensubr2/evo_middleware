#@Author - Dipankar Dey

export CC=gcc
export LD=ld
export AR=ar
export AR_RC=ar rc
export STRIP=strip
export CXX=g++
export RANLIB=ranlib
export STRINGS=strings
export M4=m4

all:

print-env:
	-@echo "*********************************************************************"
	-@echo Here are some environment variables that are used in the build:
	-@echo -- PATH=$(PATH)
	-@echo -- Compiler=$(CC)
	-@echo -- CFLAGS=$(CFLAGS)
	-@echo -- LDFLAGS=$(LDFLAGS)
	-@echo -- TARGETCC=$(TARGETCC)
	-@echo -- KERNEL_VER=$(KERNEL_VER)
	-@echo "*********************************************************************"
