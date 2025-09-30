#!/bin/sh 

VER=$1
LIB_FILE=$2
OBJ_FILES=$3
OBJ_FILES_COUNT=$# - 2

TEMP_LINK_FILE=$VER"/nf_st40_link.cd"

echo "CREATE "$LIB_FILE > $TEMP_LINK_FILE

i=0
y=`expr $# - 2`
while [ $i -ne $y ]
do
        i=`expr $i + 1`
        echo "ADDMOD "$3 >> $TEMP_LINK_FILE
        shift
        #echo "On number $i of $y"
done


echo "SAVE" >> $TEMP_LINK_FILE
echo "END" >> $TEMP_LINK_FILE
