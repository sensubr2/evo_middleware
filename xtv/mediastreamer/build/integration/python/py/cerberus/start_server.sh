NAME=$1
TYPE=$2
MOUNT_POINT=$3
BUILD_ROOT=$4
SCRIPT_DIR=`dirname $0`

export IRONPYTHONPATH=${MOUNT_POINT}/fs/NDS/python/py/site-packages/
export CERBERUS_SERVER_PATH=${BUILD_ROOT}/automation/cerberus/CerberusServer
export CERBERUS_CLIENT_PATH=${BUILD_ROOT}/automation/cerberus/CerberusClient

export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:$CERBERUS_CLIENT_PATH/plugins/linux
export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:$CERBERUS_CLIENT_PATH/extra_linux_libs
echo "LD_LIBRARY_PATH=$LD_LIBRARY_PATH"

MONO_EXE=$BUILD_ROOT/automation/mono-32bit/bin/mono
IRON_PYTHON_EXE=$BUILD_ROOT/automation/IronPython2.7/ipy.exe

$MONO_EXE $IRON_PYTHON_EXE -v -X:ShowClrExceptions $SCRIPT_DIR/rpyc_server.py $NAME $TYPE > $NAME.txt 2>&1 &

echo $! > $NAME.pid

