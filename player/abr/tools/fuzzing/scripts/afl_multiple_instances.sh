#!/bin/bash
# This script is launching multiple instances of an afl fuzzer binary
# AFL fuzzing tool requires CPUFREQ  settings to performance because the automatic frequency scaling by the Linux kernel doesn't work well with afl.You can also just tell afl to ignore the CPUFREQ setting:-  AFL_SKIP_CPUFREQ=1 

export AFL_SKIP_CPUFREQ=1

if [ $# -lt 4 ]; then
    printf "Usage: Provide fuzzer binary path, iteration number, number of instances, input directory location" "$(basename "$0")" >&2
    exit 64
fi

if [ "$AFL_HOME" = "" ]; then
  export AFL_HOME=$HOME/ABR/tools/fuzzing/afl-2.52b/
fi

if [ ! -f "${AFL_HOME}/afl-fuzz" ]; then
    echo "Can not find afl-fuzz"
    echo "Looked in ${AFL_HOME}"
    echo "Set AFL_HOME to change location"
    exit 1
fi

afl_fuzzer_binary=$1
multi_output=multi_output$2
number_of_instances=$3
input_dir=$4

processID=$(ps aux | sed -n /$afl_fuzzer_binary/p | grep -v sed)

if [ "${processID:-null}" = null ]; then
    if [ ! -d $multi_output ]; then
        mkdir $multi_output
        nohup  "${AFL_HOME}/afl-fuzz"  -M Fuzzer-master -i "$input_dir/"  -o "$multi_output"  -m 1000M -- $afl_fuzzer_binary - &
        for ((count=1; count<=$number_of_instances; count++))
        do 
           nohup  "${AFL_HOME}/afl-fuzz"  -S Fuzzer-slave$count -i "$input_dir/" -o "$multi_output"  -m 1000M -- $afl_fuzzer_binary - &
        done
    fi
else
    echo "AFL fuzzer is already running"
    exit 64
fi
"${AFL_HOME}/afl-whatsup"  $multi_output
echo "Command to see the status :- \"${AFL_HOME}/afl-whatsup\"  $multi_output "


