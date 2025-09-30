#!/bin/sh

#--------------------------
# Function:
# Author:
# Description: 
#--------------------------

function add_python_path() {
    if [[ $PYTHONPATH  =~ .*"${1}".* ]] ; then
	set x 1 
    else
	export PYTHONPATH=${1}:$PYTHONPATH
    fi
} 

#-------------------------------------------
# Start of Main section
#-------------------------------------------
unset PYTHONPATH

if [ ! -z $VIRTUAL_ENV ]; then
    echo "deactivate ENV $(basename $VIRTUAL_ENV)"
    deactivate
fi

VENVPATH="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"

virtual_folder="${VENVPATH}/.ref_env"
if [  ! -d $virtual_folder ]; then
    echo "Warning: virtual env not setup."
    echo "creating virtual env folder $virtual_folder"
    virtualenv $virtual_folder
    . $virtual_folder/bin/activate
    pip install -r requirements.txt 
else
    . $virtual_folder/bin/activate
fi


echo "+OK: In virtualenv : $virtual_folder"

add_python_path ${VENVPATH}/lib
add_python_path ${VENVPATH}/utils
add_python_path ${VENVPATH}/osn/utils
echo "VENVPATH: ${VENVPATH}"
echo "PYTHON_PATH: $PYTHONPATH"
