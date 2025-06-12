BUILD_OPTS ?= ../../build/build.opts
include $(BUILD_OPTS)
include ../../src/depends.mk

OBJ_DIR ?= .

CFLAGS=-Wall -Werror -c -g -DIS_$(ENDIAN)_ENDIAN $(LOCAL_PLATFORM_CPP_FLAGS) $(CFLAG_BUILD_OPTS)

# There is an assumption that the objects have already been built and this makefile just needs to create the shared library

OBJS=$(OBJ_DIR)/../../src/*.o $(OBJ_DIR)/../HttpClient/src/*.o

INCLUDE_PATHS= \
	../../inc \
	../../src/inc \
	../Mocks/Vgcdrm

INCLUDES = $(patsubst %, -I%, $(INCLUDE_PATHS))

LDFLAGS=-L../../src -L../HttpClient/src

# absolute paths
ifneq (,$(LIBS_OBJ_DIR))
CURL_LINK_OPTS:=$(shell $(LIBS_OBJ_DIR)/curl/bin/curl-config --static-libs)
CURL_LINKAGE = $(CURL_LINK_OPTS)
else
CURL_LINKAGE = -lcurl
endif

all: Build_GstApplication

$(OBJ_DIR)/libabr.so: $(OBJ_DIR)/../Mocks/Vgcdrm/libvgcdrm_mock.a $(OBJS)
	$(CXX) -o $(OBJ_DIR)/libabr.so -shared $(OBJS) -lpthread $(CURL_LINKAGE) $(CFLAG_LD_OPTS)

Build_ndsabrsrc1_0: $(OBJ_DIR)/libabr.so
	@mkdir -p $(OBJ_DIR)/ndsabrsrc1_0
	make -C ndsabrsrc1_0 --makefile=build.mk OBJ_DIR=$(OBJ_DIR)/ndsabrsrc1_0 LIBS_OBJ_DIR=$(LIBS_OBJ_DIR) BUILD_OPTS=$(BUILD_OPTS)

Build_ndsabrsrc0_10: $(OBJ_DIR)/libabr.so
	@mkdir -p $(OBJ_DIR)/ndsabrsrc0_10
	make -C ndsabrsrc0_10 --makefile=build.mk OBJ_DIR=$(OBJ_DIR)/ndsabrsrc0_10 LIBS_OBJ_DIR=$(LIBS_OBJ_DIR) BUILD_OPTS=$(BUILD_OPTS)

Build_GstApplication: Build_ndsabrsrc1_0
	@mkdir -p $(OBJ_DIR)/GstApplication
	make -C GstApplication --makefile=build.mk OBJ_DIR=$(OBJ_DIR)/GstApplication LIBS_OBJ_DIR=$(LIBS_OBJ_DIR) BUILD_OPTS=$(BUILD_OPTS)

mostlyclean:
	-rm -f $(OBJ_DIR)/libabr.so
	make -C ndsabrsrc1_0 --makefile=build.mk OBJ_DIR=$(OBJ_DIR)/ndsabrsrc1_0 LIBS_OBJ_DIR=$(LIBS_OBJ_DIR) BUILD_OPTS=$(BUILD_OPTS) clean
	make -C GstApplication --makefile=build.mk OBJ_DIR=$(OBJ_DIR)/GstApplication LIBS_OBJ_DIR=$(LIBS_OBJ_DIR) BUILD_OPTS=$(BUILD_OPTS) clean

clean: mostlyclean

.PHONY: clean mostlyclean Build_GstApplication Build_ndsabrsrc1_0

