view_name() {
	VIEW=`echo $PWD | awk '{
						view = $0
						view = gsub(/\//,"_",view)
						n = split($0, tokens, "/")
							for (i = 1; i <= n; i++) {
								if (tokens[i] == "vobs") {
									view = tokens[i - 1]
									break
								}
							}
						}
						END {
							print view
						}'`
	echo $VIEW
}

kill_old_run() {
	kill -9 $(ps aux | grep `whoami` | grep pan_runner | grep -v "grep" | awk '{print $2}') 2>/dev/null
}

OS=`uname -s`

PORT=$(($RANDOM % 2000 + 1024))

if [ $OS == "Linux" ]
then
	PLATFORM=NDS_INTEL_X86_NATIVE
	VIEW=`cleartool lsview -cvi -s 2>/dev/null`
	BINARY_ROOT=/NDS/bin
	VAR_FILE=`mktemp ./.varsXXXX`
	if [ "$VIEW" == "" ] 
	then 
	    VIEW=ci_test
	fi
	PYTHONEXE=`pwd`/python/bin/python
else 
	PLATFORM=NDS_INTEL_X86_MAC_01/LittleEndian
	VIEW=`view_name`
	VAR_FILE=`mktemp $HOME/.varsXXXX`
	PYTHONEXE=/usr/bin/python
fi

#following section (including the python script) parses the command line arguments
#in the end the following variables are defined:
#DEBUG := True|False
#VALGRIND := True|False
#PATTERN := test script pattern
#TEST := project (upc, kdg, ...)
#BREAKPOINTS := list of breakpoints to set 
#BUILDTYPE := debug|release|...
$PYTHONEXE - $* > $VAR_FILE <<EOF
from optparse import OptionParser
from sys import argv, exit

usage='''usage: unit_tests.sh [options] [breakpoints]'''
parser = OptionParser(usage=usage)
parser.add_option("-d", "--debug", action="store_true", dest="optDEBUG", default=False, help="enable GDB, when set the provided breakpoints will be set")
parser.add_option("-b", "--buildtype", dest="optBUILDTYPE", default='debug', help="set the suffix of the buildroot")
parser.add_option("-v", "--valgrind", action="store_true", dest="optVALGRIND", default=False, help="enable VALGRIND")
parser.add_option("-p", "--pattern", dest="optPATTERN", default=None, help="test file pattern, default is '<test>*py'")
parser.add_option("-s", "--suite", dest="optSUITE", default='upc', help="test suite name ('upc' by default)")
parser.add_option("-r", "--root", dest="optROOT", default=None, help="root dir of build result (default is proc_bld/<SUITE>_upgw-nds0201_debug)")
parser.add_option("-m", "--manual", action="store_true", dest="optMANUAL", default=False, help="run manual test")
parser.add_option("-t", "--test_case", dest="optTEST", default="", help="The test case to run")
(options, args) = parser.parse_args()

if options.optVALGRIND and options.optDEBUG:
    parser.error("options --valgrind and --debug are mutually exclusive")

if options.optMANUAL:
    if options.optVALGRIND or options.optDEBUG:
        parser.error("options --valgrind and --debug are not supported in manual mode")

if options.optPATTERN is None:
	options.optPATTERN = options.optSUITE + '*' + options.optTEST + '*py'

if options.optROOT is None:
    options.optROOT = 'proc_bld/%s_upgw-nds0201_%s'%(options.optSUITE,options.optBUILDTYPE)

setattr(options, 'optBREAKPOINTS', ' '.join(args))

for o in dir(options):
    if o.startswith('opt'):
        print '%s=\'%s\'\n'%(o[3:],str(getattr(options, o)))
exit(1)
EOF
RV=$?
if [[ 1 != $RV ]]
then
    cat $VAR_FILE
    rm $VAR_FILE
    exit $RV
fi
. $VAR_FILE
rm $VAR_FILE

if [ $OS == "Linux" ]
then
		# Clean all gcov old data - to start from zero code coverage
		rm -rf `find $PWD/$OUT_DIR/ -name *.gcda*` &> /dev/null
		TEST_DIR="/test_env/`whoami`/${VIEW}${SUITE}${TEST}"
		/test_env/utils/virtual_root_prepare.sh $TEST_DIR clean
		OUT_DIR=${ROOT}/$PLATFORM
		if [ ! -d "$OUT_DIR" ]; then
		    OUT_DIR=build_out/$PLATFORM
		fi
		cp -rf $OUT_DIR/fs/* $TEST_DIR
		cp -rf $OUT_DIR/test $TEST_DIR
		RUNNER_DIR=$TEST_DIR-rw/test
else	
		OUT_DIR=$HOME/BUILD/$VIEW/proc_bld/cox_upgw-nds0201_debug/NDS_INTEL_X86_MAC_01/LittleEndian
		TEST_DIR=$OUT_DIR
		BINARY_ROOT=$TEST_DIR/fs/NDS/bin
		RUNNER_DIR=$OUT_DIR/test
		kill_old_run
fi		
LOGS_DIR=$RUNNER_DIR/test_logs
mkdir $LOGS_DIR 2>/dev/null
ulimit -c unlimited
if [ "$MANUAL" == "False" ]
then
    cd $RUNNER_DIR  && find . -name "*.pyc" -delete && sleep 4 && (./run_remote.sh 127.0.0.1 $PORT $PATTERN $PYTHONEXE; echo $? > exit_stat.txt)2>&1 | tee test_logs/${SUITE}${TEST}_unit2.log &
fi

SUITE_LOG=${SUITE}${TEST}_panorama.log

if [ "$DEBUG" == "True" ]
then
    echo "cd /NDS/bin" > $TEST_DIR/test.sh
    echo "gdb -x ../../gdb.txt ./panorama_test_process | tee /${SUITE_LOG}" >> $TEST_DIR/test.sh
    for b in $BREAKPOINTS ; do
        echo "b $b " >> $TEST_DIR/gdb.txt
    done
    echo "r $PORT" >> $TEST_DIR/gdb.txt
elif [ "$VALGRIND" == "True" -a $OS == Linux ]
then
    cp -f fusion_valgrind_suppressions $TEST_DIR
    echo "cd /NDS/bin" > $TEST_DIR/test.sh
    echo "valgrind --gen-suppressions=all --suppressions=/fusion_valgrind_suppressions --num-callers=30 --track-origins=yes --leak-resolution=low --log-file=/${SUITE}${TEST}_valgrind.log --leak-check=full ./panorama_test_process $PORT > /${SUITE_LOG}" >> $TEST_DIR/test.sh
else
    echo "cd $BINARY_ROOT" > $TEST_DIR/test.sh
	if [ $OS == Linux ]
	then
	    echo "./run_panorama_test_server.sh $PORT > /${SUITE_LOG}" >> $TEST_DIR/test.sh
	else
		echo "ulimit -c unlimited" >> $TEST_DIR/test.sh
	    echo "./panorama_test_process $PORT > ${SUITE_LOG} 2>&1" >> $TEST_DIR/test.sh
	fi
fi
if [ "$MANUAL" == "True" ]
then
    (/usr/sbin/chroot $TEST_DIR /bin/bash test.sh) &
	TMP=$PWD
    (cd $RUNNER_DIR && rm -f $TEST/*.pyc && ./run_remote.sh 127.0.0.1 $PORT manual $PYTHONEXE)
else
	if [ $OS == Linux ]
	then
	    /usr/sbin/chroot $TEST_DIR /bin/bash test.sh 
		cp -rf $TEST_DIR/*.log $LOGS_DIR/ 2>/dev/null
		cp -rf $LOGS_DIR . 2>/dev/null
	else
		chmod +x $TEST_DIR/test.sh
		(cd $TEST_DIR; ./test.sh)
	fi	
fi
    
v=`cat $RUNNER_DIR/pid.txt` && kill ${v#pid=} 2>/dev/null
wait 
RET=`cat $RUNNER_DIR/exit_stat.txt`
rm $RUNNER_DIR/exit_stat.txt
if [ $OS == Linux ]
then
	/test_env/utils/virtual_root_cleanup.sh $TEST_DIR
else	
	kill_old_run
fi
if [ "$VALGRIND" == "True" -a $OS == Linux ]; then
	if grep "ERROR SUMMARY: [^0]" ${LOGS_DIR}/${SUITE}${TEST}_valgrind.log; then
		RET=1
	fi
fi

if grep ERROR.*PAN_UTILS_CheckMemoryPool test_logs/${SUITE_LOG}; then
    echo SOME MEMMORY WAS ALLOCATED BUT NOT RELEASED
    RET=1
fi
if [ "$MANUAL" != "True"  -a $OS == Linux ]; then
	# Copy all gcov files from test enviroment into the build (*.gcda)
	cp -rf $TEST_DIR-rw/$(pwd)/${ROOT}/NDS_INTEL_X86_NATIVE/release/components/darwin_system_platform_components/panorama_agent/ /$(pwd)/${ROOT}/NDS_INTEL_X86_NATIVE/release/components/darwin_system_platform_components/ 2>/dev/null
fi		

GCOV_FILES=`find ${ROOT} -name *gcda`
if [ -n "$GCOV_FILES" ]; then
	# generate trace (info) file
	geninfo `find $(pwd)/${ROOT}/ -name *gcda` &> /dev/null
	
	# generate html files
	genhtml -o  $(pwd)/${ROOT}/ `find $(pwd)/${ROOT}/ -name *gcda.info` &> /dev/null

	echo "GCOV Summery"
	# Dump summery into file to allow other script use the result of the gcov 
	lcov `find  $(pwd)/${ROOT}/ -name *gcda.info | awk '{printf "-a "; print}' | tr '\n' ' ' ` 2>&1 1>/dev/null | tail -4 > ${ROOT}/gcov_summery.log
	echo "GCOV details result: file://`hostname`/$(pwd)/${ROOT}/index.html" >>  ${ROOT}/gcov_summery.log
	cat  ${ROOT}/gcov_summery.log
fi

exit `expr $RET`

