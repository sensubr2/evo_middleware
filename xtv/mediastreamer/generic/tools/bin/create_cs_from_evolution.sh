#!/bin/sh

usage()
{
    echo "Usage: $0 -output <output_file> -env <env_name> [-llt-baseline <baseline>]"
    echo "Example for llt-baseline:"
    echo "    LLT_BLD_020_LLT_Main_Int"
    echo "If -llt-baseline wasn't specified, it will use the latest LLT_BLD baseline"
    echo "llt baselines are in XTV_PVOB (latset is found in LLT_Main_Int@/vobs/XTV_PVOB)"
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
	-llt-baseline)
	    shift
	    LLT_BASELINE=$1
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

if [ -z $LLT_BASELINE ] ; then
    LLT_BASELINE=`cleartool lsstream -fmt "%[latest_bls]Np" LLT_Main_Int@/vobs/XTV_PVOB | grep LLT_BLD`
fi
echo LLT_BASELINE=$LLT_BASELINE
cleartool rebase -view ms_ro_LLT_Main -baseline $LLT_BASELINE@/vobs/XTV_PVOB -complete ; CHK_ERR $LINENO


# Start generating the config spec
# first add comment
echo "# NOTE: This is an auto generated config spec by MediaStreamer's create_cs_from_evolution.sh script." > $CS_FILE_NAME
echo "# NOTE: Config spec taken from view /view/$ENV_NAME" >> $CS_FILE_NAME
echo "" >> $CS_FILE_NAME

# This should later be replaced by data matching the stream in which we want to apply the config spec
echo "UCM_ID_PLACE_HOLDER" >> $CS_FILE_NAME

cleartool catcs -tag ms_ro_LLT_Main | sed "s|\(^.*LATEST\)$|\1 -nocheckout|g" | sed "s|\(^.*\)mkbranch.*$|\1nocheckout|g" | tail -n +9 | grep -v Media_Streamer >> $CS_FILE_NAME ; CHK_ERR $LINENO

sed -i 's|# Component selection rules...|&\n\nelement \"[b4ad76ea5e3549349d6a711cc75002b7=/vobs/SYSTEM_BIN]/CUnit-2.0-2/...\" CUNIT2.1.0_CUnit-2.1.0_MAIN_Int -nocheckout|' $CS_FILE_NAME

# This script cannot decide on the media streamer version. 
# That's why we grepped out the media streamer sections in the command above.
# To avoid forgetness, a place holder is added here. 
# This should be replaced with the entry from the config spec from the stream the user uses.
sed -i 's|end ucm|MEDIA_STREAMER_PLACE_HOLDER\n\nend ucm|' $CS_FILE_NAME
