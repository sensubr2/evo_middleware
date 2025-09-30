#!/bin/sh 

if [ $# != 1 ]
then
  echo "Usage : ./nds_build.sh (target) (plugin-folder)"
  echo " "
  echo "	target 			- Name of the mk files inside 'npapi_plugin/build/target/' folder (eg: mips4k_gcc_x86_linux_11.mk) "
  echo " "
  exit 1
fi

echo
echo "#####################################"
echo "# Building NetFront library for NDS #"
echo "#####################################"
echo 

MAKER=make

TARG=target/$1
DIR=legacyplugin
FILE_NAME=$(basename "$TARG")
EXTN="${FILE_NAME##*.}"
FILE_NAME="${FILE_NAME%.*}"
echo $FILE_NAME
if ./single_target_build.sh $MAKER $TARG $DIR $FILE_NAME
then
	echo "Compiled $TARG Succssfully !!!"
else
	echo "____________________________________________________________"
	echo
	echo "Compilation failed for $TARG !!!"
	echo "____________________________________________________________"
	echo
	exit 1
fi
echo
echo

