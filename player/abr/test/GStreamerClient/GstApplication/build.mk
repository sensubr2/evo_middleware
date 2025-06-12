BUILD_OPTS ?= ../../../build/build.opts
include $(BUILD_OPTS)
OBJ_DIR ?= $(shell pwd)

CFLAGS= -Wall -g -labr
LDFLAGS= -L$(OBJ_DIR)/../../../src/
pkg_packages= gstreamer-1.0
PKG_CFLAGS := $(shell pkg-config --cflags $(pkg_packages))
PKG_LDFLAGS := $(shell pkg-config --libs $(pkg_packages))

SRCS= \
	NdsAbrPlayer.cpp


OBJS = $(patsubst %.cpp, $(OBJ_DIR)/%.o, $(SRCS))


$(OBJ_DIR)/NdsAbrPlayer: $(OBJS) 
	$(CXX) -o $@ $(OBJS) $(CFLAGS) $(LDFLAGS) $(PKG_CFLAGS) $(PKG_LDFLAGS)

mostlyclean:
	-rm -f $(OBJS) $(OBJ_DIR)/NdsAbrPlayer

clean: mostlyclean

$(OBJ_DIR)/%.o: %.cpp
	$(CXX) $(CFLAGS) $(LDFLAGS) $(PKG_CFLAGS) $(PKG_LDFLAGS) -c $< -o $@	
