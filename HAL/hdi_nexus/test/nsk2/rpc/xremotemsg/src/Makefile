CC=mipsel-linux-gcc
TOOLCHAININC="-I/projects/stbtc/uclibc-crosstools_linux-2.6.12.0_gcc-3.4.2_uclibc-20050502-20050915/mipsel-linux-uclibc/include"
CFLAGS=-g -I../inc \
	$(TOOLCHAININC)
LDFLAGS=
SRCS=XCom.c XComRcv.c XComSend.c XRemoteMsg.c
SVROBJS=$(SRCS:.c=.o)

%.o: %.c
	$(CC) -c $< -o $@ $(CFLAGS)

xcom: $(SVROBJS)
	$(CC) -o $@ $(SVROBJS) $(LDFLAGS)
