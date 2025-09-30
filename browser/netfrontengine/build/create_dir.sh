#!/bin/sh 

DIR_NAME=$(dirname $1)

echo
echo [$2]

if [ ! -d $DIR_NAME ]
then
	echo Creating directory $DIR_NAME
	echo
	mkdir -p $DIR_NAME
fi

