#!/bin/sh

MEM_ANALYZER="NO"
TIMING_ANALYZER="NO"
PLATFORM_TYPE="linux"
STATIC_LINK="NO"
HTTP_LIB="fusion"
ASF_PARSER="nds"

PARAMS="--disable-ffprobe           
        --disable-ffplay           	
        --disable-ffmpeg           	
        --disable-ffserver         	
        --disable-rdft           	
        --disable-vaapi          	
        --disable-vdpau          	
        --disable-dxva2				
        --disable-avfilter          
        --disable-avdevice          
        --disable-swscale           
        --disable-swscale-alpha     
        --disable-fastdiv           
        --disable-aandct           	
        --disable-dct              	
        --disable-fft              	
        --disable-lpc             	
        --disable-mdct            	
        --disable-encoders			
        --disable-decoders			
        --disable-hwaccels			
        --disable-muxers			
        --disable-bsfs				
        --disable-protocols			
        --enable-protocol=file		
        --disable-devices			
        --disable-parsers			
        --disable-golomb			
        --disable-filters			
        --disable-pthreads			
        --disable-asm				
        --disable-muxers			
		--disable-demuxers			
		--enable-demuxer=srt
        --enable-demuxer=matroska	
		--enable-demuxer=mov		
        --enable-demuxer=flv		
        --enable-demuxer=avi		
        --enable-demuxer=wav		
        --enable-demuxer=mp3		
		--enable-demuxer=mpeg		
        --enable-demuxer=mpegps		
        --enable-demuxer=mpegts		
		--enable-demuxer=mpegvideo	
        --enable-demuxer=vc1		
        --enable-demuxer=h264		
        --enable-demuxer=ac3		
        --enable-demuxer=eac3		
        --enable-demuxer=dts		
        --enable-demuxer=pcm_alaw 	
        --enable-demuxer=pcm_f32be	
        --enable-demuxer=pcm_f32le	
        --enable-demuxer=pcm_f64be	
        --enable-demuxer=pcm_f64le	
        --enable-demuxer=pcm_mulaw	
        --enable-demuxer=pcm_s16be	
        --enable-demuxer=pcm_s16le	
        --enable-demuxer=pcm_s24be	
        --enable-demuxer=pcm_s24le	
        --enable-demuxer=pcm_s32be	
        --enable-demuxer=pcm_s32le	
        --enable-demuxer=pcm_s8   	
        --enable-demuxer=pcm_u16be	
        --enable-demuxer=pcm_u16le	
        --enable-demuxer=pcm_u24be	
        --enable-demuxer=pcm_u24le	
        --enable-demuxer=pcm_u32be	
        --enable-demuxer=pcm_u32le	
        --enable-demuxer=pcm_u8		
        --disable-optimizations		
        --disable-doc				
        --disable-sse				
        --malloc-prefix=AVCU_MEM_	
        --target-os=linux"

#		CROSS_COMPILE_OPT=" --enable-cross-compile --cc=../../../../FUSIONOS_3/BLD_SAM_BCM_MIPS4K_LNUX_DARWIN_03/platform_cfg/linux/compiler/mips4k_gcc_x86_linux_hound/bin/mips-linux-uclibc-gcc"
#		PARAMS="${PARAMS}${CROSS_COMPILE_OPT}"

CROSS_PARAMS=""

while getopts 'c:p:o:h:a:A:mts' option
do
	case "$option" in
	"p")	PLATFORM_TYPE="$OPTARG"	;;
	"h")	HTTP_LIB="$OPTARG"	;;
	"A")	ASF_PARSER="$OPTARG"	;;
	"a")	CROSS_PARAMS+=" --arch=`echo $OPTARG | cut -d "-" -f1-1`"	;;
	"c")	CROSS_PARAMS+=" --cross-prefix=$OPTARG"	;;
	"m")	MEM_ANALYZER="YES" ;;
	"t")	TIMING_ANALYZER="YES" ;;
	"s") STATIC_LINK="YES" ;;
	
	?)	echo "Bad option specified! Available parameters are: "
		echo "	-p platform_type	 - platform type may be linux (default),intel, bcm" 
		echo "	-o output_path  	 - output build directory (default build_out)" 
		echo "	-h http_library  	 - http library to be used by ffmpeg (default fusion)" 
		echo "	-A asf_parser  	 	 - asf parser to be used by ffmpeg (default nds)" 
		echo "	-a arch  	 	 	 - active architecture" 
		echo "	-c cross prefix  	 - cross compile prefix" 
		echo "	-m analyse mem usage - analyze memory usage (default off)" 
		echo "	-t analyse timing    - analyze timing (default off)" 
		exit 1
		;;
	esac
done

case "$ASF_PARSER" in
	"nds")	
		echo "in my_configure nds asf parser is used by ffmpeg"
		;;
	"ffmpeg")	
		echo "in my_configure ffmpeg asf parser is used by ffmpeg"
		;;
	*)	echo "ERROR: Wrong value for http lib argument"
		echo "Enter one of the following values [nds/ffmpeg]"
		exit 1
		;;
esac

case "$HTTP_LIB" in
	"fusion")	
		echo "in my_configure fusion http is used by ffmpeg"
		;;
	"ffmpeg")	
		echo "in my_configure ffmpeg http is used by ffmpeg"
		;;
	*)	echo "ERROR: Wrong value for http lib argument"
		echo "Enter one of the following values [fusion/ffmpeg]"
		exit 1
		;;
esac

if [ "$ASF_PARSER" = "ffmpeg" ] ; then
		ASF_PARSER_OPT=" --enable-demuxer=asf"
		PARAMS="${PARAMS}${ASF_PARSER_OPT}"
fi

if [ "$HTTP_LIB" = "ffmpeg" ] ; then
	HTTP_PROTOCOL_OPT=" --enable-protocol=http"
	PARAMS="${PARAMS}${HTTP_PROTOCOL_OPT}"
fi

if [ "$MEM_ANALYZER" = "YES" ] ; then
	MEM_ANALYZER_OPT=" --enable-analyze-mem"
	PARAMS="${PARAMS}${MEM_ANALYZER_OPT}"
fi

if [ "$STATIC_LINK" = "NO" ] ; then
	LINK_OPT=" --enable-shared"
	PARAMS="${PARAMS}${LINK_OPT}"
fi

if [ "$TIMING_ANALYZER" = "YES" ] ; then
	TIMING_ANALYZER_OPT=" --enable-analyze-timing"
	PARAMS="${PARAMS}${TIMING_ANALYZER_OPT}"
fi

PARAMS="${PARAMS}${CROSS_PARAMS}"

echo foo $PARAMS
	
./configure $PARAMS