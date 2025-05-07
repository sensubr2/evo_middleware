# sample makefile.

GCC = gcc
AR = ar rc 
RANLIB = ranlib

RM = /bin/rm -f
MKDIR = /bin/mkdir --parents

INCLUDES = -I../src -I../src/h -I../src/external
SRC = ../src
OP = -D __ROBUSTNESS__ -W -Wall

OUTDIR = ../../../Libraries
TARGET = $(OUTDIR)/EwBaseDecoder-robust.a

OBJIMPL = EwAnyOffsetResolver.o EwBitstreamRobust.o EwBytecodeFunctionDecoder.o \
		EwCodecFactory.o EwCodecsBinary.o \
 		EwCodecUTF8.o EwContainerDecoder.o EwContextDVB.o \
 		EwCustomisationManagerNDS.o \
 		EwDecoderPayloadListenerFilterFC.o \
 		EwDecoderPayloadListenerFilterSkip.o EwDecoderStack.o \
 		EwFCElement.o EwForwardCompatibility.o \
 		EwInterfaceFunctions.o \
 		EwOffsetResolver.o EwOpcodesImplementation.o EwPBDRobustImpl.o EwPrefixMapper.o \
 		EwVMExtra.o EwVMToolsRobust.o EwPathDecoder.o \
 		EwDecoderInitClassicDecoder.o EwDecoderInitCodecInterpreterWithFactory.o \
 		EwExecuteTypeIDWithCodecFactory.o EwGlobalChoicePathDecoder.o \
 		EwNDSBuiltinCodecFactory.o EwNDSPayloadDecoder.o \
 		EwOSAL_memory.o EwOSAL_file.o EwOSAL_string.o \
 		EwNDSFUDecoder.o EwVMExtra.o EwVMToolsRobust.o EwBuiltinCodecFactory.o \
 		EwPayloadListenerFilter.o
 		
OBJS = $(OBJIMPL)

#WORKOBJS = $(addprefix workdir/, $(OBJS))
WORKOBJS = $(OBJS)

CFLAGS=

#LIBS = ../../in/lib/includelib.a

$(TARGET) : init $(WORKOBJS) $(LIBS)
	$(AR) $@ $(addprefix workdir/, $(WORKOBJS)) $(LIBS)
	-@ ($(RANLIB) $@ || true) >/dev/null 2>&1

clean :
	$(RM) workdir/*.o
	$(RM) $(TARGET)

init:
	$(MKDIR) workdir
	$(MKDIR) $(OUTDIR)

%.o: 
	$(GCC) -c $(OP) $(INCLUDES) $(CFLAGS) -o workdir/$@ $(addprefix $(SRC)/, $(patsubst %.o, %.c, $@))


# DO NOT DELETE THIS LINE -- make depend depends on it.
