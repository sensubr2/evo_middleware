#!/bin/sh


append_to_baselines_to_remove()
{
    if [ ! -z $BASELINES_TO_REMOVE ] ; then
                 BASELINES_TO_REMOVE=$BASELINES_TO_REMOVE","
    fi
    BASELINES_TO_REMOVE=$BASELINES_TO_REMOVE$1
}

usage()
{
    echo "Usage: $0 -output <output_file> -env <env_name> -msl-bl <msl_baseline> [-gm-baseline <baseline>]"
    exit 1
}

CHK_ERR()
{
    err=$?
    if [ ! $err -eq 0 ] ; then
        echo "$0: LINE: $1 exit value is $err" > 2
        exit $err
    fi
}

# take in parameters
while [ $# -gt 0 ] ; do
    case $1 in
	-output)
	    shift
	    CS_FILE_NAME=$1
	    shift
	    ;;
	-env)
	    shift
	    ENV_NAME=$1
	    shift
	    ;;
	-msl-bl)
	    shift
	    MSL_BL=$1
	    shift
	    ;;
	-gm-baseline)
	    shift
	    GM_BASELINE=$1
	    shift
	    ;;
	-dunash-baseline)
	    shift
	    DUNASH_BASELINE=$1
	    shift
	    ;;
 	*)
	    if echo "$1" | fgrep "-" >/dev/null
		then
		echo "$0 Unsupported option <$1>"
	    fi
	    break
    esac
done

if [ -z $CS_FILE_NAME ] || [ -z $ENV_NAME ] ; then
    usage
fi

if [ -z $MSL_BL ] ; then
    usage
fi

#remove all old baselines
for bl in `cleartool lsstream -fmt %[found_bls]CXp ms_ro_MSL_BLD_config_spec@/vobs/XTV_PVOB | sed "s|baseline:||g" | sed "s|, |\n|g" | grep -v Media_Streamer_` ; do
    append_to_baselines_to_remove $bl    
done

cleartool rebase -view ms_ro_MSL_BLD_config_spec_dev -dbaseline $BASELINES_TO_REMOVE -complete

#start building the stream configuration 
echo GM_BASELINE=$GM_BASELINE

cleartool rebase -view ms_ro_MSL_BLD_config_spec_dev -baseline $MSL_BL@/vobs/CMS_INTEGRATION_PROJECTS -complete ; CHK_ERR $LINENO

if [ -z $GM_BASELINE ] ; then
    echo "NO gm was specified, taking default" 
else
    cleartool rebase -view ms_ro_MSL_BLD_config_spec_dev -baseline $GM_BASELINE@/vobs/DARWIN_INTEGRATION_PROJECTS -complete ; CHK_ERR $LINENO
fi

cleartool rebase -view ms_ro_MSL_BLD_config_spec_dev -baseline $DUNASH_BASELINE@/vobs/TOOLS_UTILITIES_PROJECTS -complete ; CHK_ERR $LINENO


# Start generating the config spec
# first add comment
echo "# NOTE: This is an auto generated config spec by MediaStreamer's create_cs_from_msl_bld.sh script." > $CS_FILE_NAME
echo "# NOTE: Config spec taken from view /view/$ENV_NAME" >> $CS_FILE_NAME
echo "" >> $CS_FILE_NAME

# This should later be replaced by data matching the stream in which we want to apply the config spec
echo "UCM_ID_PLACE_HOLDER" >> $CS_FILE_NAME

cleartool catcs -tag ms_ro_MSL_BLD_config_spec_dev | sed "s|\(^.*LATEST\)$|\1 -nocheckout|g" | sed "s|\(^.*\)mkbranch.*$|\1nocheckout|g" | tail -n +9 | grep -v Media_Streamer >> $CS_FILE_NAME ; CHK_ERR $LINENO

# This script cannot decide on the media streamer version. 
# That's why we grepped out the media streamer sections in the command above.
# To avoid forgetness, a place holder is added here. 
# This should be replaced with the entry from the config spec from the stream the user uses.
sed -i 's|end ucm|MEDIA_STREAMER_PLACE_HOLDER\n\nend ucm|' $CS_FILE_NAME

