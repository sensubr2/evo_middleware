#@Author - Dipankar Dey
# Makefile - fd

#CFLAGS+= -m32 -g -DCLASS_LOADING -I ..//zlib -I ..//
CFLAGS+= -m32 -DCLASS_LOADING -I ..//zlib -I ..//
AR=ar
ARFLAGS=rus
CXXFLAGS=$(CFLAGS)
TARGET=../fd.a

.PHONY: all
all: $(TARGET)

fdcon.o: ./fdcon.c
	$(CC) $(CXXFLAGS) -o ./fdcon.o -c ./fdcon.c

dump.o: ./dump.c
	$(CC) $(CXXFLAGS) -o ./dump.o -c ./dump.c

load.o: ./load.c
	$(CC) $(CXXFLAGS) -o ./load.o -c ./load.c

prune.o: ./prune.c
	$(CC) $(CXXFLAGS) -o ./prune.o -c ./prune.c

swap.o: ./swap.c
	$(CC) $(CXXFLAGS) -o ./swap.o -c ./swap.c

reheat.o: ./reheat.cpp
	$(CXX) $(CXXFLAGS) -o ./reheat.o -c ./reheat.cpp

SOURCE_FILES= \
	./fdcon.c \
	./dump.c \
	./load.c \
	./prune.c \
	./swap.c \
	./reheat.cpp

HEADER_FILES= \
	./bcverif.h \
	./errs.h \
	./fdcon.h \
	./fddump.h \
	./load.h \
	./ops.h \
	./prune.h \
	./reheat.h

PROJ_FILES= \
	./fd.mk

SRCS=$(SOURCE_FILES) $(HEADER_FILES) $(PROJ_FILES) 

OBJS=fdcon.o dump.o load.o prune.o swap.o reheat.o

$(TARGET): $(OBJS)
	$(AR) $(ARFLAGS) $@ $(OBJS)


