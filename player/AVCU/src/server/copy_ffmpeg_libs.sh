#!/bin/sh

STATIC_LINK="NO"

while getopts 's' option
do
	case "$option" in
	"s") 	STATIC_LINK="YES" ;;
	
	?)	echo "Bad option specified! Available parameters are: "
		echo "	-s static link    - build as static link" 
		exit 1
		;;
	esac
done


if [ "$STATIC_LINK" = "NO" ] ; then
	mkdir -vp "$FFMPEG_OUTPUT_DIR"
if [ "$FFMPEG_SOURCE_BASE" =  "ffmpeg" ]; then
	cp -vf "$FFMPEG_OUTPUT_DIR"/libavcore/libavcore.so.* "$FFMPEG_OUTPUT_DIR"/.
fi
	cp -vf "$FFMPEG_OUTPUT_DIR"/libavutil/libavutil.so.* "$FFMPEG_OUTPUT_DIR"/.
	cp -vf "$FFMPEG_OUTPUT_DIR"/libavformat/libavformat.so.* "$FFMPEG_OUTPUT_DIR"/.
	cp -vf "$FFMPEG_OUTPUT_DIR"/libavcodec/libavcodec.so.*	"$FFMPEG_OUTPUT_DIR"/.
	cp -vf "$FFMPEG_OUTPUT_DIR"/libswscale/libswscale.so.*	"$FFMPEG_OUTPUT_DIR"/.
fi


if [ "$STATIC_LINK" = "YES" ] ; then
	mkdir -vp "$FFMPEG_OUTPUT_DIR"
if [ "$FFMPEG_SOURCE_BASE" =  "ffmpeg" ]; then
	cp -vf "$FFMPEG_OUTPUT_DIR"/libavcore/libavcore.a "$FFMPEG_OUTPUT_DIR"/.
fi
	cp -vf "$FFMPEG_OUTPUT_DIR"/libavutil/libavutil.a "$FFMPEG_OUTPUT_DIR"/.
	cp -vf "$FFMPEG_OUTPUT_DIR"/libavformat/libavformat.a "$FFMPEG_OUTPUT_DIR"/.
	cp -vf "$FFMPEG_OUTPUT_DIR"/libavcodec/libavcodec.a	"$FFMPEG_OUTPUT_DIR"/.
fi

