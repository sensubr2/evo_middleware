#This makefile is used only in the test application
#which runs in isolation from UMS code

OBJS:=scp.tab.o scp_lex.o scp_priv.o scp_util.o cds_scp.o scp_test.o

APP_TYPE:=SCP_TEST
IDIR:=../inc
DEPS:=$(patsubst %.o,%.d,$(OBJS))

DEP_FLAGS:=-MMD -MP -MG -fpch-deps -MM

CC:=gcc

GENERATE_CODE:=true

# -Werror
CPPFLAGS:=-Wall -pedantic
CPPFLAGS+=$(DEP_FLAGS)
CPPFLAGS+=-I$(IDIR)
CPPFLAGS+=-D$(APP_TYPE)

.PHONY: all clean

all: scp_test

clean:
    rm -rf scp.tab.c scp.tab.h scp_lex.c scp_lex.h \
           $(OBJS) scp_test

-include $(DEPS)

ifeq ($(GENERATE_CODE), true)
scp_lex.c scp_lex.h: scp.l
    flex -d --noline $<

scp.tab.c scp.tab.h: scp.y
    bison -t -d $<
endif

scp.tab.o: scp_lex.h

scp_test: $(OBJS)
    gcc $(CFLAGS) -o $@ $^
