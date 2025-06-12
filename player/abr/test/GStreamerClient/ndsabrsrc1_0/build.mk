BUILD_OPTS ?= ../../../build/build.opts
include $(BUILD_OPTS)
OBJ_DIR ?= .

ABR_FLAGS="-g $(CFLAG_BUILD_OPTS) -I$(CURDIR)/../../../inc -I$(LIBS_OBJ_DIR)/cryptopp/include/cryptopp"

all: Makefile
	echo "OBJ_DIR was $(OBJ_DIR)"
	make -f ./Makefile $(MAKECMDGOALS)
	-ln -s '$(CURDIR)/src/.libs/libndsabrsrc.so' '$(CURDIR)/../../../buildroot/player_opts/test/GStreamerClient/ndsabrsrc1_0/libndsabrsrc.so'

mostlyclean clean:
ifeq ($(wildcard Makefile),)
else
	make distclean
endif

Makefile: configure
	./configure LD_LIBRARY_PATH=$(OBJ_DIR)/.. CFLAGS=$(ABR_FLAGS) CXXFLAGS=$(ABR_FLAGS) LIBS="-labr -lcryptopp -lstdc++" LDFLAGS="-L$(OBJ_DIR)/.. -L$(LIBS_OBJ_DIR)/cryptopp/lib/"

configure:
	autoreconf --install


