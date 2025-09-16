#!/bin/sh

#the purpose of this script is to make calling "labrat_cmd.exe" a simple task independently of where you have compiled your HOST-Build and indepenetly of what flags you have used (upc/gpvr, little/big endian, debug\release...). 
#All you need (is love) to do is to pass the following args while calling this script:
#1) ip of the STB (this is a requirement of labrat_cmd.exe)
#2) the name of the lrs you want to run through Labrat (eg /Regression/QuickLive.lrs)
#3) where to put labrat reports
#4) VIEW_ROOT, labrat runs on mono which is binary file in the CC-view. VIEW_ROOT includes /vobs e.g. "/view/rbrook_view_name/vobs"

#need to use getopt
NumOfArgs=5
if [ $# -ne $NumOfArgs ];then
	echo ""
	echo "Error: Invalid Argument Count ($# instead of $NumOfArgs): $@"
	echo "Usage: labrat_cmd.sh StbIp PathToLrsUnderTests ReportDir ViewRoot"
	echo ""
	exit 1
fi

STB_IP=$1
LRS_RELATIVE_PATH=$2
report_dir=$3
VIEW_ROOT=$4
BUILD_ROOT=$5

#LRS_FULL_PATH holds the path to lrs (/tests is being copied during the build)
LRS_FULL_PATH=$VIEW_ROOT/CMS_INTEGRATION/msa/build/integration/msl/tests/$LRS_RELATIVE_PATH

cd $BUILD_ROOT/labrat/bin/linux
if [ "$?" == "0" ];then
	#inform the system where to find the dll of labrat
	#if labrat fails to load its dll(s) it might be a compitability problem between 64bit and 32bit processors
	export LD_LIBRARY_PATH=`pwd`:$LD_LIBRARY_PATH

	# add mono path (from ClearCase) to $PATH
	#removed because we use mono from build instead of clear-case-view
	
	#show mono version
	set +x
	echo "#=========== mono version ==========#"
	which mono
	mono -V
	echo "#===================================#"
	set -x
	
	#run labrat test
	$BUILD_ROOT/automation/mono-32bit/bin/mono ./labrat_cmd.exe -ip $STB_IP -p 30000 -r $report_dir $LRS_FULL_PATH 
else
	echo "-- cd to labrat_cmd.exe dir has failed! --"
	exit 1
fi
exit $?
	
	#call MSL_SRV_UTIL_PrintString with the string "ABZZ99CD12" to sinal CI to get the log
	LRS_FULL_PATH=$VIEW_ROOT/CMS_INTEGRATION/msa/build/integration/msl/tests/Common/signal_end_of_test_to_CI.lrs
	$VIEW_ROOT/SYSTEM_BIN/mono/mono_2.10.2/bin/mono ./labrat_cmd.exe -ip $STB_IP -p 30000 -r $LOG_DEST_DIR $LRS_FULL_PATH
	
