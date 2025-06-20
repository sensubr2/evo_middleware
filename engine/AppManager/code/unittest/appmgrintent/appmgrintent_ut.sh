#!/bin/sh
####################################################################################################################
#utility script for WebIntent unit test case build and execution.
########################################################################################################################

ut_root=$PWD
temp=$ut_root/temp
appmgrintent_temp=$temp/appmgrintent
cunit_temp=$temp/cunit
comp_source=$ut_root/../../
ut_source=$ut_root/src
report=$ut_root/report/

libcunit=$cunit_temp/libcunit.a
lib_appmgr_intent=$appmgrintent_temp/libappmgrintent.a
#ut_executable=$temp/runAppMgrIntent_UT
ut_executable=$appmgrintent_temp/runAppMgrIntent_UT
libc_libarary=/usr/lib/x86_64-redhat-linux5E/lib64
if [ "$CUNIT_SRC_PATH" == "" ]; then
cunitsrc=$ut_root/../../../../core_4_0/cunit/code
else
cunitsrc=$CUNIT_SRC_PATH
fi

applist_include_path="-I $ut_root/../../../../hdi4/INC 
-I $ut_root/../../../../api_4_0/inc 
-I $ut_root/../../../../interactiveheaders 
-I $ut_root/../../../../XTV_BUILD_ROOT/MOR/include 
-I $ut_root/../../../../XTV_BUILD_ROOT/MOR/xtvser/inc 
-I $ut_root/../../../../storage_util/include
-I $ut_root/../../../../storage_util/src/nvram/code/nvmapper/include
-I $ut_root/../../../../AppEngine/include
-I $ut_root/../../../../AppManager/code/appmgr_rpc
-I $ut_root/../../../../AppManager/code
-I $ut_root/../../../../AppEngine/code/include
-I $ut_root/../../../../AppEngine/code
-I $ut_root/../../../../MHC_ACM/appstore/include
-I $ut_root/../../../../core_4_0/system/code
-I $ut_root/../../../../cmcf_evolution/inc
-I $ut_root/../../../../cmcf_evolution/src/common/systemutil/src
-I $ut_root/../../../../cmcf_evolution/src/common/systemutil/libcomponents/zlib/inc
-I $ut_root/../../../../cmcf_evolution/src/common/systemutil/libcomponents/cjson/inc
-I $ut_root/../../../../AppEngine/storage/include
-I $ut_root/../../../../iEngine/code/ixml/include
-I $ut_root/../../../../iEngine/include 
-I $ut_root/../../../../FOS_INC
-I $ut_root/../../../../ipc_fw/ipc/inc 
-I $ut_root/../../../../ipc_fw/ipcutil/inc 
-I $ut_root/../../../../psclite/inc 
-I $ut_root/../../../../Graphics/include 
-I $ut_root/../../../../Graphics/davinci/include 
-I $ut_root/../../../../MH_VWS/inc
-I $ut_root/../../../../MH_VWS/src/platform/common/inc 
-I $ut_root/../../../../MH_VWS/src/platform/evo/utils/inc
-I $ut_root/../../../../MH_VWS/src/platform/inc
-I . 
-I$cunitsrc"


rm -rf $temp
mkdir $temp
mkdir $appmgrintent_temp
mkdir $cunit_temp


#check if cunit static library is available.
if [ -f $libcunit ]; then
echo "$libcunit is available..."
else
echo "building cunit..."
echo "cunit source path : $cunitsrc"
gcc -m32 -O -g -Wall -DNeedFunctioPrototypes=1 -Wmissing-prototypes -Wshadow -Wpointer-arith -c $cunitsrc/Automated.c -o $cunit_temp/Automated.o
gcc -m32 -O -g -Wall -DNeedFunctioPrototypes=1 -Wmissing-prototypes -Wshadow -Wpointer-arith -c $cunitsrc/Basic.c -o $cunit_temp/Basic.o
gcc -m32 -O -g -Wall -DNeedFunctioPrototypes=1 -Wmissing-prototypes -Wshadow -Wpointer-arith -c $cunitsrc/Console.c -o $cunit_temp/Console.o
gcc -m32 -O -g -Wall -DNeedFunctioPrototypes=1 -Wmissing-prototypes -Wshadow -Wpointer-arith -c $cunitsrc/CUError.c -o $cunit_temp/CUError.o
gcc -m32 -O -g -Wall -DNeedFunctioPrototypes=1 -Wmissing-prototypes -Wshadow -Wpointer-arith -c $cunitsrc/MyMem.c -o $cunit_temp/MyMem.o
gcc -m32 -O -g -Wall -DNeedFunctioPrototypes=1 -Wmissing-prototypes -Wshadow -Wpointer-arith -c $cunitsrc/TestDB.c -o $cunit_temp/TestDB.o
gcc -m32 -O -g -Wall -DNeedFunctioPrototypes=1 -Wmissing-prototypes -Wshadow -Wpointer-arith -c $cunitsrc/TestRun.c -o $cunit_temp/TestRun.o
gcc -m32 -O -g -Wall -DNeedFunctioPrototypes=1 -Wmissing-prototypes -Wshadow -Wpointer-arith -c $cunitsrc/Util.c -o $cunit_temp/Util.o

echo "generating $libcunit ..."
ar rcsv $libcunit $cunit_temp/*.o
fi

#applist.c unit test
echo "building applist test suit..."
cd $applist_ut

gcc -m32 -O -g -Wall -DNeedFunctioPrototypes=1 -DFEATURE_CMAF -DFEATURE_OVERLAY_APP -Wmissing-prototypes -Wshadow -Wpointer-arith -fprofile-arcs -ftest-coverage -DFEATURE_APPSTORE -DAPI=40 $applist_include_path -c $comp_source/appmgrintent.c -o $appmgrintent_temp/appmgrintent.o

gcc -m32 -O -g -Wall -DNeedFunctioPrototypes=1 -DFEATURE_CMAF -DFEATURE_OVERLAY_APP -Wmissing-prototypes -Wshadow -Wpointer-arith -fprofile-arcs -ftest-coverage -DFEATURE_APPSTORE -DAPI=40 $applist_include_path -c $comp_source/applist.c -o $appmgrintent_temp/applist.o

gcc -m32 -O -g -Wall -DNeedFunctioPrototypes=1 -DFEATURE_CMAF -Wmissing-prototypes -Wshadow -Wpointer-arith -fprofile-arcs -ftest-coverage -DFEATURE_APPSTORE -DAPI=40 $applist_include_path -c $ut_source/appmgrintent_ut.c -o $appmgrintent_temp/appmgrintent_ut.o

gcc -m32 -O -g -Wall -DNeedFunctioPrototypes=1 -DFEATURE_CMAF -DFEATURE_OVERLAY_APP -Wmissing-prototypes -Wshadow -Wpointer-arith -fprofile-arcs -ftest-coverage -DFEATURE_APPSTORE $applist_include_path -c $ut_source/appmgrintent_stubs.c -o $appmgrintent_temp/appmgrintent_stubs.o

gcc -m32 -O -g -Wall -DNeedFunctioPrototypes=1 -DFEATURE_CMAF -Wmissing-prototypes -Wshadow -Wpointer-arith -fprofile-arcs -ftest-coverage $applist_include_path -c $ut_source/cmcf_systemutil_dlist.c -o $appmgrintent_temp/cmcf_systemutil_dlist.o

gcc -m32 -O -g -Wall -DNeedFunctioPrototypes=1 -DFEATURE_CMAF -Wmissing-prototypes -Wshadow -Wpointer-arith -fprofile-arcs -ftest-coverage $applist_include_path -c $ut_source/cmcf_systemutil_ctx.c -o $appmgrintent_temp/cmcf_systemutil_ctx.o

gcc -m32 -O -g -Wall -DNeedFunctioPrototypes=1 -DFEATURE_CMAF -Wmissing-prototypes -Wshadow -Wpointer-arith -fprofile-arcs -ftest-coverage $applist_include_path -c $ut_source/vws_json.c -o $appmgrintent_temp/vws_json.o

gcc -m32 -O -g -Wall -DNeedFunctioPrototypes=1 -DFEATURE_CMAF -Wmissing-prototypes -Wshadow -Wpointer-arith -fprofile-arcs -ftest-coverage $applist_include_path -c $ut_source/cmcf_systemutil_json.c -o $appmgrintent_temp/cmcf_systemutil_json.o
gcc -m32 -O -g -Wall -DNeedFunctioPrototypes=1 -DFEATURE_CMAF -Wmissing-prototypes -Wshadow -Wpointer-arith -fprofile-arcs -ftest-coverage $applist_include_path -c $ut_source/cjson.c -o $appmgrintent_temp/cjson.o
echo "generating libapplist.a ..."
ar rcsv $lib_appmgr_intent $appmgrintent_temp/*.o

echo "building applist unit test executable ..."
#gcc -m32 -O -g -Wall -DNeedFunctioPrototypes=1 -Wmissing-prototypes -Wshadow -Wpointer-arith -fprofile-arcs -ftest-coverage -static $ut_source/appmgrintent_ut_runner.c -L. -lappmgrintent -L$appmgrintent_temp -L$cunit_temp -L$libc_libarary -lcunit -o $ut_executable
gcc -m32 -O -g -Wall -DNeedFunctioPrototypes=1 -Wmissing-prototypes -Wshadow -Wpointer-arith -fprofile-arcs -ftest-coverage $ut_source/appmgrintent_ut_runner.c -L. -lappmgrintent -lm -L$appmgrintent_temp -L$cunit_temp -L$libc_libarary -lcunit -o $ut_executable


# run the executables
echo "executing applist unit test suit ..."
#gdb $ut_executable
cd $appmgrintent_temp
$ut_executable

if [ "$APPMGR_CODE_COVERAGE" == "on" ]; then
gcov $comp_source/appmgrintent.c
lcov -d $appmgrintent_temp/appmgrintent.gcda  -c -o $report/applist.info
genhtml $report/applist.info --output-directory $report
fi



