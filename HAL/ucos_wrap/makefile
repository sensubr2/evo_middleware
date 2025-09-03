#
# Name of the top library
#
LIB_TARGET_NAME = ucos_wrap
platform:=mipsel-uclinux-gcc
#platform:=win32
NDS_BUILD_ROOT:=./Lib


SOURCES = ucos_ver.c\
	  ucos_opt.c \
	  posixsockcb.c \
	  mipscall.s


include ./make.rules.$(platform)

