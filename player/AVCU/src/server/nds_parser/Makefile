GCC=gcc
APPNAME=parser

#enable individual parsers
CONFIG_ASF:=Y
CONFIG_MP4:=Y
CONFIG_FLV:=Y
CONFIG_MATROSKA:=Y

#path to ffmpeg
FFMPEG_PATH:=ffmpeg

#common gcc flags used
CFLAGS += -Wall -Werror  -Wunused -g -Wshadow -Wunused-value -Wunused-variable 

#build with error msg only
CFLAGS += -DSHIM_PARSER_BUILTYPE_DEBUG  

#framework source files.
SOURCES +=      src/ffmpeg_wrap.c \
				src/shim_parser_priv.c \
				src/shim_parser.c \
				src/parser_debug.c


ifeq ($(CONFIG_ASF), Y)
CFLAGS  += -DASF_PARSER 

#this macro should not be defined on the STB. When this macro is undefined it copies the whole
#wave format structure to extradata. When Defined copies only a part of it.
CFLAGS  += -DASF_WAVE_FORMATEX_NOT_USED	

#this adds the struct_b and avg_time_per_frame to the extra data for WMV codec
#CFLAGS  += -DWORKAROUND_FOR_CQ1069126
SOURCES += src/shim_asf_demux.c
endif

ifeq ($(CONFIG_MATROSKA), Y)
CFLAGS  += 		-DMATROSKA_PARSER
SOURCES +=      src/shim_matroska_demux.c
endif

ifeq ($(CONFIG_FLV), Y)
CFLAGS  += 		-DFLV_PARSER
SOURCES +=      src/shim_flv_demux.c
endif

ifeq ($(CONFIG_MP4), Y)
CFLAGS  += 		-DMP4_PARSER
SOURCES +=      src/shim_mp4_demux.c
endif

#PWD=$(shell pwd)
#SOURCES := $(addprefix $(PWD)/, $(SOURCES))

SOURCES := $(addprefix $(shell pwd)/, $(SOURCES))
OBJECTS := $(SOURCES:.c=.o)

COMMON_INCLUDES:= -I inc/ -I ${FFMPEG_PATH}

LDFLAGS += -L${FFMPEG_PATH}/libavcodec -L${FFMPEG_PATH}/libavformat -L${FFMPEG_PATH}/libswscale 
LDFLAGS += -L${FFMPEG_PATH}/libavutil -L${FFMPEG_PATH}/libavdevice -lavdevice -lm -lavformat  -lavcodec -lavutil  
LDFLAGS += -lm -L. -lz -lpthread -lasound -lswscale

#ENABLE THE FOLLOWING WHEN THE CORRESPONDING LIBRARIES ARE ENABLED...only for testing on HOST.
#Otherwise these should not be enabled for compiling for board.
#LDFLAGS+=-lfaac -lxvidcore -lmp3lame -ltheoraenc -ltheoradec -lvorbisenc -lx264 #-L libs/ -lefence

DEPENDENT_LIB:= $(FFMPEG_PATH)/libavcodec/libavcodec.a $(FFMPEG_PATH)/libavformat/libavformat.a

.PHONY: all clean test_app test_ui

all: test_app
	@echo "Done"

$(APPNAME)_test_shim: $(OBJECTS) test/main.c $(DEPENDENT_LIB)
	@echo "Building shim_app"		
	@$(GCC) $(CFLAGS) $(COMMON_INCLUDES) -DPARSER test/main.c  -o $(APPNAME)_test_shim $(LDFLAGS) -lavcodec -lavformat $(OBJECTS)

$(APPNAME)_test_ff: test/main.c $(DEPENDENT_LIB)
	@echo "Building ff_app"
	@$(GCC) $(CFLAGS) $(COMMON_INCLUDES) test/main.c  -o $(APPNAME)_test_ff $(LDFLAGS) -lavcodec -lavformat 

$(APPNAME)_ui_test_shim: $(OBJECTS) test/ffplay.c $(DEPENDENT_LIB)
	@echo "Building shim_app ui"
	@$(GCC) $(COMMON_INCLUDES) -DPARSER test/ffplay.c test/cmdutils.c -o $(APPNAME)_ui_test_shim $(LDFLAGS) -lavcodec -lavformat -lSDL -L/usr/lib -I/usr/include/SDL -D_GNU_SOURCE=1 -D_REENTRANT  $(OBJECTS)

$(APPNAME)_ui_test_ff: test/ffplay.c  $(DEPENDENT_LIB)
	@echo "Building ff_app_ui"
	@$(GCC) $(COMMON_INCLUDES) test/ffplay.c  test/cmdutils.c -o $(APPNAME)_ui_test_ff $(LDFLAGS) -lavcodec -lavformat -lSDL -L/usr/lib -I/usr/include/SDL -D_GNU_SOURCE=1 -D_REENTRANT 

test_app: $(APPNAME)_test_shim $(APPNAME)_test_ff
test_ui: $(APPNAME)_ui_test_shim $(APPNAME)_ui_test_ff

%.o:%.c
	@$(GCC) $(CFLAGS) -c $^ $(COMMON_INCLUDES) -o $@

clean:
	@rm -rf $(APPNAME)_test_* output $(APPNAME)_ui_test_* $(OBJECTS)
	@rm -rf shim ff [0-9] results* output* *core* massif*

