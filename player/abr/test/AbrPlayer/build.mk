BUILD_OPTS ?= ../../build/build.opts
include $(BUILD_OPTS)
include ../../src/depends.mk

OBJ_DIR ?= .

CFLAGS=-Wall -Werror -c -g -DIS_$(ENDIAN)_ENDIAN -DCURL_STATICLIB $(LOCAL_PLATFORM_CPP_FLAGS) $(CFLAG_BUILD_OPTS)

# There is an assumption that the objects have already been built and this makefile just needs to create the shared library

OBJS=$(OBJ_DIR)/../../src/*.o $(OBJ_DIR)/../HttpClient/src/*.o $(OBJ_DIR)/../Mocks/Vgcdrm/vgcdrm_mock.o

INCLUDE_PATHS= \
	../../inc \
	../../src/inc \
	../Mocks/Vgcdrm

INCLUDES = $(patsubst %, -I%, $(INCLUDE_PATHS))

LDFLAGS=-L../../src -L../HttpClient/src

all: $(OBJ_DIR)/libabr.so $(OBJ_DIR)/abr.py

$(OBJ_DIR)/libabr.so: $(OBJ_DIR)/../Mocks/Vgcdrm/libvgcdrm_mock.a $(OBJS)
	$(CXX) -o $(OBJ_DIR)/libabr.so -shared $(OBJS) -lpthread $(CURL_LINKAGE) -lcurl $(CFLAG_LD_OPTS)

$(OBJ_DIR)/abr.py:
	echo "Generating abr.py"
	ctypesgen.py -o $(OBJ_DIR)/abr.py -l $(OBJ_DIR)/libabr.so --cpp '$(CC) -E $(CFLAGS)'  ../../inc/ABR.h
	# manual fragile hack to bypass ABI checks
	echo "\nif hasattr(_libs['$(OBJ_DIR)/libabr.so'], 'AbrInternalCreateSessionNoAbiChecks'):\n    AbrCreateSession = _libs['$(OBJ_DIR)/libabr.so'].AbrInternalCreateSessionNoAbiChecks\n    AbrCreateSession.argtypes = [ABR_CALLBACKS, ABR_SESSION_CONFIG]\n    AbrCreateSession.restype = ABR_SESSION\n"  >> $(OBJ_DIR)/abr.py
	-ln -s $(OBJ_DIR)/abr.py abr/abr.py

mostlyclean:
	-rm -f $(OBJ_DIR)/libabr.so $(OBJ_DIR)/abr.py abr/abr.py

clean: mostlyclean

.PHONY: clean mostlyclean

