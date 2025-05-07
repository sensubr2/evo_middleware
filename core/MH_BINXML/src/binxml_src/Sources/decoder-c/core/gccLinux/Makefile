GCC = gcc
AR = ar
RANLIB = ranlib

INC = -I../src
SRCI = ../src
OP = -ansi -pedantic -W -Wall


LIBIM = ../../../../Libraries/EwBaseDecoder.a
IMGOBJS = EwBitstream.o EwCodecDecoderInitBuffer.o EwCodecFactory.o EwDecoderControl.o EwDecoderMemoryManager.o EwDecoderStack.o EwFCElement.o EwForwardCompatibility.o EwInterfaceFunctions.o EwParse.o EwParseParts.o EwVirtualMachine.o EwVMExtra.o EwVMTools.o


all: $(LIBIM)

clean: 
	rm -f *.o
	rm -f $(LIBIM)

$(LIBIM) : $(IMGOBJS)
	rm -f $(LIBIM)
	$(AR) rc $(LIBIM) $(IMGOBJS)
	$(RANLIB) $(LIBIM)


EwBitstream.o :
	$(GCC) -o $@ -c $(OP) $(SRCI)/EwBitstream.c $(INC)

EwCodecDecoderInitBuffer.o :
	$(GCC) -o $@ -c $(OP) $(SRCI)/EwCodecDecoderInitBuffer.c $(INC)

EwCodecFactory.o :
	$(GCC) -o $@ -c $(OP) $(SRCI)/EwCodecFactory.c $(INC)

EwDecoderControl.o :
	$(GCC) -o $@ -c $(OP) $(SRCI)/EwDecoderControl.c $(INC)

EwDecoderMemoryManager.o :
	$(GCC) -o $@ -c $(OP) $(SRCI)/EwDecoderMemoryManager.c $(INC)

EwDecoderStack.o :
	$(GCC) -o $@ -c $(OP) $(SRCI)/EwDecoderStack.c $(INC)

EwFCElement.o :
	$(GCC) -o $@ -c $(OP) $(SRCI)/EwFCElement.c $(INC)

EwForwardCompatibility.o :
	$(GCC) -o $@ -c $(OP) $(SRCI)/EwForwardCompatibility.c $(INC)

EwInterfaceFunctions.o :
	$(GCC) -o $@ -c $(OP) $(SRCI)/EwInterfaceFunctions.c $(INC)

EwParse.o :
	$(GCC) -o $@ -c $(OP) $(SRCI)/EwParse.c $(INC)

EwParseParts.o :
	$(GCC) -o $@ -c $(OP) $(SRCI)/EwParseParts.c $(INC)

EwVirtualMachine.o :
	$(GCC) -o $@ -c $(OP) $(SRCI)/EwVirtualMachine.c $(INC)

EwVMExtra.o :
	$(GCC) -o $@ -c $(OP) $(SRCI)/EwVMExtra.c $(INC)

EwVMTools.o :
	$(GCC) -o $@ -c $(OP) $(SRCI)/EwVMTools.c $(INC)
