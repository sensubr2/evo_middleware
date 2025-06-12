#!/bin/bash

ulimit -c unlimited
file_list=

function initialize_test_environment 
{
    make clean
    rm -rf output results
    mkdir -p output results results/packet_order
    make all 
    if [ $? -ne 0 ]; then
	    echo -en '\E[0;31m'"code doesn't compile"
	    tput sgr0
	    exit 1
    fi    
    printf "%50s, %10s:%10s, %15s %30s %s\n\n" filename shim_seek ff_seek md5sum "duration shim:ff" "peak_mem shim:ff">> results/final_results 
}


function test_stream 
{
    echo
    echo
	echo "Testing on stream $1";
	echo "Running our NDS parser, (NOT TESTING SEEK )"
    rm -f *core* output/* ./m_* ./shim_1 ./ff_1
	valgrind --tool=massif --massif-out-file=m_shim ./parser.out $1 2> shim > shim_1
    if [ -f vgcore* ]; then
        echo "Our Parser crashed on file : $1" >> results/crashed_file_list
        shim_seek_count="crashed"
        shim_duration=0
    else
        shim_seek_count=`grep -icn "seeking_to" shim_1`
        shim_duration=`grep -i "duration_in_msecs" shim | cut -d " "   -f2`
        shim_peak_mem=`ms_print m_shim | grep -i "\^"  | cut -d "^" -f1`
    fi   

    echo "Running FFMPEG parser, (NOT TESTING SEEK )"
    rm -f *core*
	valgrind --tool=massif --massif-out-file=./m_ff ./parser_ff.out $1  2> ff > ff_1
    if [ -f vgcore* ]; then
        echo "ffmpeg Parser crashed on file : $1" >> results/crashed_file_list
        ff_seek_count="crashed"
        ff_duration=0
    else
        ff_seek_count=`grep -icn "seeking_to" ff_1`
        ff_duration=`grep -i "duration_in_msecs" ff | cut -d " "   -f2`
        ff_peak_mem=`ms_print m_ff | grep -i "\^" | cut -d "^" -f1`
    fi   

	SUM_FF=`md5sum output/*_ff | cut -d " " -f1`
	SUM_SHIM=`md5sum output/*_shim | cut -d " " -f1`

    echo "SHIM"
    echo "$SUM_FF" 
    echo "ffmpeg"
    echo "$SUM_SHIM" 

    md5_status=
	if [ "$SUM_FF" == "$SUM_SHIM" ]; then
		echo -en '\E[0;32m'"MD5 sum match for stream $1";echo
        md5_status="match"
	else
		echo -en '\E[0;31m'"MD5 sum mismatch for stream $1";echo;
        echo "$1" >> results/md5sum_failed_files
        md5_status="mismatch"
	fi

    mem_string="$shim_peak_mem:$ff_peak_mem"
    duration_string="$shim_duration:$ff_duration"
    echo $mem_string
    filename=`basename $1 | cut -c1-25` 
    printf "%50s, %8s, %8s,  %40s %s \n"          $filename "$shim_seek_count" "$ff_seek_count" $duration_string $mem_string
    printf "%50s, %8s:%8s,  %15s %30s  %s    \n" $filename "$shim_seek_count" "$ff_seek_count" "$md5_status" $duration_string $mem_string  >> results/final_results

    mv shim results/packet_order/shim_$filename
    mv ff results/packet_order/ff_$filename
	tput sgr0
    rm -f output/*
	return 0;
}

function get_list_of_files_in_folder 
{
    file_list=" "
    if [ ! -d $1 ]; then
        echo "folder '$1' doesn't exist "
        exit 1
    fi
    for filename in `ls $1`
    do
        file_list="$file_list $1/$filename"
    done
    return 0
}

function get_list_of_files_in_list 
{
    file_list=" "
    if [ ! -f $1 ]; then
        echo "file '$1' doesn't exist "
        exit 1
    fi
    for filename in `cat $1`
    do
        file_list="$file_list $filename"
    done
    return 0
}

initialize_test_environment 

list_of_files=
while getopts "l:d:f:" OPTION; do
    case "$OPTION" in
        l) 
            get_list_of_files_in_list $OPTARG
            list_of_files="$list_of_files $file_list"
            ;;
        d) 
            get_list_of_files_in_folder $OPTARG
            list_of_files="$list_of_files $file_list"
            ;; 
        f) 
            list_of_files="$list_of_files $OPTARG"
            ;;
        *)
            echo "unrecognized options $OPTION"
            ;;
    esac
done

for filename in $list_of_files 
do
        test_stream $filename
done
