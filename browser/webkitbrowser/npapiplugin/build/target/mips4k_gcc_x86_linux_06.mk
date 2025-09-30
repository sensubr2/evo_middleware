
AR = ar

LIB_DIR=.
OBJ_DIR=.
SRC_DIR=.

Build: ${LIB_DIR}/libndsplugin.so

CC = /vobs/SYSTEM_BIN_2/mips4k_gcc_x86_linux_06/bin/mipsel-linux-uclibc-gcc
CXX= /vobs/SYSTEM_BIN_2/mips4k_gcc_x86_linux_06/bin/mipsel-linux-uclibc-g++
LD = /vobs/SYSTEM_BIN_2/mips4k_gcc_x86_linux_06/bin/mipsel-linux-uclibc-ld

PLATFORM_FLAGS := -g -DUNIX -DXP_UNIX
#PLATFORM_FLAGS := -O0 -fno-builtin -DNeedFunctioPrototypes=1 -Wmissing-prototypes -Wshadow -Wpointer-arith -Wstrict-prototypes -Wmissing-declarations

DEFS := ${NF_DEF}

INCS := ${INCS} ${NF_INCLUDE_H_FILES}

CFLAGS   := ${CFLAGS} ${PLATFORM_FLAGS} ${INCS} -fpic 
CXXFLAGS := ${CXXFLAGS} ${PLATFORM_FLAGS} ${INCS} -fpic 
NFENGINE_SRCS := ${NF_SOURCE_C_FILES}

NFENGINE_OBJS := $(addprefix ${OBJ_DIR}, $(addsuffix .o, $(basename ${NFENGINE_SRCS})))
NFENGINE_DEPS := $(addprefix ${OBJ_DIR}, $(addsuffix .deps, $(basename ${NFENGINE_SRCS})))

${OBJ_DIR}/%.o : %.cpp
	/bin/sh create_dir.sh $@ $<
	$(CXX) ${CXXFLAGS} -c $< -o $@

${OBJ_DIR}/%.o : %.c
	/bin/sh create_dir.sh $@ $<
	$(CC) ${CXXFLAGS} -c $< -o $@
		
${LIB_DIR}/libndsplugin.so : ${NFENGINE_OBJS}
	@echo
	@echo Linking $@...
	$(CC) -shared -o $@  ${NFENGINE_OBJS} $(LIBVCR)


