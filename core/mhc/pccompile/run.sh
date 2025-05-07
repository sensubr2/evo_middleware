#!/bin/bash

rm -fr mhc_*
rm -fr *.txt
rm -fr makefile
rm -fr ../mhc/port/fusion/mhc_test.cfg
rm -fr ../mhc/port/evolution/mhc_test.cfg
rm -rf CodeCoverage*

platform=`uname -s | grep -ic "CYGWIN"`

gcov_output=0;

while getopts "g" opt;
do
    case $opt in
        g)
            echo "GCOV build";
            gcov_output=1;
            ;;
    esac
done

# Copy MHC test configuration
cp ../mhc/test/config/mhc_test.cfg ../mhc/port/fusion/mhc_test.cfg
cp ../mhc/test/config/mhc_test.cfg ../mhc/port/evolution/mhc_test.cfg

environment[0]='EVOLUTION'
environment[1]='FUSION'

# Build for FUSION system to enable SFM mock
if [[ $platform == 1 ]]
then
    if [[ $gcov_output == 0 ]]
    then
        cp Makefiles/MAIN_makefile makefile
    else
        cp Makefiles/MAIN_GCOV_makefile makefile
    fi
    filename=mhc.exe;
else
    if [[ $gcov_output == 0 ]]
    then
        cp Makefiles/LINUX_makefile makefile
    else
        cp Makefiles/LINUX_GCOV_makefile makefile
    fi
    filename=mhc;
fi

for ((i=0; i<2;i++))
do
    rm -fr objects/*
    # Second iteration to be run for fusion build system
    export NDS_BUILD_SYSTEM="${environment[$i]}"
    echo "Build profile: $NDS_BUILD_SYSTEM"

    echo "################## 1. BUILDING IN PROGRESS [${environment[$i]}] ################";
    make > build_summary_${environment[$i]}.txt 2>&1
    echo "################## 2. BUILD COMPLETE ################";

    if [ -f $filename ];
    then
        mv $filename mhc_${environment[$i]}.exe;
        app_filename=mhc_${environment[$i]}.exe;

        echo "############### 3. RUNNING TESTS [${environment[$i]}] ##################";
        ./$app_filename > log_${environment[$i]}.txt;
        grep -r "Number of tests failed:" log_${environment[$i]}.txt;

        echo "Copying results in NDS/suite-Results-${environment[$i]}.xml !!!";
        mv NDS/suite-Results.xml NDS/suite-Results-${environment[$i]}.xml;

        echo "############### 4. TESTS COMPLETE ##################";
    else
        echo "File $filename does not Exit."
    exit
    fi

    if [[ $gcov_output == 1 ]]
    then
        lcov -t "MHC CODE COVERAGE REPORT" -o code_coverage_${environment[$i]}.info -c -d objects/. -b ./../pccompile/
        genhtml -o CodeCoverage_${environment[$i]}_Report code_coverage_${environment[$i]}.info
    fi

done


