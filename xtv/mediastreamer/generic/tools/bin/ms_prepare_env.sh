#!/bin/bash

# Description:
#
# This script generates two files that describe a clearcase environment (for a given stream):
#   - config_spec_tpl - a config spec describing the target. This file is "almost" a complete config spec. 
#     In fact it has two missing parts - one is the ucm stream identity and the other is the media 
#     streamer configuration. Both should be taken from the view on which the configuration is applied.
#   - changes.tar - a tar file containing all private files in the target stream.
#
# Depending on the first argument (see usage below), the files are either stored locally 
# (where the script runs from) or replace the matching files under the following path:
# /CMS_MEDIA_SERVICES/Media_Streamer/generic/tests/config_envs/[env_name]
#
# If the first argument is "check_in", then the script must run from a view containing the Media_Streamer.
#
# The target view (i.e .the view for which the configuration is created) is either given as a parameter or
# read interactively.
#

usage()
{
    echo "Usage: $0 <check_in | private | create_only> [env_name]"
}

CHK_ERR()
{
    err=$?
    if [ ! $err -eq 0 ] ; then
	echo "$0: LINE: $1 exit value is $err"
	exit $err
    fi
}

# script main starts here

# CHECK ARGUMENTS
if [ $# -gt 2 ] ; then
   usage
   exit 1
fi

if [ $# -eq 0 ] ; then
    mode=private
else
    mode=$1
    if [ $mode != "check_in" ] && [ $mode != "create_only" ] && [ $mode != "private" ] ; then
	usage
	exit 1
    fi
fi


# we later cd to another directory, so keep names of local files.
cs_file_name=$PWD/config_spec_tpl
tar_file_name=$PWD/changes_temp.tar
eclipsed_file_name=$PWD/eclipsed_files
lsstream_file_name=$PWD/lsstream_output

private_file_name=/tmp/private_files.$$
symlinks_file_name=/tmp/symlink_files.$$

#if we want to check in, we must be inside a view
if [ $mode = "check_in" ] || [ $mode = "private" ] ; then
    # make sure we are in a valid view
    cleartool lsview -cview > /dev/null 2> /dev/null ; CHK_ERR $LINENO
    if [ $? -ne 0 ] ; then
        echo "$0: running with check_in option must be done from inside a view"
        exit 1
    else
	vobs_dir=`echo $PWD | grep -o .*vobs`
    fi
fi

# ms bin folder under clearcase
tools_bin=$vobs_dir/CMS_MEDIA_SERVICES/Media_Streamer/generic/tools/bin 

# figure out target environment
if [ $# -lt 2 ] ; then
    # get environment name from user
    source $tools_bin/ms_choose_env.sh env_name
else
    # number of arguments must be 2. Last argument is expected to be the view.
    env_name=$2
fi

# start the target view and quit on failure
$tools_bin/ms_check_start_view.sh $env_name ; CHK_ERR $LINENO

# go to the target view 
cd /view/$env_name/vobs  ; CHK_ERR $LINENO

# copy lsstream output. This is important in order to retrieve the stream configuration if stream was damaged.
cleartool lsstream -l > $lsstream_file_name

# Start generating the config spec
# first add comment
echo "# NOTE: This is an auto generated config spec by MediaStreamer's ms_prepare_env.sh script." > $cs_file_name  ; CHK_ERR $LINENO
echo "# NOTE: Config spec taken from view /view/$env_name" >> $cs_file_name
echo "" >> $cs_file_name

# This should later be replaced by data matching the stream in which we want to apply the config spec
echo "UCM_ID_PLACE_HOLDER" >> $cs_file_name

# copy the config spec removing the mkbranch rules and adding nocheckout rules. 
#Also remove the first lines which contain the view identity.
cleartool catcs | sed "s|\(^.*LATEST\)$|\1 -nocheckout|g" | sed "s|\(^.*\)mkbranch.*$|\1nocheckout|g" | tail +9 | grep -v Media_Streamer >> $cs_file_name  ; CHK_ERR $LINENO

# This script cannot decide on the media streamer version. 
# That's why we grepped out the media streamer sections in the command above.
# To avoid forgetness, a place holder is added here. 
# This should be replaced with the entry from the config spec from the stream the user uses.
sed -i 's|end ucm|MEDIA_STREAMER_PLACE_HOLDER\n\nend ucm|' $cs_file_name ; CHK_ERR $LINENO

# Create list of eclipsed files.
# cut only file names without the "file element" at the beginning 
# or the "@@ [[eclipsed]" at the end
cat /dev/null >> $eclipsed_file_name  ; CHK_ERR $LINENO # file must exist, even if empty
$tools_bin/find_eclipsed | cut -d " " -f 3- | cut -d "@" -f 1 | tr -d " " | sed "s|/view/$env_name/vobs/\(.*\)|\1|g" >  $eclipsed_file_name  ; CHK_ERR $LINENO

# Create list of private files.
cleartool lsprivate | grep requires_private_copy | sed 's|\.requires_private_copy||' | sed "s|/view/$env_name/vobs/\(.*\)|\1|g" > $private_file_name ; CHK_ERR $LINENO

# create list of symlinks
cleartool lsprivate | grep requires_sym_link | sed 's|\.requires_sym_link||'  | sed "s|/view/$env_name/vobs/\(.*\)|\1|g" > $symlinks_file_name ; CHK_ERR $LINENO

# create a tar consisting of all required files (eclipsed, privates and symlinks)

# create empty tar and push all files into
tar cfT $tar_file_name /dev/null ; CHK_ERR $LINENO
for file in `cat $eclipsed_file_name && cat $private_file_name && cat $symlinks_file_name` ;
do
  tar rf $tar_file_name $file ; CHK_ERR $LINENO
done

# remove temp files
rm -f $private_file_name $symlinks_file_name ; CHK_ERR $LINENO

#check files in if requested
if [ $mode = "private" ] ; then
    cur_view=`cleartool lsview -s -cview`
    cd /view/$cur_view/vobs ; CHK_ERR $LINENO
    
    if [ ! -d $vobs_dir/CMS_MEDIA_SERVICES/Media_Streamer/generic/tools/config_envs/$env_name ] ; then
	mkdir $vobs_dir/CMS_MEDIA_SERVICES/Media_Streamer/generic/tools/config_envs/$env_name
    fi

    target_tar_txt=$vobs_dir/CMS_MEDIA_SERVICES/Media_Streamer/generic/tools/config_envs/$env_name/changes.tar.txt
    target_cs=$vobs_dir/CMS_MEDIA_SERVICES/Media_Streamer/generic/tools/config_envs/$env_name/config_spec_tpl
    target_eclipsed=$vobs_dir/CMS_MEDIA_SERVICES/Media_Streamer/generic/tools/config_envs/$env_name/eclipsed_files
    target_lsstream=$vobs_dir/CMS_MEDIA_SERVICES/Media_Streamer/generic/tools/config_envs/$env_name/lsstream
 
    cleartool co -nc $target_tar_txt 2>/dev/null
    cleartool co -nc $target_cs 2>/dev/null
    cleartool co -nc $target_eclipsed 2>/dev/null
    cleartool co -nc $target_lsstream 2>/dev/null

    tar_to_text_convertor.sh -tar_to_text $tar_file_name $target_tar_txt ; CHK_ERR $LINENO
    /bin/mv -f $cs_file_name $target_cs ; CHK_ERR $LINENO
    /bin/mv -f $eclipsed_file_name $target_eclipsed ; CHK_ERR $LINEN
    /bin/mv -f $lsstream_file_name $target_lsstream ; CHK_ERR $LINENO

elif [ $mode = "check_in" ] ; then

    cur_view=`cleartool lsview -s -cview`
    cd /view/$cur_view/vobs ; CHK_ERR $LINENO

    target_tar_txt=$vobs_dir/CMS_MEDIA_SERVICES/Media_Streamer/generic/tools/config_envs/$env_name/changes.tar.txt
    target_cs=$vobs_dir/CMS_MEDIA_SERVICES/Media_Streamer/generic/tools/config_envs/$env_name/config_spec_tpl
    target_eclipsed=$vobs_dir/CMS_MEDIA_SERVICES/Media_Streamer/generic/tools/config_envs/$env_name/eclipsed_files
    target_lsstream=$vobs_dir/CMS_MEDIA_SERVICES/Media_Streamer/generic/tools/config_envs/$env_name/lsstream

    cleartool co -nc $target_tar_txt ; CHK_ERR $LINENO
    cleartool co -nc $target_cs ; CHK_ERR $LINENO
    cleartool co -nc $target_eclipsed ; CHK_ERR $LINENO
    cleartool co -nc $target_lsstream ; CHK_ERR $LINENO

    tar_to_text_convertor.sh -tar_to_text $tar_file_name $target_tar_txt ; CHK_ERR $LINENO
    /bin/mv -f $cs_file_name $target_cs ; CHK_ERR $LINENO
    /bin/mv -f $eclipsed_file_name $target_eclipsed ; CHK_ERR $LINENO
    /bin/mv -f $lsstream_file_name $target_lsstream ; CHK_ERR $LINENO

    cleartool ci -identical -nc $target_tar_txt ; CHK_ERR $LINENO
    cleartool ci -identical -nc $target_cs ; CHK_ERR $LINENO
    cleartool ci -identical -nc $target_eclipsed ; CHK_ERR $LINENO
    cleartool ci -identical -nc $target_lsstream ; CHK_ERR $LINENO

fi
