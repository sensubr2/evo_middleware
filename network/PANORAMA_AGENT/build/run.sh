while getopts "f:l" OPTION; do
	case $OPTION in
		f) 	fifo=$OPTARG
		;;
		l) 	local=1
		;;
		*) echo "unknown option"
		   exit 1
		;;
    esac
done
shift $((OPTIND - 1))

	
ulimit -c unlimited

echo "fifo: $fifo"
echo "local : $local"

if [  -n "$local" ]; then
	JSON_FIFO=/NDS/bin/json_fifo
	cp -rf build_out/NDS_INTEL_X86_NATIVE/fs/NDS/bin/* $TEST_DIR/NDS/bin
	cp -rf build_out/NDS_INTEL_X86_NATIVE/fs/NDS/config/* $TEST_DIR/NDS/config
	mkfifo $JSON_FIFO 2>/dev/null
	rm -f /NDS/conf/pan.set
	echo "Parameters: $*"
	$DEBUGGER /NDS/bin/panorama_test_process $*
else 
	TEST_DIR="/test_env/`whoami`/`cleartool pwv -s`"
	JSON_FIFO=$TEST_DIR/NDS/bin/json_fifo
	if [ "$fifo" = "json_fifo" ]; then
    	echo $JSON_FIFO
    	exit 0
	fi
	/test_env/utils/virtual_root_prepare.sh $TEST_DIR clean
	cp -rf build_out/NDS_INTEL_X86_NATIVE/fs/* $TEST_DIR
	mkfifo $JSON_FIFO
	echo "cd /NDS/bin" > $TEST_DIR/test.sh
	#FIXME: needed since new algorithm has been introduced in PAN_CONF; check why
	rm -f $TEST_DIR/NDS/conf/pan_persistent.cfg 
	echo "RV=17" >> $TEST_DIR/test.sh
	echo 'echo $RV' >> $TEST_DIR/test.sh
	echo 'while [ $RV == 17 ] ' >> $TEST_DIR/test.sh
	echo "do" >> $TEST_DIR/test.sh
	echo "  $DEBUGGER ./panorama_test_process $* " >> $TEST_DIR/test.sh
	echo '  RV=$? ' >> $TEST_DIR/test.sh
	echo '  echo RV=$RV' >> $TEST_DIR/test.sh
	echo "done" >> $TEST_DIR/test.sh
	#echo "$DEBUGGER ./panorama_test_process $*" >> $TEST_DIR/test.sh
	/usr/sbin/chroot $TEST_DIR /bin/bash test.sh
	/test_env/utils/virtual_root_cleanup.sh $TEST_DIR
fi	
