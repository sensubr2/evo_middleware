#!/bin/bash


usage()
{
    echo "Usage: $0 [env_name]"
}

CHK_ERR()
{
    err=$?
    if [ ! $err -eq 0 ] ; then
	echo "$0: LINE: $1 exit value is $err"
	exit $err
    fi
}


# helper function 
ReadYOrN()
{
    prompt=$1
    default=$2

    if [ "$default" = "y" ] || [ "$default" = "n" ] ; then
	if [ ! -z "$prompt" ] ; then
	    echo -n "$prompt [$default] "
	fi
	read ans
	while [ "$ans" != "y" ] && [ "$ans" != "n" ] && [ ! -z "$ans" ] ; do
	    echo -n "Please enter y/n [$default] "	
	    read ans
	done
	if [ -z "$ans" ] ; then
	    ans=$default
	fi	
    else
	if [ ! -z "$prompt" ] ; then
	    echo -n "$prompt"
	fi
	read ans
	while [ "$ans" != "y" ] && [ "$ans" != "n" ] ; do
	    echo -n "Please enter y/n "	    
	    read ans
	done
    fi

    if [ $ans = "y" ] ; then 
	return 1
    else
	return 0
    fi
}

# script main starts here

# CHECK ARGUMENTS
if [ $# -gt 1 ] ; then
   usage
   exit 1
fi

# make sure we are in a valid view
cleartool lsview -cview > /dev/null 2> /dev/null
if [ $? -ne 0 ] ; then
    echo "Script must run from a valid view"
    exit 1
fi

# check if it's a dynamic or snapshot view
cleartool lsview -properties -full -cview | grep -q "Properties: snapshot"
if [ $? -eq 0 ] ; then
    echo "View is a snapshot view"
    view_type="snapshot"
else
    echo "View is a dynamic view"
    view_type="dynamic"
fi

# set vobs_dir
vobs_dir=`echo $PWD | grep -o .*vobs`  ; CHK_ERR $LINENO

# Get environment name
if [ $# == 0 ] ; then
    # get environment name from user. The environment is put into the "env_name" variable.
    source ./ms_choose_env.sh env_name
else
    # Expecting 1 argument which is the environment
    env_name=$1
fi

# Now that we should have the environment name in 'env_name',
# Check that we have such an environment in clearcase in the
# config_envs directory
if [ ! -d $vobs_dir/CMS_MEDIA_SERVICES/Media_Streamer/generic/tools/config_envs/$env_name ] ; then
    echo "$0: $env_name does not appear in the list of environments. This is concluded from the fact that the following directory does not exist:"
    echo "$vobs_dir/CMS_MEDIA_SERVICES/Media_Streamer/generic/tools/config_envs/$env_name"
    exit 1
fi

#safety mechanism: check not doing by mistake ms_change_cs from *Env view
if [ ! -z `cleartool lsview -s -cview | grep Env$` ] ; then
    echo "WARNING: You are trying to change the config spec of what seems to be an *Env* view"
    ReadYOrN "Are you SURE you want to change the config spec of this view? (y/n) " "n"  ; CHK_ERR $LINENO
fi


# Build and apply config spec for the enrironment. Steps are:
# - copy the config spec template from the environment into a copy in /tmp/new_cs.$$
# - replace UCM_ID_PLACE_HOLDER with the first two lines of the current config spec.
# - replace MEDIA_STREAMER_PLACE_HOLDER with the media streamer configuration in the current config spec.

# Not sure why this is required.
cleartool setcs -stream  ; CHK_ERR $LINENO
    
# copy config spec template into /tmp/new_spec.$$$
cs_tpl=$vobs_dir/CMS_MEDIA_SERVICES/Media_Streamer/generic/tools/config_envs/$env_name/config_spec_tpl  ; CHK_ERR $LINENO

if [ ! -f $cs_tpl ] ; then
    echo "$cs_tpl does not exist"
    exit 1
fi

# save original config spec
cleartool catcs > ./ms_change_cs_orig ; CHK_ERR $LINENO

# Take the identity from the original config spec
head -n 2 ./ms_change_cs_orig > ./ucm_id ; CHK_ERR $LINENO

# take the rules for Media_Streamer from the original config spec
grep "Media_Streamer/" ./ms_change_cs_orig > ./media_streamer_config ; CHK_ERR $LINENO

# create new spec
sed '/UCM_ID_PLACE_HOLDER/ r ./ucm_id' $cs_tpl | grep -v UCM_ID_PLACE_HOLDER | sed '/MEDIA_STREAMER_PLACE_HOLDER/ r ./media_streamer_config' | grep -v MEDIA_STREAMER_PLACE_HOLDER > ./new_spec ; CHK_ERR $LINENO

# for snapshot view, add loadrules
if [ "$view_type" == "snapshot" ] ; then
    loadrules_file=$vobs_dir/CMS_MEDIA_SERVICES/Media_Streamer/generic/tools/config_envs/$env_name/loadrules
    if [ ! -f $loadrules_file ] ; then
	echo "$loadrules_file does not exist"
	exit 1
    fi
    cat $loadrules_file >> ./new_spec
fi

# set the config spec in the view
cleartool setcs ./new_spec ; CHK_ERR $LINENO

# remove tmp files
rm -f ./ms_change_cs_orig ./ucm_id  ./media_streamer_config ./new_spec ; CHK_ERR $LINENO

echo "Copying private files (eclipses,privates,symlinks,etc)...."
$vobs_dir/CMS_MEDIA_SERVICES/Media_Streamer/generic/tools/bin/copy_env_privates.sh $env_name; CHK_ERR $LINENO

echo "$0: completed"
