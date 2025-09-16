echo Starting Test Script
PROJECT=XSI_PC
VOBS_DIR=`echo $PWD | grep -o .*vobs`
DUNASH_DIR=${VOBS_DIR}/CMS_MEDIA_SERVICES/Media_Streamer/build/components/tests/dunash/bin
HOST_LOG=run_dunash_host_on_native.log 
PYTHONHOME=/usr/bin
#port is hard coded, also in test_ms_dunash.py
PORT=$((20000 + $RANDOM))
#PORT=47668
echo Running On Port:
echo $PORT

export PYTHONPATH=/mnt/ms/stb_storage/7401_fs/build/${USER}/cunit/${PROJECT}/dunash/gen/out:${VOBS_DIR}/BUILD_SYSTEM/DUNASH/:${VOBS_DIR}/CMS_MEDIA_SERVICES/Media_Streamer/generic/test/dunash/host:`pwd`/../3rd-party_deps/requests/

rm -f  /users/${USER}/cunit/results/XSI_PC/run_log.txt

#running the target
echo Starting Target
cd /mnt/ms/stb_storage/7401_fs/build/${USER}/cunit/${PROJECT}/NDS_INTEL_X86_NATIVE/LittleEndian/fs/NDS/bin/

if [ "$1" = "-gdb" ]; then
        echo "Please Run MS_Process with gdb from: /mnt/ms/stb_storage/7401_fs/build/${USER}/cunit/${PROJECT}/NDS_INTEL_X86_NATIVE/LittleEndian/fs/NDS/bin/ "
	PORT=$2 
else
        ./MS_Process ${PORT} > /users/${USER}/cunit/results/XSI_PC/run_log.txt 2>/users/${USER}/cunit/results/XSI_PC/run_log_err.txt  &
fi

echo Starting Dunash Unit Test Host
#python2.7 ${VOBS_DIR}/CMS_MEDIA_SERVICES/Media_Streamer/generic/test/dunash/src/media_streamer_unittest.py $PORT 2>&1 |tee $PWD/$HOST_LOG #>> $1 #--logging-cfg ${DUNASH_DIR}/logging.cfg & #-o ${PWD}/logs/run_dunash_host.log   
python2.7 ${VOBS_DIR}/CMS_MEDIA_SERVICES/Media_Streamer/generic/test/dunash/src/media_streamer_unittest.py $PORT 2>&1



