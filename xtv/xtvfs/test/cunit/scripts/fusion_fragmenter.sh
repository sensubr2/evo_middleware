#!/bin/bash

echo COMMAND=$0 $1 $2 $3 $4 $5 $6 $7
ERR=0
MOUNT_POINT=
O_ARG=0
F_ARG=33
M_ARG=0
SCRIPT_LOCATION=$0
EXE_LOCATION=

if [[ $# -gt 7 || $# -lt 1 || $# -eq 2 || $# -eq 4 || $# -eq 6 ]]
	then
		ERR=1
fi


MOUNT_POINT=$1

#moving the args one to the left
shift

while [[ $# -gt 0 && $ERR -eq 0 ]]; do
	case "$1" in
	-o)
	   O_ARG=$2
	   ;;
    -f)
	   if [[ $2 -eq 0 || $2 -eq 50 || $2 -eq 66 || $2 -eq 80 || $2 -eq 90 ]]
	   	then
	     F_ARG=$2
	    else
		 ERR=1
	   fi
	   ;;
    -m)
	   if [[ $2 = inc ]]
	   	then
	     M_ARG=1
       else
		 if [[ $2 = dec ]]
		   then
		    M_ARG=2
	     else
			ERR=1
		 fi
	   fi
	   ;;
    *)
		ERR=1
	   ;;
	esac

	#moving the args two to the left		
	shift 2
done	

echo MOUNT_POINT $MOUNT_POINT
echo O_ARG $O_ARG
echo F_ARG $F_ARG
echo M_ARG $M_ARG
echo $0

EXE_LOCATION=${SCRIPT_LOCATION/$0/fusion_fragmenter}

echo $EXE_LOCATION


if [ $ERR -eq 1 ]
then
	echo
	echo
	echo Usage: "$0 <mount point> [-o percent] [-f percent] [-m inc | dec]"
	echo "<mount point> = e.g /NDS"
	echo "-o percent = percent to be filled, 0% is default (all disk is fragmented)"
	echo "-f percent = percent to be filled in frag part, 33% is default, support 0, 50, 66, 80, 90"
	echo "-m [INC | DEC] = method to be used for allocation, random is default, inc (increase) order or dec (decrease) order"
	echo Examples:
	echo	$0 /NDS
	echo	$0 /NDS -o 95
	echo	$0 /NDS -f 50
	echo	$0 /NDS -m inc
	echo	$0 /NDS -o 50 -f 80 
	echo	$0 /NDS -f 90 -m dec
	echo	$0 /NDS -o 30 -f 50 -m inc
	echo
	exit 1
fi

#writing the arguments into a fixed file (/tmp/frag_in_args).
#If the file name should be changed then FusionFragmenter.c should be updated as well!!!!!!!!
echo $MOUNT_POINT $O_ARG $F_ARG $M_ARG > /tmp/frag_in_args

echo "./$EXE_LOCATION groups/FusionFrag.grp"
./$EXE_LOCATION groups/FusionFrag.grp 

if [ $? != 0 ]
then
	echo "!!!!!!!!!!!!!!!  running fragmenter failed, abort  !!!!!!!!!!!!!!!"
	exit 1
fi
echo "----------- running fragmenter succeded ------------------"








