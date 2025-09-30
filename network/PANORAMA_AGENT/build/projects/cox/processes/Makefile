VOB_ROOT=../../../../../../../vobs

PAN_ROOT:=$(VOB_ROOT)/STB_CONNECTIVITY/PANORAMA_AGENT
PROTOCOL:=$(PAN_ROOT)/src/server/gen/rpa/tr-069/protocol
SYS_LIB=$(PAN_ROOT)/build/components/system_libraries

INCS:=./inc 
INCS+=$(PROTOCOL)
INCS+=$(PROTOCOL)/../
INCS+=$(PROTOCOL)/../../
INCS+=$(PROTOCOL)/dslhome
INCS+=$(PROTOCOL)/expat
INCS+=$(PROTOCOL)/util
INCS+=$(PROTOCOL)/include
INCS+=$(PAN_ROOT)/src/server/gen
INCS+=$(PAN_ROOT)/src/server/gen/export
INCS+=$(PAN_ROOT)/src/server/ios
INCS+=$(PAN_ROOT)/src/server/proj/cox/adapter
INCS+=$(PAN_ROOT)/src/server/proj/cox/adapter/mock

 
INCS+=$(SYS_LIB)/diag/inc 
INCS+=$(SYS_LIB)/ipc/inc
INCS+=$(SYS_LIB)/memman/inc
INCS+=$(SYS_LIB)/systemalarm/inc
INCS+=$(SYS_LIB)/systemcommon/inc
INCS+=$(SYS_LIB)/systemconfig/inc
INCS+=$(SYS_LIB)/systemitc/inc
INCS+=$(SYS_LIB)/systemlang/inc
INCS+=$(SYS_LIB)/systemstring/inc
INCS+=$(SYS_LIB)/systemtime/inc
INCS+=$(SYS_LIB)/systemutil/inc
INCS+=$(VOB_ROOT)/FUSIONOS/BLD_NDS_INTEL_X86_NATIVE/platform_cfg/linux/inc

INCLUDES:=$(addprefix -I, $(INCS))

TARGET=ipad

PAN_SERVER:=lib/libpanorama_agent_server.a
LIBS:=$(PAN_SERVER)

OBJC_FLAGS:= -g -x objective-c -fmessage-length=0 -fdiagnostics-print-source-range-info -fdiagnostics-show-category=id -fdiagnostics-parseable-fixits -std=c99 \
-Wno-trigraphs -fpascal-strings -O0 -Wreturn-type -Wparentheses -Wswitch -Wno-unused-parameter -Wunused-variable -Wunused-value -Wno-shorten-64-to-32 \
-gdwarf-2 -fvisibility=hidden -Wno-sign-conversion -mthumb

FWS=Foundation 
FRAMEWORKS=$(addprefix -framework , $(FWS))

ifeq ($(TARGET),ipad)
	TOOLSET_ROOT:=/Developer/Platforms/iPhoneOS.platform/Developer
	CC=$(TOOLSET_ROOT)/usr/bin/llvm-gcc-4.2
	ARCH=armv7
	CFLAGS=-arch armv7 -g -isysroot $(TOOLSET_ROOT)/SDKs/iPhoneOS5.0.sdk -DTARGET=$(TARGET)
	LDFLAGS=-isysroot  $(TOOLSET_ROOT)/SDKs/iPhoneOS5.0.sdk  -L/Developer/Platforms/iPhoneOS.platform/Developer/SDKs/iPhoneOS5.0.sdk/usr/lib -L/Developer/Platforms/iPhoneOS.platform/Developer/SDKs/iPhoneOS5.0.sdk/usr/lib/system -arch armv7 \
			$(FRAMEWORKS)
	SDK_ROOT:=/Developer/Platforms/iPhoneOS.platform/Developer/SDKs/iPhoneOS5.0.sdk
	OBJC_FLAGS+= -arch $(ARCH) -isysroot $(SDK_ROOT)
			
	LIBS+=lib/libcurl.a 
	STANDARD_LIB=-lz -lobjc  
	3RDPARTY:=inc/curl lib/libcurl.a
	OBJC_CC:=/Developer/Platforms/iPhoneOS.platform/Developer/usr/bin/clang 
endif 	

ifeq ($(TARGET),ipad_sim)
	TOOLSET_ROOT:=/Developer/Platforms/iPhoneSimulator.platform/Developer
	CC=$(TOOLSET_ROOT)/usr/bin/llvm-gcc-4.2
	AR=$(TOOLSET_ROOT)/usr/bin/ar
	ARFLAGS=rvu
	CFLAGS=-g -arch i386 -isysroot $(TOOLSET_ROOT)/SDKs/iPhoneSimulator5.0.sdk -D__IPHONE_OS_VERSION_MIN_REQUIRED=30200 -gdwarf-2 -DTARGET=$(TARGET)
	LDFLAGS=-arch i386 $(FRAMEWORKS)
	SDK_ROOT:=/Developer/Platforms/iPhoneOS.platform/Developer/SDKs/iPhoneOS5.0.sdk
	STANDARD_LIB=-lz
	LIBS+=lib/libcurl.a 
	3RDPARTY:=inc/curl lib/libcurl.a
endif 	

ifeq ($(TARGET),darwin)
	ARCH=i386
	CFLAGS=-g -arch i386 -DTARGET=$(TARGET) 
	LDFLAGS=-arch i386 $(FRAMEWORKS)
	OBJC_FLAGS+= -arch $(ARCH) -I/usr/include
	STANDARD_LIB=-lcurl -lz
	SDK_ROOT=
	OBJC_CC=clang
endif 	

#OBJS=src/main.o src/pan_cox.o  src/c2shell.o 
OBJS=src/main_objc.o src/c2shell.o 
#PANMW_LIB=lib/libpanmw.a
PANMW_OBJS=src/c2shell.o src/pan_cox.o
OBJC_OBJS=src/main.o src/panmw.o

%.o:%.m
	$(OBJC_CC) $(OBJC_FLAGS) $(INCLUDES) -c $< -o $@

%.o:%.c
	$(CC) $(CFLAGS) $(INCLUDES)  -c $< -o $@

all:pan_test 

dependencies: $(3RDPARTY) $(PAN_SERVER)

$(3RDPARTY):$(VOB_ROOT)/STB_CONNECTIVITY/PANORAMA_AGENT/build/components/3rdParty/filesystem/platforms/apple/$(TARGET)/include/curl $(VOB_ROOT)/STB_CONNECTIVITY/PANORAMA_AGENT/build/components/3rdParty/filesystem/platforms/apple/$(TARGET)/lib/libcurl.a
	@if [ ! -d inc ]; then \
		mkdir inc; \
	fi
	@if [ ! -d lib ]; then \
		mkdir lib; \
	fi
	cp -rf $(VOB_ROOT)/STB_CONNECTIVITY/PANORAMA_AGENT/build/components/3rdParty/filesystem/platforms/apple/$(TARGET)/include/curl inc/curl
	cp -f  $(VOB_ROOT)/STB_CONNECTIVITY/PANORAMA_AGENT/build/components/3rdParty/filesystem/platforms/apple/$(TARGET)/lib/libcurl.a lib/libcurl.a

$(PAN_SERVER):$(VOB_ROOT)/STB_CONNECTIVITY/PANORAMA_AGENT/build/lib/$(TARGET)/libpanorama_agent_server.a
	@if [ ! -d lib ]; then \
		mkdir lib; \
	fi
	cp -f $< $@

pan_test:dependencies $(OBJS) $(LIBS) panmwlib 
	$(CC) $(OBJS) $(LIBS) $(LDFLAGS) $(STANDARD_LIB) -o $@

pan_obj_test: $(OBJS) $(OBJC_OBJS) $(LIBS) panmwlib 
	$(CC) $(OBJS) $(OBJC_OBJS) $(LIBS) $(LDFLAGS) $(STANDARD_LIB) -o $@

panmwlib:$(PANMW_LIB)

$(PANMW_LIB):$(PANMW_OBJS)
			 $(AR) $(ARFLAGS) $@ $(PANMW_OBJS)

clean:
	rm -f src/*.o pan_test libpanmw.a lib/*.a
