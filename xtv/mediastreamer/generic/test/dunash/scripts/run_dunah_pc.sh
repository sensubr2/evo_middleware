echo Starting Test Script
PROJECT=XSI_PC
VOBS_DIR=`echo $PWD | grep -o .*vobs`
DUNASH_DIR=${VOBS_DIR}/CMS_MEDIA_SERVICES/Media_Streamer/build/components/tests/dunash/bin
#port is hard coded, also in test_ms_dunash.py
PORT=47668

export PYTHONPATH=/mnt/ms/stb_storage/7401_fs/build/${USER}/cunit/${PROJECT}/dunash/gen/out:${VOBS_DIR}/BUILD_SYSTEM/DUNASH/:${VOBS_DIR}/CMS_MEDIA_SERVICES/Media_Streamer/generic/test/dunash/host:`pwd`/../3rd-party_deps/requests/

rm -f  /users/${USER}/cunit/results/XSI_PC/run_log.txt

#running the target
echo Starting Target
cd /mnt/ms/stb_storage/7401_fs/build/${USER}/cunit/${PROJECT}/NDS_INTEL_X86_NATIVE/LittleEndian/fs/NDS/bin/

if [ "$1" = "-gdb" ]; then
        echo "Please Run MS_Process with gdb from: /mnt/ms/stb_storage/7401_fs/build/${USER}/cunit/${PROJECT}/NDS_INTEL_X86_NATIVE/LittleEndian/fs/NDS/bin/ "
else
        ./MS_Process ${PORT} > /users/${USER}/cunit/results/XSI_PC/run_log.txt &
fi

echo Starting Dunash Unit Test Host
#python2.7 ${DUNASH_DIR}/test_driver.py ${VOBS_DIR}/CMS_MEDIA_SERVICES/Media_Streamer/generic/test/dunash/src/ms_dunash.py --unmanag ${VOBS_DIR}/CMS_MEDIA_SERVICES/Media_Streamer/generic/test/dunash/tests -p $PORT --failfast --logging-cfg ${DUNASH_DIR}/logging.cfg & #-o ${PWD}/logs/run_dunash_host.log 
python2.7 ${DUNASH_DIR}/test_driver.py ${VOBS_DIR}/CMS_MEDIA_SERVICES/Media_Streamer/generic/test/dunash/src/ms_dunash.py --unmanag ${VOBS_DIR}/CMS_MEDIA_SERVICES/Media_Streamer/generic/test/dunash/tests -p $PORT --logging-cfg ${DUNASH_DIR}/logging.cfg & #-o ${PWD}/logs/run_dunash_host.log


echo SCRIPT DONE 


