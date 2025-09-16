#!/bin/bash

# <STDIN>: Ignored
# <STDOUT>: Results
# Parameters: Log File(s)
# Return value: 
# * 0 -- nothing found
# * 1 -- error(s)
# * 2 -- execution problem

if [[ -z $1 ]]; then
	echo "No files specified!"
	exit 2
fi

FOUND=0
for INPUT_FILE in "$@"; do
	if [[ ! -s ${INPUT_FILE} ]]; then
		echo "Can't read ${INPUT_FILE}"
		exit 2
	fi

	if [[ "${INPUT_FILE##*.}" == "gz" ]]; then
		READ="gunzip -c $INPUT_FILE"
	else
		READ="cat $INPUT_FILE"
	fi
#	echo "${INPUT_FILE}:"
	$READ | egrep "MSO of type\[SYSTEMOBJECT_TYPE_SSI\] on media conn\[0x[0-9A-Fa-f]+\] not arrived|MslSrvConvertParseSsi.*Locked = [^7]" 
	if [[ $? == 0 ]]; then
		FOUND=$FOUND+1
	fi
done
if [[ $FOUND != 0 ]]; then
	RET=1
else
	RET=0
fi
#echo "Return status is $RET"
exit $RET
