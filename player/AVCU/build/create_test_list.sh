#! /bin/bash

TYPES="avi;mp4;mkv;wma;mp3"
FILE_PATH="projects/avcu_proj/fs/NDS"
FILE_NAME="sample_list_new.txt"
PARAM_HEADER_ONLY=" "
PARAM_NUL_DEV=" "
PARAM_SEEK_MODE=" "
MEDIA_PATH=" "
SERVER_HTTP="http\:\/\/engci-maven.cisco.com\/artifactory\/STB_BIN-repo\/component_tests\/AVCU"
SERVER_PATH="\/mnt\/gat"
RELEASE_TEST="NO"
S_PREFIX = " "


PARAMS="$*"

while getopts 'e:o:p:hnsr' option
do
	case "$option" in
	"h")	PARAM_HEADER_ONLY="--header-only"  ;;
	"n")	PARAM_NUL_DEV="--nuldev"  ;;
	"s")    PARAM_SEEK_MODE="--seek-mode"   ;;
	"r")    RELEASE_TEST="YES" ;;
	"p")	MEDIA_PATH="$OPTARG"  ;;
	"o")	FILE_NAME="$OPTARG"  ;;
	"e")	TYPES="$OPTARG"  ;;
	*) 	PARAMS=$option ;;
	?)	echo "Bad option specified! Available parameters are: "
		echo "	-h for --header-only flag on (default off)"
		echo "	-n for --nuldev flag on (default off)"
		echo "	-p for defining the media path"
		echo "	-o for defining the output file name"
		echo " -e for defining what file extensions should be included"
		exit 1		
		;;
	esac
done

EXTENSIONS="\\("
for i in $(echo $TYPES | tr ";" "\n")
do
  EXTENSIONS="${EXTENSIONS}\\|${i}"
done
EXTENSIONS="${EXTENSIONS}\\)"

echo Output sample file: $FILE_PATH/$FILE_NAME
echo Media path: $MEDIA_PATH
echo Pattern to search: $EXTENSIONS
echo Other parameters: $PARAM_HEADER_ONLY $PARAM_NUL_DEV $PARAM_SEEK_MODE


#find $MEDIA_PATH -type f -exec sh -c 'sed "s/\/mnt\/gat/http\:\/\/gat\/extra/g" "{}"' \;
if [ "$RELEASE_TEST" = "YES" ] ; then
	printf "#!/bin/bash \n" > tmpSample.txt
	S_PREFIX="/NDS/bin/avcu_process"
fi
find $MEDIA_PATH -type f -regex ".*\.${EXTENSIONS}" -printf "$S_PREFIX %p $PARAM_HEADER_ONLY $PARAM_NUL_DEV $PARAM_SEEK_MODE \n" >> tmpSample.txt
sed 's/'$SERVER_PATH'/'$SERVER_HTTP'/g' tmpSample.txt > $FILE_PATH/$FILE_NAME
rm tmpSample.txt


