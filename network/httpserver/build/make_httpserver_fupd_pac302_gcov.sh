#!/bin/sh
view=`cleartool pwv -short`

./makecomponent.sh \
	--buildroot /local/build/${view} \
	--platform fupd-pac0302 \
	--buildtype release \
	--gcov

