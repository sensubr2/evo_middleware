#!/bin/sh

# $1 = file name

Usage()
{ 
    echo "Usage: $0 <log name> <connection_in_hex> [options]"
    echo "Options:"
    echo "-c connection (in hex). E.g. -c a. Mutually exclusive with -o"
    echo "-n add line numbers"
    echo "-o list open connections. Mutually exclusive with -c"

    exit 1

}

if [ $# -lt 1 ] ; then
    Usage
fi

log_name=$1
shift

if [ ! -f $log_name ] ; then
    echo $0: cannot open $log_name
    exit 1
fi

list_connections=false
specific_connection=false
hexcon=""
deccon=""

#while getopts "m:b:S:g:sc" opt; do
while getopts "c:no" opt; do
  case $opt in
      n)
	  print_line_numbers="true"
	  ;;
      c)	  
	  hexcon=$OPTARG
	  let deccon=0x$hexcon
	  specific_connection=true
	  ;;
      o)
	  list_connections=true
	  ;;
      :)
	  echo "Option -$OPTARG requires an argument." >&2
	  exit 1
	  ;;
  esac
done

if [ $specific_connection = "true" ] && [ $list_connections = true ] ; then
    echo -o and -c are mutually exclusive
    exit 1 
fi

source ./common.sh

print_header.sh $log_name

requires_fusion $log_name
requires_info $log_name

if [ "$print_line_numbers" = "true" ] ; then
    REPLACE_PREFIX="L:\1 T:\2"
else
    REPLACE_PREFIX="T:\2"
fi

# media connection format was changed from h_media_connection=%d to hMC=0x%x. Now we figure out which format is used in the log.

is_new_format=`grep -m 1 -c "MSM_MS.*hMC=0x" $log_name`

if [ $is_new_format = 1 ] ; then
    MCON_SEARCH_PATTERN="hMC=0x$hexcon"
    MCON_REPLACE_PATTERN="hMC=0x\([0-9|a-z]*\)"
else
    MCON_SEARCH_PATTERN="h_media_connection=$deccon"
    MCON_REPLACE_PATTERN="h_media_connection=\([0-9]*\)"
fi


OPEN_SEARCH_EXPRESSION="MS_DEVICEMAN_Open.*$MCON_SEARCH_PATTERN"
OPEN_REPLACE_EXPRESSION="$PREFIX_PATTERN.*MS_DEVICEMAN_Open.*$MCON_REPLACE_PATTERN\([^,]*\).*source=\([^,]*\).*destination=\(.*\)$|$REPLACE_PREFIX open connection \3 \4:\n\tsource [\5]\n\tdestination [\6]|"

OPEN_OLD_REPLACE_EXPRESSION="$PREFIX_PATTERN.*MS_DEVICEMAN_Open.*$MCON_REPLACE_PATTERN.*$|$REPLACE_PREFIX open connection \3|"

CLOSE_SEARCH_EXPRESSION="MS_DEVICEMAN_Close.*$MCON_SEARCH_PATTERN"
CLOSE_REPLACE_EXPRESSION="$PREFIX_PATTERN.*MS_DEVICEMAN_Close.*$MCON_REPLACE_PATTERN.*$|$REPLACE_PREFIX Closing connection \3|"

PREPARE_SEARCH_EXPRESSION="MS_DEVICEMAN_Prepare.*$MCON_SEARCH_PATTERN"
PREPARE_REPLACE_EXPRESSION="$PREFIX_PATTERN.*MS_DEVICEMAN_Prepare.*$MCON_REPLACE_PATTERN.*activity=\([A-Z|_]*\).*$|$REPLACE_PREFIX preparing activity \4 for connection \3|"

FREE_SEARCH_EXPRESSION="MS_DEVICEMAN_Free.*$MCON_SEARCH_PATTERN"
FREE_REPLACE_EXPRESSION="$PREFIX_PATTERN.*MS_DEVICEMAN_Free.*$MCON_REPLACE_PATTERN.*activity=\([A-Z|_]*\).*$|$REPLACE_PREFIX freeing activity \4 for connection \3|"

RUN_SEARCH_EXPRESSION="MS_DEVICEMAN_Run.*$MCON_SEARCH_PATTERN"
RUN_REPLACE_EXPRESSION="$PREFIX_PATTERN.*MS_DEVICEMAN_Run.*$MCON_REPLACE_PATTERN.*$|$REPLACE_PREFIX Running connection \3|"

STOP_SEARCH_EXPRESSION="MS_DEVICEMAN_Stop.*$MCON_SEARCH_PATTERN"
STOP_REPLACE_EXPRESSION="$PREFIX_PATTERN.*MS_DEVICEMAN_Stop.*$MCON_REPLACE_PATTERN.*$|$REPLACE_PREFIX Stopping connection \3|"

SET_SPEED_SEARCH_EXPRESSION="MS_SP_SetSpeed.*$MCON_SEARCH_PATTERN"
SET_SPEED_REPLACE_EXPRESSION="$PREFIX_PATTERN.*MS_SP_SetSpeed.*$MCON_REPLACE_PATTERN.*speed=\([-|0-9]*\).*$|$REPLACE_PREFIX setting speed of connection \3 to \4|"

SET_POSITION_SEARCH_EXPRESSION="MS_SP_SetPosition.*$MCON_SEARCH_PATTERN"
SET_POSITION_REPLACE_EXPRESSION="$PREFIX_PATTERN.*MS_SP_SetPosition.*$MCON_REPLACE_PATTERN.*reference_point=MS_SP_REF_POINT_\([A-Z|_]*\).*offset_in_milli=(\([0-9]*,[0-9]*\)).*$|$REPLACE_PREFIX setting position of connection \3 to [\5] (from \4)|"

HANDLE_SCSI_SEARCH_EXRESSION="HandleSCSIUpdateRequest.*$MCON_SEARCH_PATTERN"
HANDLE_SCSI_REPLACE_EXPRESSION="$PREFIX_PATTERN.*HandleSCSIUpdateRequest.*$MCON_REPLACE_PATTERN\(.*\)$|$REPLACE_PREFIX \Selection for connection \3 is made:\n\t\4|"

CREATE_MSCI_SEARCH_EXPRESSION="$MCON_SEARCH_PATTERN.*Constructing.*MSCI"
CREATE_MSCI_REPLACE_EXPRESSION="$PREFIX_PATTERN.*$MCON_REPLACE_PATTERN.*Constructing MSCI.*$|$REPLACE_PREFIX Constructing MSCI for connection \3:|"

MSCI_CHILD_SEARCH_EXPRESSION="msci.*child.*$MCON_SEARCH_PATTERN"
MSCI_CHILD_REPLACE_EXPRESSION="$PREFIX_PATTERN.*id\(.*\)$|\tid \3|"

FUSION_NFY_SEARCH_EXPRESSION="Nfy.*activity.*response.*$MCON_SEARCH_PATTERN"
FUSION_NFY_REPLACE_EXPRESSION="$PREFIX_PATTERN.*Nfy activity response.*$MCON_REPLACE_PATTERN.*activity_type=\([A-Z|_]*\).*activity=\([A-Z|_]*\).*\[\([A-Z|_]*\)\].*$|$REPLACE_PREFIX \4 [\5] completed with status [\6] for connection \3|"

FUSION_NFY_OLD_REPLACE_EXPRESSION="$PREFIX_PATTERN.*Nfy activity response.*$MCON_REPLACE_PATTERN.*activity_type=\([0-9]*\).*activity=\([A-Z|_]*\).*$|$REPLACE_PREFIX Activity \4 [\5] completed for connection \3|"

NFY_SPEED_SEARCH_EXPRESSION="Nfy.*Speed.*$MCON_SEARCH_PATTERN"
NFY_SPEED_REPLACE_EXPRESSION="$PREFIX_PATTERN.*Nfy Speed.*$MCON_REPLACE_PATTERN.*speed=\([-|0-9]*\).*$|$REPLACE_PREFIX Notifying speed \4 for connection \3|"

NFY_POSITION_SEARCH_EXPRESSION="Nfy.*position.*$MCON_SEARCH_PATTERN"
NFY_POSITION_REPLACE_EXPRESSION="$PREFIX_PATTERN.*Nfy position.*$MCON_REPLACE_PATTERN.*pos_in_milli=(\([0-9]*,[0-9]*\)).*$|$REPLACE_PREFIX Notifying position \4 for connection \3|"

EDGE_OF_FILE_SEARCH_EXPRESSION="Edge.*of.*file.*$MCON_SEARCH_PATTERN"
EDGE_OF_FILE_REPLACE_EXPRESSION="$PREFIX_PATTERN.*Edge of file.*$MCON_REPLACE_PATTERN.*\[\([A-Z|_]*\)\].*$|$REPLACE_PREFIX Notifying edge of file [\4] for connection \3|"


FATAL_SEARCH_EXPRESSION="FATAL.*MSM_MS"

if [ $list_connections = true ] ; then
SEARCH_EXPRESSION="$OPEN_SEARCH_EXPRESSION|$CLOSE_SEARCH_EXPRESSION"
else

SEARCH_EXPRESSION="$OPEN_SEARCH_EXPRESSION|$PREPARE_SEARCH_EXPRESSION|$RUN_SEARCH_EXPRESSION|$SET_SPEED_SEARCH_EXPRESSION|$SET_POSITION_SEARCH_EXPRESSION"
SEARCH_EXPRESSION+="|$HANDLE_SCSI_SEARCH_EXRESSION|$CREATE_MSCI_SEARCH_EXPRESSION|$MSCI_CHILD_SEARCH_EXPRESSION|$FUSION_NFY_SEARCH_EXPRESSION"
SEARCH_EXPRESSION+="|$NFY_POSITION_SEARCH_EXPRESSION|$NFY_SPEED_SEARCH_EXPRESSION|$CLOSE_SEARCH_EXPRESSION"
SEARCH_EXPRESSION+="|$FATAL_SEARCH_EXPRESSION|$FREE_SEARCH_EXPRESSION|$STOP_SEARCH_EXPRESSION|$EDGE_OF_FILE_SEARCH_EXPRESSION"

fi

egrep -n $SEARCH_EXPRESSION $log_name | sed "s|$OPEN_REPLACE_EXPRESSION" | sed "s|$PREPARE_REPLACE_EXPRESSION" | \
    sed "s|$RUN_REPLACE_EXPRESSION" | sed "s|$SET_SPEED_REPLACE_EXPRESSION" | \
    sed "s|$SET_POSITION_REPLACE_EXPRESSION" | sed "s|$HANDLE_SCSI_REPLACE_EXPRESSION" | \
    sed "s|$CREATE_MSCI_REPLACE_EXPRESSION" | sed "s|$MSCI_CHILD_REPLACE_EXPRESSION" | \
    sed "s|$FUSION_NFY_REPLACE_EXPRESSION" | sed "s|$NFY_SPEED_REPLACE_EXPRESSION" | \
    sed "s|$NFY_POSITION_REPLACE_EXPRESSION" | sed "s|$NFY_SPEED_REPLACE_EXPRESSION" | \
    sed "s|$FREE_REPLACE_EXPRESSION" | sed "s|$STOP_REPLACE_EXPRESSION" | \
    sed "s|$CLOSE_REPLACE_EXPRESSION" | sed "s|$EDGE_OF_FILE_REPLACE_EXPRESSION" | \
    sed "s|$OPEN_OLD_REPLACE_EXPRESSION" | sed "s|$FUSION_NFY_OLD_REPLACE_EXPRESSION"
