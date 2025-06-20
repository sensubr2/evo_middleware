#@Author - Dipankar Dey
# Makefile - fdcon 

#include ./Makefile.inc
include Makefile.inc

.PHONY: all
all: \
 	fd \
 	zlib \
 	fdcon12

.PHONY: fd
fd: 
	-cd fd && $(MAKE) -f fd.mk

.PHONY: zlib
zlib: 
	-cd zlib && $(MAKE) -f zlib.mk

.PHONY: fdcon12
fdcon12:
	g++ -m32 -g  -o  fdcon12.lnx fd.a zlib.a
clean:
	find ./ -name '*.o' | xargs rm -rf
	find ./ -name '*.a' | xargs rm -rf
	rm fdcon12.lnx
	