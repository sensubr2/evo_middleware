trap "exit_script" SIGINT SIGTERM 

function exit_script(){
    for i in 1 2 3
      do
      echo -ne '\a'
      sleep 0.1
    done
    echo
    kill 0
    exit $1
}

BUILD_SUMMARY=./build_summary.log
rm -f $BUILD_SUMMARY

function run_with_log(){
	${*:1} | tee -a $BUILD_SUMMARY
}

#build upc libs
#for PLATF in upgw-nds0201 upgw-sam0601 upgw-pac0301
#do
  #for TYPE in debug release release_dbg
  #do
	#run_with_log ./makecomponent.sh upc_lib --panlogfile -p $PLATF -t $TYPE &
  #done
#done

#build test processes
run_with_log ./makecomponent.sh upc_test --platform fupd-pac0302 --panlogfile &
run_with_log ./makecomponent.sh kdg_test --panlogfile &
run_with_log ./makecomponent.sh upc_test --panlogfile &
run_with_log ./makecomponent.sh upc_gcov --panlogfile &
run_with_log ./makecomponent.sh fusion_stub --panlogfile &
#run_with_log ./makecomponent.sh tm_test   --panlogfile &

#run klocwork: misra, critical and secure
run_kw.sh &>kw_output.txt &

wait

# The build summary - is printed by the build iteself  - there is no need for
# duplication
##cat $BUILD_SUMMARY

if [ 0 != `grep -c "^ERR" $BUILD_SUMMARY` ] 
    then exit_script 1
fi

#run script that compares csv files:
python/bin/python  ../src/server/dm/compareDataModel.py -x ../src/server/dm/ -p ../src/server/ -o ../inc/config/  || exit_script 1

# Run unit testing 
for PROJ in upc kdg # tm
#  do ./unit_tests.sh --suite ${PROJ} --valgrind || exit_script 1
  do ./unit_tests.sh --suite ${PROJ} || exit_script 1
done
# Run unit testing + gcov
sleep 1
./unit_tests.sh --suite upc -b release || { cat gcov_unit_test.log; exit_script 1; }

#if ! projects/cox/build/test_cox.sh; then
#	exit_script 1
#fi

cat kw_all.txt

echo "GCOV Result"
cat `find -name  gcov_summery.log`

exit_script 0

#run other tests
