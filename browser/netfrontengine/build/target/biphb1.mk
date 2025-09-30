### BharthiPVR 
AR = ar

LIB_DIR=.
OBJ_DIR=.
SRC_DIR=.

Build: ${LIB_DIR}/libnetfrontengine.a

#PLATFORM name should exported by build script 
PLATFORM_ROOT=../../BLD_${PLATFORM}
COMPILER_ROOT=${PLATFORM_ROOT}/platform_cfg/linux/compiler/mips4k_gcc_x86_linux_04/bin

AS = ${COMPILER_ROOT}/mipsel-linux-uclibc-as
CC = ${COMPILER_ROOT}/mipsel-linux-uclibc-gcc
CXX= ${COMPILER_ROOT}/mipsel-linux-uclibc-g++
AR = ${COMPILER_ROOT}/mipsel-linux-uclibc-ar

PLATFORM_FLAGS := -Os -fno-strict-aliasing -Wall -DNeedFunctioPrototypes=1 -Wmissing-prototypes -Wshadow -Wpointer-arith 

DEFS := ${NF_DEF}

INCS := ${INCS} ${NF_INCLUDE_H_FILES}

CFLAGS   := ${CFLAGS} ${PLATFORM_FLAGS} ${DEFS} ${INCS}
CXXFLAGS := ${CXXFLAGS} ${DEFS} ${PLATFORM_FLAGS}
NFENGINE_SRCS := ${NF_SOURCE_C_FILES}

NFENGINE_OBJS := $(addprefix ${OBJ_DIR}, $(addsuffix .o, $(basename ${NFENGINE_SRCS})))
NFENGINE_DEPS := $(addprefix ${OBJ_DIR}, $(addsuffix .deps, $(basename ${NFENGINE_SRCS})))

-include ${NFENGINE_DEPS}

${OBJ_DIR}/%.o : %.c 
	/bin/sh create_dir.sh $@ $<
	$(CC) -MM ${DEFS} ${INCS} -MT $@ $< -o $(addsuffix .deps, $(basename $@))
	$(CC) ${CFLAGS} -c $< -o $@


${LIB_DIR}/libnetfrontengine.a : ${NFENGINE_OBJS} 
	@echo
	@echo "COMPILER_ROOT=${COMPILER_ROOT}"
	@echo
	@echo Linking $@...
	$(AR) -r -c $@  ${NFENGINE_OBJS}

