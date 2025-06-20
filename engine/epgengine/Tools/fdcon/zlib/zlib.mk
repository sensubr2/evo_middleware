#@Author - Dipankar Dey
# Makefile - zlib

CFLAGS+= -m32  -DCLASS_LOADING -I ..//fd -I ..//
AR=ar
ARFLAGS=rus
CXXFLAGS=$(CFLAGS)
TARGET=../zlib.a

.PHONY: all
all: $(TARGET)

adler32.o: ./adler32.c
	$(CC) $(CXXFLAGS) -o ./adler32.o -c ./adler32.c

gzio.o: ./gzio.c
	$(CC) $(CXXFLAGS) -o ./gzio.o -c ./gzio.c

inflate.o: ./inflate.c
	$(CC) $(CXXFLAGS) -o ./inflate.o -c ./inflate.c

trees.o: ./trees.c
	$(CC) $(CXXFLAGS) -o ./trees.o -c ./trees.c

compress.o: ./compress.c
	$(CC) $(CXXFLAGS) -o ./compress.o -c ./compress.c

infblock.o: ./infblock.c
	$(CC) $(CXXFLAGS) -o ./infblock.o -c ./infblock.c

inftrees.o: ./inftrees.c
	$(CC) $(CXXFLAGS) -o ./inftrees.o -c ./inftrees.c

uncompr.o: ./uncompr.c
	$(CC) $(CXXFLAGS) -o ./uncompr.o -c ./uncompr.c

crc32.o: ./crc32.c
	$(CC) $(CXXFLAGS) -o ./crc32.o -c ./crc32.c

infcodes.o: ./infcodes.c
	$(CC) $(CXXFLAGS) -o ./infcodes.o -c ./infcodes.c

infutil.o: ./infutil.c
	$(CC) $(CXXFLAGS) -o ./infutil.o -c ./infutil.c

unzip.o: ./unzip.c
	$(CC) $(CXXFLAGS) -o ./unzip.o -c ./unzip.c

deflate.o: ./deflate.c
	$(CC) $(CXXFLAGS) -o ./deflate.o -c ./deflate.c

inffast.o: ./inffast.c
	$(CC) $(CXXFLAGS) -o ./inffast.o -c ./inffast.c

minigzip.o: ./minigzip.c
	$(CC) $(CXXFLAGS) -o ./minigzip.o -c ./minigzip.c

zutil.o: ./zutil.c
	$(CC) $(CXXFLAGS) -o ./zutil.o -c ./zutil.c

SOURCE_FILES= \
	./adler32.c  \
	./deflate.c  \
	./infcodes.c \
	./inftrees.c \
	./trees.c    \
	./zutil.c    \
	./compress.c \
	./gzio.c     \
	./inffast.c  \
	./infutil.c  \
	./uncompr.c  \
	./crc32.c    \
	./infblock.c \
	./inflate.c  \
	./minigzip.c \
	./unzip.c

HEADER_FILES= \
	./deflate.h  \
	./infcodes.h \
	./inffixed.h \
	./infutil.h  \
	./unzip.h    \
	./zlib.h     \
	./infblock.h \
	./inffast.h  \
	./inftrees.h \
	./trees.h    \
	./zconf.h    \
	./zutil.h

PROJ_FILES= \
	./zlib.mk

SRCS=$(SOURCE_FILES) $(HEADER_FILES) $(PROJ_FILES) 

OBJS=adler32.o compress.o crc32.o deflate.o gzio.o infblock.o infcodes.o inffast.o inflate.o inftrees.o infutil.o trees.o uncompr.o unzip.o zutil.o

$(TARGET): $(OBJS)
	$(AR) $(ARFLAGS) $@ $(OBJS)


