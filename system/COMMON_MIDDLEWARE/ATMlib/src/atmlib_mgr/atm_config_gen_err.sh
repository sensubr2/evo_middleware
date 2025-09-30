#! /bin/sh

COUNT=
DEFINES=
PREPROCESSOR_DEFINES=
CONFIG_MASTER_PATH=`echo $0 | grep -o '.*\/'`
CONFIG_MASTER_NAME=atmlib_err
TARGET_DIR=.
TARGET_FILE_NAME=atmlib_err.cfg

while getopts 'd:o:n:' option
do
	case "$option" in
	"d")	DEFINES="$DEFINES $OPTARG" ;;
	"o")	TARGET_DIR="$OPTARG" ;;
	"n")	TARGET_FILE_NAME="$OPTARG" ;;
	esac
done

shift `expr $OPTIND - 1`

if [ "$*" != "" ]
then
	for arg in "$@"
	do
		DEFINES="$DEFINES $arg"
	done
fi



for i in $DEFINES
do
	PREPROCESSOR_DEFINES="$PREPROCESSOR_DEFINES -D$i"
done

echo "-----------------------------------------------"
echo "-- ATM Config File Generator"
echo "-- DEFINES: ${DEFINES}"



echo "-- TARGET: ${TARGET_DIR}/${TARGET_FILE_NAME}"
echo "-----------------------------------------------"

#cp ${CONFIG_MASTER_PATH}/${CONFIG_MASTER_NAME}.cfg ${CONFIG_MASTER_PATH}/${CONFIG_MASTER_NAME}.h
#chmod 755 ${CONFIG_MASTER_PATH}/${CONFIG_MASTER_NAME}.h
gcc -E $PREPROCESSOR_DEFINES ${CONFIG_MASTER_PATH}${CONFIG_MASTER_NAME}.h -o${TARGET_DIR}/${TARGET_FILE_NAME}
#rm ${CONFIG_MASTER_PATH}/${CONFIG_MASTER_NAME}.h
