#!/bin/sh 

DIR_NAME=$(dirname $1)

if [ ! -d $DIR_NAME ]
then
	mkdir -p $DIR_NAME
fi

