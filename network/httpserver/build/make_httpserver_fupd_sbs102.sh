#!/bin/sh
view=`cleartool pwv -short`

./makecomponent.sh \
	--buildroot "D:/buildroot/fusion2_httpserver" \
	--platform fupd-sbs0102 \
	--buildtype debug \
	--lint

