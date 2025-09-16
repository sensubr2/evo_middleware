#!/bin/bash

# NOTE:  This script must be envoked using the "source" bash command.

# Allows user to choose an environment.
# The name of the environment will be set into the first argument ($1) passed to the script.
# Example, if the script is called using "source ms_choose_env.sh env_name", then the output 
# (environment name) shall be set into env_name

if [ ! $# -eq 1 ] ; then
    echo "Usage: source $0 out_param_name"
    exit 1
fi

i=1
envs_dir=`echo $PWD | grep -o .*vobs`/CMS_MEDIA_SERVICES/Media_Streamer/generic/tools/config_envs 
envs=`ls $envs_dir`
for env in $envs
do
  options[$i]=$env
  i=$(($i+1))
done

echo "Choose option:"
i=1
while [ $i -le ${#options[*]} ] ; do
    echo "$i: set read-only components according to ${options[$i]}"
    i=$(($i+1))
done

read option_num
nodigits="$(echo $option_num | sed 's/[[:digit:]]//g')"
while [ -z $option_num ] || [ ! -z $nodigits ] || [ $option_num -lt 1 ] || [ $option_num -gt ${#options[*]} ] ; do 
    echo "\"$option_num\" is not valid, please answer enter a valid option"
    read option_num
    nodigits="$(echo $option_num | sed 's/[[:digit:]]//g')"
done

eval $1=${options[$option_num]}
echo "Chosen environment: ${options[$option_num]}"
