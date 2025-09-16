#!/bin/sh

if [ -z "$SCRIPTS_DIR" ] ; then
    SCRIPTS_DIR=.
fi

source $SCRIPTS_DIR/common.sh #for ReadYOrN
source $STB_MAP_FILE

Usage()
{
    echo "Usage: [-stb-type type] [-by-option num] [-by-index num] [-silent] [-do-not-save-as-default]"
    echo -e "   -stb-type\t\tlimits the list only to those matching the given stb type"
    echo -e "   -by-option\t\tUsed with -stb_type and with -silent to automatically"
    echo -e "             \t\tselect the given option from the limited list"
    echo -e "   -by-index\t\tUsed to select a given index from the complete list of STB"
    echo -e "   -silent\t\tnon interactive mode."
    echo -e "   -do-not-save-as-default\tWill not ask if to save the chosen STB for the user."
    echo -e "   Note that the list is available at $STB_MAP_FILE "
    echo -e "   Note that this script has to be source so that the calling script will"
    echo -e "   get as an out parameter STB_INDEX, STB_IP, STB_RPC, etc."
    exit 1
}

BY_OPTION=""
BY_INDEX=""
SILENT=""
DO_NOT_SAVE_AS_DEFAULT=""

# take in parameters
while [ $# -gt 0 ] ; do
    case $1 in
	-stb-type)
	    shift
	    STB_TYPE=$1
	    shift
	    ;;
	-by-option)
	    shift
	    BY_OPTION=$1
	    shift
	    ;;
	-by-index)
	    shift
	    BY_INDEX=$1
	    shift
	    ;;
	-silent)
	    shift
	    SILENT="yes"
	    ;;
	-do-not-save-as-default)
	    shift
	    DO_NOT_SAVE_AS_DEFAULT="yes"
	    ;;
	*)
	    if echo "$1" | fgrep "-" >/dev/null 
		then
		echo "$0 Unsupported option <$1>"
	    fi
	    Usage
	    exit
	    break
    esac
done

index=""



SelectFromOptions()
{
    local option_num=$1
    local options # array of indexes of the stb map (according to selection).
   
    # if index was not found and we are working interactive, ask the user
    if [ -z "$SILENT" ] ; then
	echo "Choose STB:"
    fi
    i=1 # must start from one (see stb_map.sh)
    j=1 # index of subset of options
    while [ $i -le ${#STBs[*]} ] ; do
    # if type not speicified or stb type matches requested type, then offer option
	if [ -z "$STB_TYPE" ] || [ ${STBsType[$i]} = "$STB_TYPE" ] ; then 
	    if [ -z "$SILENT" ] ; then		
		cd $SCRIPTS_DIR 
		status=`./list_owners.sh | grep ${STBsIP[$i]} | sed 's|.*locked by \(.*\)since.*|\1|' | sed 's|.*free|free|g' | tr -d [:space:]`
		cd - > /dev/null
		echo "$j: ${STBs[$i]} ($status)"
	    fi
	    options[$j]=$i
	    ((j++))
	fi
	((i++))
    done
    
    # if we are interactive - get the option from the user.
    if [ -z "$SILENT" ] ; then
	read option_num
	nodigits="$(echo $option_num | sed 's/[[:digit:]]//g')"
	while [ -z $option_num ] || [ ! -z $nodigits ] || [ $option_num -lt 1 ] || [ $option_num -gt ${#STBs[*]} ] ; do 
	    echo "\"$option_num\" is not valid, please answer enter a valid option"
	    read option_num
	    nodigits="$(echo $option_num | sed 's/[[:digit:]]//g')"
	done
    fi
    
    # result of the function is index.
    index=${options[$option_num]}
}

# main code start

if [ ! -z "$BY_INDEX" ] ; then
    index=$BY_INDEX
elif [ ! -z "$BY_OPTION" ] ; then
    SelectFromOptions $BY_OPTION

elif [ ! -z "$STB_TYPE" ] && [ -f ~/.stb_map_$STB_TYPE ] ; then     # if stb_type is given and the user has a 
                                                                    # chosen stb in his/her home directory
    # find the user's favorite STB name
    stb_name=`cat ~/.stb_map_$STB_TYPE`
    i=1

    # find the params of that STB
    while [ $i -le ${#STBs[*]} ] ; do
    	if [ "${STBs[$i]}" = "$stb_name" ] ; then 
	    index=$i
	fi
	((i++))
    done
    if [ -z "$index" ] ; then
	echo "Could not find your stb $stb_name. Check ~/.stb_map_$STB_TYPE"
	echo "rm -f ~/.stb_map_$STB_TYPE"
	rm -f ~/.stb_map_$STB_TYPE
    else
	echo "Choosing your default STB: $stb_name according to ~/.stb_map_$STB_TYPE"
    fi

elif [ -z "$SILENT" ] ; then # choose interactively
    SelectFromOptions
fi

if [ ! -z "$index" ] ; then
    STB_INDEX=$index
    STB_NAME=${STBs[$index]}
    STB_IP=${STBsIP[$index]}
    STB_RPC=${STBsRPC[$index]}
    STB_RPC_PORT=${STBsRPCPort[$index]}
    STB_DRIVER=${STBsDriverVersion[$index]}
    STB_MSL_STREAM_CFG=${STBsMslStreamsConfig[$index]}
    echo "selected $STB_NAME IP:$STB_IP RPC:$STB_RPC RPC_PORT:$STB_RPC_PORT Index:$STB_INDEX"
else
    echo "not selecting STB"
    STB_INDEX=""
fi

# if we are interactive ask the user if this is always his first choice.
if [ -z "$DO_NOT_SAVE_AS_DEFAULT" ] ; then
    if [ -z "$SILENT" ] && [ -z "$BY_OPTION" ] && [ -z "$BY_INDEX" ] ; then
	if [ ! -f ~/.stb_map_$STB_TYPE ] ; then
	    ReadYOrN "Would you like to this STB to always be your $STB_TYPE first preference?" "n"
	    if [ $? -eq 1 ] ; then
	    echo ${STBs[$index]} > ~/.stb_map_$STB_TYPE
	    fi
	fi
    fi
fi


