BUILD_OPTS ?= ../../../build/build.opts
include $(BUILD_OPTS)
OBJ_DIR ?= .

all: Makefile
	echo "OBJ_DIR was $(OBJ_DIR)"
	make -f ./Makefile $(MAKECMDGOALS)
	-ln -s '$(CURDIR)/src/.libs/libndsabrsrc.so' '$(CURDIR)/../../../buildroot/player_opts/test/GStreamerClient/ndsabrsrc0_10/libndsabrsrc.so'

mostlyclean clean:
ifeq ($(wildcard Makefile),)
else
	make distclean
endif

Makefile: configure
	./configure LD_LIBRARY_PATH=$(OBJ_DIR)/.. CFLAGS="-g $(CFLAG_BUILD_OPTS) -I$(CURDIR)/../../../inc" LIBS="-labr -lstdc++" LDFLAGS="-L$(OBJ_DIR)/.."

configure:
	autoreconf --install
