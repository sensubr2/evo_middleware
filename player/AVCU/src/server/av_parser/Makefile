FFMPEG_PATH:=ffmpeg

GCC=gcc

WARNINGS := -Wall -Wshadow -Wpointer-arith -Wcast-align #-Wextra 
WARNINGS += -Wwrite-strings -Wmissing-prototypes -Wmissing-declarations -Wredundant-decls 
WARNINGS += -Winline -Wno-long-long -Wuninitialized  -Wstrict-prototypes #-Wconversion

CFLAGS  += -g -DAV_LOCAL_BUILD -DSHIM_PARSER_BUILTYPE_DEBUG #-DSHIM_PARSER_EXTENDED_DBG 
LDFLAGS += -L${FFMPEG_PATH}/libavcodec -L${FFMPEG_PATH}/libavformat -L${FFMPEG_PATH}/libswscale  
LDFLAGS += -L${FFMPEG_PATH}/libavutil -L${FFMPEG_PATH}/libavdevice -L${FFMPEG_PATH}/libswresample -L${FFMPEG_PATH}/libavfilter


COMMON_INCLUDES:= -Iinc/ -I${FFMPEG_PATH} -I/usr/include/SDL -I$(FFMPEG_PATH)/libavformat -I$(FFMPEG_PATH)/libavcodec

#include startand library
LDFLAGS += -lSDL -lasound -lm -lz -lpthread 

#ffmpeg libraries
LDFLAGS += -lavdevice -lavfilter -lswscale  -lavformat -lavcodec -lavutil -lswresample
#LDFLAGS += -lswscale -lavdevice -lavformat -lavcodec -lavutil -lswresample -lavfilter

#framework files
AV_SRC := src/av_parser.c
AV_SRC += src/av_parser_priv.c
AV_SRC += src/av_parser_codec.c
AV_SRC += src/ffmpeg_wraper.c

#format parser files
AV_SRC += src/mp4.c
AV_SRC += src/asf.c
AV_SRC += src/matroska.c

#test files
ifeq ($(build_type), ui)
TEST_FILES := test/ffplay.c
TEST_FILES += $(FFMPEG_PATH)/cmdutils.c
TEST_FILES += $(FFMPEG_PATH)/libavutil/audio_fifo.c
PARSER_OUTFILE:=parser_ui.out
PARSER_OUTFILE_FF:=parser_ff_ui.out
else
TEST_FILES := test/main.c
PARSER_OUTFILE:=parser.out
PARSER_OUTFILE_FF:=parser_ff.out
CFLAGS  += -Wall $(WARNINGS) -Werror  -Wunused -Wunused-value -Wunused-variable #-O2
endif	

AV_OBJECTS := $(AV_SRC:.c=.o)
TEST_OBJECTS := $(TEST_FILES:.c=.o)

all: $(PARSER_OUTFILE) $(PARSER_OUTFILE_FF)

$(PARSER_OUTFILE): $(AV_OBJECTS) $(TEST_FILES)
	@echo "creating $(PARSER_OUTFILE)"
	@$(GCC) $(CFLAGS) $(COMMON_INCLUDES) $(AV_OBJECTS) $(TEST_FILES) $(LDFLAGS) -o $(PARSER_OUTFILE)

$(PARSER_OUTFILE_FF): $(TEST_FILES)
	@echo "creating $(PARSER_OUTFILE_FF)"
	@$(GCC) $(CFLAGS) -DFFMPEG_PARSER $(COMMON_INCLUDES) $(TEST_FILES) $(LDFLAGS) -o $(PARSER_OUTFILE_FF)

%.o:%.c
	@echo "compiling $^"
	@$(GCC) $(CFLAGS) -c $^ $(COMMON_INCLUDES) -o $@
	@ctags -a $^ 

clean:
	rm -f $(AV_OBJECTS) $(TEST_OBJECTS) *.out *.es *core* m_* shim_* ff_* ff shim [0-9] 

clean_c: clean
	rm -rf output results
	git clean -f
help:
	@echo "to build command line test app
