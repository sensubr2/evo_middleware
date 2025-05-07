GCC = gcc

INCLIBDEC = ../src/EwDecoder
SRC = ../src
OP = -ansi -pedantic -W -Wall

EXE = ../bin/BaseDecoderFile
OBJS = EwUtil.o EwTextualWrapper.o EwFullTestCodec.o main.o

LIB_DEC = ../../../Libraries/EwBaseDecoder-robust.a

all : $(EXE)

clean :
	rm -f *.o
	rm -f $(EXE)

$(EXE) : $(OBJS)
	$(GCC) -o $@ $(OBJS) $(LIB_DEC)

EwUtil.o : 
	$(GCC) -DLINUX -o $@ -c $(SRC)/EwUtil.c -I$(INCLIBDEC)

EwTextualWrapper.o : 
	$(GCC) -o $@ -c $(SRC)/EwTextualWrapper.c -I$(INCLIBDEC)

EwFullTestCodec.o : 
	$(GCC) -o $@ -c $(SRC)/FullTestCodec.c -I$(INCLIBDEC)

main.o : 
	$(GCC) -o $@ -c $(SRC)/main.c -I$(INCLIBDEC)
