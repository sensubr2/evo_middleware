#!/bin/sh

cd ../..
PWD=`pwd`

if [ ! -z "`set | grep -i linux`" ] ; then # linux platform
    
    make NDS_BUILD_ROOT=$PWD NDS_PLATFORM=PHI_STM_ST20_OS20_GNS_01 NDS_PROJECT=dummy_ms_test NDS_LINT=xml MS_WARNINGS_AS_ERRORS=true NDS_BUILD_TYPE:=debug NDS_CODE_ORIGIN:=TI LINT_EXEC_PATH:=/users/softlib/LINUX/lint8 LINT_EXEC:=flint

    res=$?
    
    if [ $res -eq 0 ] ; then
	echo "pass">cruise/ms_lint/0.txt
	cat lint/mediastreamer.lint.xml | grep "^<issue" | sed 's|number=\"[0-9]\+\" ||g'
	echo 
	echo "------------------------"
	echo " Total of `cat lint/mediastreamer.lint.xml | grep "^<issue" | wc -l` Lint issues"
	echo "------------------------"
    else
	echo "fail">cruise/ms_lint/1.txt	
    fi
    
else # running on windows platform
    if [ -z "`subst | grep -i ^T`" ] && [ -z "`NET USE | grep -i ' T:'`" ]; then
	echo "Mapping drive T to ilstore packages"
	subst T: \\\\ilstore\\packages
    else
	if [ -z "`subst | grep -i ^T | grep -i '\\\\ilstore\\\\packages'`" ] && 
	    [ -z "`NET USE | grep -i ' T:' | grep -i '\\\\ilstore\\\\packages'`" ] ; then
	    echo "Drive T is already mapped to something else, cannot run lint"
	    echo "fail">/cygdrive/c/fusion/cruise/ms_lint/1.txt
	    exit 1
	fi     
    fi

    # mount windows vobs just in case
    ./scripts/mediastreamer/mount_win_vobs.sh 2>1 1>/dev/null
    
    # (if needed) create the exec directory for cruise. Cruise control files will be in this directory.
    mkdir -p /cygdrive/c/fusion/cruise/ms_lint

    # clean old files from this dir
    rm -f /cygdrive/c/fusion/cruise/ms_lint/* 

    BUILD5=media_streamer_compilation_for_st_with_pc_lint
    make NDS_BUILD_ROOT=c:/fusion/build/dummy_ms_test NDS_PLATFORM=PHI_STM_ST20_OS20_GNS_01 NDS_PROJECT=dummy_ms_test NDS_LINT=xml MS_WARNINGS_AS_ERRORS=true NDS_BUILD_TYPE:=debug NDS_CODE_ORIGIN:=TI 
    
    res=$?

    if [ $res -eq 0 ] ; then
	echo "pass">/cygdrive/c/fusion/cruise/ms_lint/0.txt
	/cygdrive/c/Program\ Files/Internet\ Explorer/IEXPLORE.EXE file:///C:/fusion/build/dummy_ms_test/lint/mediastreamer.lint.xml# &
    else
	echo "fail">/cygdrive/c/fusion/cruise/ms_lint/1.txt	
    fi
fi
exit $res


