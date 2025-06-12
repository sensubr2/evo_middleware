#!/bin/bash

# Component specific settings (used also by funcs in testenv_utils_funcs.sh)
BIN_LIST=avcu_process
SAMPLE_LIST="NO"
SAMPLE_LIST_FILE="samples_list.ci.txt"
N_STARTED_PROCS=1
RUN_LEGACY_TEST_AS_CUNIT="YES"

PARAMS="$*"

while getopts 'l:th' option
do
	case $option in
	"l")	SAMPLE_LIST="YES"; 
			SAMPLE_LIST_FILE="$OPTARG"
			;;
	:)	if [ "$PARAMS" == "-l" ]; then
			SAMPLE_LIST="YES"; 
		else  # FFU if there will be an option that requires an argument but the user won't suply it
			echo "Option -$OPTARG requires an argument."; 
			exit 1; 
		fi
		;;
	"t")	RUN_LEGACY_TEST_AS_CUNIT="NO";
			;;
	"h")	echo "Usage: ./run_gdb_on_native.sh [-l sample_list_file] [-t] [-h]
				where [-t] - specifies to run ffextract tests as legacy test
				      [-l sample_list_files] - this can be used to specify a single file or list of files as .txt.
					     Example: Command to run list of files: ./run_gdb_on_native.sh -t -l samples_list.ci.txt 
		                             Command to run a single file: ./run_gdb_on_native.sh -t  http://10.56.188.9/extra/Media_Files/Free_Samples/Samples/samples.mplayerhq.hu/avi/filedoesitbetter.avi --seel 0 --nuldev 
								      
				      [-h] - displays usage
				      To invoke debugger set DEBUGGER=gdb and then invoke ./run_gdb_on_native.sh [-l sample_list_files]
				      if -l sample_list_files is provided then will run the whole test as CUNIT
				      or can be run as single file:  ./run_gdb_on_native.sh http://10.56.188.9/extra/Media_Files/Free_Samples/Samples/samples.mplayerhq.hu/avi/filedoesitbetter.avi --seel 0 --nuldev";
		exit 1;
		;; 
	?)	echo "Bad option specified! Available parameters are: "
		echo "	-s build AVCU standalone (not in FUSION env ) (default off)" 
		exit 1
		;;

	esac
done

shift `expr $OPTIND - 1`
PARAMS="$@"

echo "SAMPLE_LIST_FILE = $SAMPLE_LIST_FILE"
echo "SAMPLE_LIST      = $SAMPLE_LIST"
echo "PARAMS           = $PARAMS"
echo "RUN_LEGACY_TEST_AS_CUNIT = $RUN_LEGACY_TEST_AS_CUNIT"

# Specify which version of the test_env utils to use
export TEST_ENV_UTILS_DIR=${TEST_ENV_UTILS_DIR:=/test_env/utils/v007}

# Prepare the root environment
NEW_ROOT_DIR=/test_env/`whoami`/`./util_get_view_name.sh`/native
${TEST_ENV_UTILS_DIR}/virtual_root_prepare.sh $NEW_ROOT_DIR clean
if [[ $? != 0 ]] ; then exit 1; fi
${TEST_ENV_UTILS_DIR}/virtual_root_cleanup_monitor.sh $NEW_ROOT_DIR &

# copy the shared libraries and don't shout if they don't exist, it will be the case in static link of FFMPEG libs
if [ -f ../src/ffmpeg/libavformat/libavformat.so.* ]; then
	cp ../src/ffmpeg/libavformat/libavformat.so.* ./build_out/NDS_INTEL_X86_NATIVE/LittleEndian/fs/NDS/bin
fi

if [ -f ../src/ffmpeg/libavcore/libavcore.so.* ]; then
	cp ../src/ffmpeg/libavcore/libavcore.so.* ./build_out/NDS_INTEL_X86_NATIVE/LittleEndian/fs/NDS/bin
fi

if [ -f ../src/ffmpeg/libavutil/libavutil.so.* ]; then
	cp ../src/ffmpeg/libavutil/libavutil.so.* ./build_out/NDS_INTEL_X86_NATIVE/LittleEndian/fs/NDS/bin
fi

if [ -f ../src/ffmpeg/libavcodec/libavcodec.so.* ]; then
	cp ../src/ffmpeg/libavcodec/libavcodec.so.* ./build_out/NDS_INTEL_X86_NATIVE/LittleEndian/fs/NDS/bin
fi

# copy build artifacts into chroot
cp -R ./build_out/NDS_INTEL_X86_NATIVE/LittleEndian/fs/NDS/* $NEW_ROOT_DIR/.mp/NDS/

# "include" and initialize test_env utils helper functions
. ${TEST_ENV_UTILS_DIR}/testenv_utils_funcs.sh

# Create the script which will run the test process(es) on the target
echo "cd /NDS/bin/" > $NEW_ROOT_DIR/.mp/test.sh

echo "export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:/NDS/bin" >> $NEW_ROOT_DIR/.mp/test.sh
if [[ -n $DEBUGGER ]]; then
	# we start the process after a delay, in order to give gdb (server and
	# client) a chance to get set up
	if [ "$SAMPLE_LIST" == "NO" ] ; then
	echo "(sleep 5 && ./avcu_process $PARAMS) &" >> $NEW_ROOT_DIR/.mp/test.sh
	else
	echo "(sleep 5 && ./mw_process) & " >> $NEW_ROOT_DIR/.mp/test.sh
#	echo "(sleep 5 && ./extract_files.sh $SAMPLE_LIST_FILE) &" >> $NEW_ROOT_DIR/.mp/test.sh
	fi
else
	if [ "$RUN_LEGACY_TEST_AS_CUNIT" == "YES" ] ; then
	# Legacy test is run as CUNIT test
	echo "./mw_process " >> $NEW_ROOT_DIR/.mp/test.sh
	else 
		if [ "$SAMPLE_LIST" == "NO" ] ; then
		echo "./avcu_process $PARAMS" >> $NEW_ROOT_DIR/.mp/test.sh
		else
		# if we're not running under gdb, leave the process in the foreground (otherwise
		# test.sh exits and kills the test process; this is not an issue under gdb, because
		# then gdbserver itself is running in the foreground).
		echo "/NDS/extract_files.sh /NDS/$SAMPLE_LIST_FILE" >> $NEW_ROOT_DIR/.mp/test.sh
		echo "./mw_process NO_LEGACY" >> $NEW_ROOT_DIR/.mp/test.sh
		#echo "./extract_files.sh $SAMPLE_LIST_FILE" >> $NEW_ROOT_DIR/.mp/test.sh
		fi
	fi
fi
wrap_binaries $BIN_LIST
prepare_target_run_script $NEW_ROOT_DIR/.mp/test.sh
# when the test process ends, test.sh should signal that testenv can be unmounted
write_script_signal_unmount $NEW_ROOT_DIR/.mp/test.sh

echo
echo ========================================
echo =========== RUNNING THE TEST ===========
echo ========================================
echo 

# make sure the output dir exists
mkdir -p logs_and_reports

# run the test inside the chroot; 'script' is used in order to set the
# redirection to line-buffering rather than block-buffering (it's annoying
# to stop at a breakpoint and not see the log up to that point...)
script -fqc "/usr/sbin/chroot $NEW_ROOT_DIR/.mp /bin/bash test.sh" ./logs_and_reports/run_cunit_on_native.log >& /dev/null &

# Print output for finding logs (before starting the interactive debugger!)
echo "To view the logs:"
echo 
echo "    cd `pwd`"
echo "    tail -fn+0 ./logs_and_reports/run_cunit_on_native.log"

# Prepare gdb startup script, and start gdb, if necessary
if [[ -n $DEBUGGER ]]; then
	prepare_gdbclient $NEW_ROOT_DIR/.mp/tmp/gdbstartup $N_STARTED_PROCS
	$DEBUGGER -x $NEW_ROOT_DIR/.mp/tmp/gdbstartup
fi

