
AR = ar

LIB_DIR=.
OBJ_DIR=.
SRC_DIR=.

Build: ${LIB_DIR}/libnetfrontengine.a

CC = "/cygdrive/C/Program Files/Microsoft Visual Studio 9.0/VC/bin/cl"
CXX= "/cygdrive/C/Program Files/Microsoft Visual Studio 9.0/VC/bin/cl"
#AR = "\cygdrive\C\Program Files\Microsoft Visual Studio 9.0\VC\bin\lib"\
#AR = /cygdrive/D/SXTV/FUSIONOS_2/BLD_NDS_INTEL_X86_WIN_STBS_02/platform_cfg/win32/lib
#Make sure to ensure the AR path before building
AR = "/cygdrive/d/SXTV/MHC_BUILD/libs/lib"
#For including the STBS related headers
STBS_INCS= "/cygdrive/D/SXTV/FUSIONOS_2/BLD_NDS_INTEL_X86_WIN_STBS_02/platform_cfg/win32/inc/STBS_Include/v1i12a0"
#CC = cl
#CXX= cl
#AR = lib

PLATFORM_FLAGS := /Od /GR- /QIfist  /nologo -X /W3 /U_WIN32 /UWIN32 /U__WIN32__  /Za /Zm1000 -DPNG_NO_CONVERT_tIME


DEFS := ${NF_DEF}

INCS := ${INCS} ${NF_INCLUDE_H_FILES}

CFLAGS   := ${CFLAGS} ${PLATFORM_FLAGS} ${DEFS} ${INCS} ${STBS_INCS}
CXXFLAGS := ${CXXFLAGS} ${DEFS} ${PLATFORM_FLAGS}
NFENGINE_SRCS := ${NF_SOURCE_C_FILES}



NFENGINE_OBJS := $(addprefix ${OBJ_DIR}, $(addsuffix .obj, $(basename ${NFENGINE_SRCS})))
NFENGINE_DEPS := $(addprefix ${OBJ_DIR}, $(addsuffix .deps, $(basename ${NFENGINE_SRCS})))

-include ${NFENGINE_DEPS}

${OBJ_DIR}/%.obj : %.c
    /bin/sh create_dir.sh $@ $<
    $(CC) ${CFLAGS} -c $< -Fo$@


${LIB_DIR}/libnetfrontengine.a : ${NFENGINE_OBJS}
    @echo
    @echo Linking $@...
    /bin/sh gen_stbs_lib.sh ${LIB_DIR}/libnetfrontengine ${AR} ${NFENGINE_OBJS} 


