#!/bin/bash

# bldBinDiag
# rerun when view or build-path changes

pgmname=`basename $0`
PUMA_ON=n

help() {
	echo "builds Binary Diag File Repository for selected release"
	echo "Usage: $pgmname -path <current path> -bldpath <path to build> [-puma]"
	echo ""
}

if [ $# -lt 1 ] || [ "$1" = "--help" ]; then
	help
   exit 0
fi

while [ $# -gt 0 ]
do
    CURRENT_PARAMETER=$1
    # echo [${CURRENT_PARAMETER}]

    case "$CURRENT_PARAMETER" in

    ssh-check)
        CHECK_FOR_SSH=y
    ;;

    -use_ssh)
        shift;
        USE_SSH=$1
    ;;

    -bldpath)
        shift;
        NDS_BUILD_PATH=$1
    ;;
	
    -project)
        shift;
        NDS_MW_PROJECT=$1
    ;;

    -puma)
        PUMA_ON=y
    ;;
	

    *)
        echo "unknown command ... ${CURRENT_PARAMETER}"
        error="true"
    ;;

    esac
    shift
done

#-----------------------------------------------------------------------------

#TRIAL=TFT1
CRNT_PATH=`pwd`
[ "$CRNT_PATH" = "" ] && CRNT_PATH='.'
#MAKE_PATH=readlink -f `dirname $0`
UNAME=`whoami`
if [ "$UNAME" = "" ]; then
	echo "ERROR: Missing user name"
	echo "Exiting $0 before copying"
	exit 1
fi

# echo CRNT_PATH=$CRNT_PATH;
BLDPATH=$NDS_BUILD_PATH/LittleEndian
BL_SOURCE=projects/horizon/bootlog
BLDMN=$BLDPATH/epg/fs/NDS
#bin diag Repository PATH
BD_REPOS_SVR=taloslogs.il.nds.com
BD_REPOS_USER=taloslocal
BD_REPOS_PASS=taloslocal
BD_REPOS_FTP_PATH=uploads
BD_REPOS_PATH=/extra/tables
FTP_LOG=/tmp/${UNAME}_ftp_${PPID}.log
FTP_XFER=/tmp/${UNAME}_ftp_xfer_${PPID}.log
OUTFILE=/tmp/${UNAME}_ssh.${PPID}
ERRFILE=/tmp/${UNAME}_sshErr.${PPID}

trap "(echo Diag Binary Copy not complete!; rm $OUTFILE $ERRFILE $FTP_LOG); exit 2" 1 2 3 5 9 15

#-----------------------------------------------------------------------------
# functions
#-----------------------------------------------------------------------------

get_cfg_val()
{
    cat "$CONFIGFILE" | grep "^$1 *=" | head -1 | cut -d'"' -f2
}

# =========

fn_write_logs()
{
	echo "--- $OUTFILE" >> $FTP_LOG
	cat "$OUTFILE" >> $FTP_LOG
	echo "--- $ERRFILE" >> $FTP_LOG
	cat "$ERRFILE" >> $FTP_LOG
	#echo "*AA done writing to log $FTP_LOG"
	rm -f $OUTFILE $ERRFILE
}

# =========

fn_ftp_file()
{
		#start subp
		(
	echo "ftpput $4"
	user=$1; pass=$2; host=$3; src_file=$4
	if [ "$5" != "" ]; then
		dest_file=$5
	else
		src_file=$dest_file
	fi


	if [ -z "$src_file" ]; then
		echo "error, no ftp file to send"
		exit 1
	fi

	#*AA rmv for testing
	#exit 1
	#exit 0

	# echo "put $src_file $dest_file"
	( 
	echo quote USER "$user"
	echo "quote PASS $pass"
	echo "binary"
	echo "put $src_file $dest_file"
	) | ftp -n $host 2>$FTP_XFER
		#end subp
		)

	if [ -s "$FTP_XFER" ]; then
		FTPERR=`cat $FTP_XFER | egrep -v "^Please|^KERBEROS"`
		if [ "$FTPERR" = "" ]; then
			FTP_DLVD=true
		else
			echo "FTP Failed" 
			echo $FTPERR 
		fi
	fi
	rm -f $FTP_XFER
}

# =========

fn_run_ssh_check()
{
	no_network=true
	USE_SSH=false
	echo "diag binary: checking SSH credentials ..."
	echo "ssh -n $BD_REPOS_SVR 'ls -d $BD_REPOS_PATH'"
	exec 5>&1
	exec 6>&2
	exec 1> $OUTFILE
	exec 2> $ERRFILE
	if [ -f "$BL_SOURCE/test_conn.sh" ]; then
		$BL_SOURCE/test_conn.sh "$BD_REPOS_SVR" 22 && no_network=false
	else
		echo "$BL_SOURCE/test_conn.sh not found"
	fi

	if ! $no_network; then 
		ssh -n $BD_REPOS_SVR "ls -d $BD_REPOS_PATH" &
		mypid=$!
		sleep 3
		if ps -u $UNAME | awk '{ print $1 }' | grep -q "^${mypid}$"; then
			echo "Found pid '$mypid'"
			kill -9 $mypid
			echo ""
			echo "ssh pid $mypid killed"
		else
			echo "pid '$mypid' not found"
			#ERRVAL=`head -1 $ERRFILE`
			grep -q "$BD_REPOS_PATH" $OUTFILE \
				&& USE_SSH=true
		fi
	fi
	echo "SSH testing complete"

	exec 2>&6 6>&-
	exec 1>&5 5>&-
	echo ""
	if $USE_SSH; then
		echo "diag binary: SSH transfer approved"
	else
		echo "diag binary: SSH check failed, falling back to ftp"
		uname -a > $FTP_LOG 2>&1
		hostname >> $FTP_LOG 2>&1
		domainname >> $FTP_LOG 2>&1
		echo "PWD=$PWD" >> $FTP_LOG 2>&1
		echo "username=`whoami`" >> $FTP_LOG 2>&1
	fi
}

#-----------------------------------------------------------------------------

if [ -n "$CHECK_FOR_SSH" ]; then
	fn_run_ssh_check

	if $USE_SSH; then
		rm $OUTFILE $ERRFILE
		exit 0
	 else
		fn_write_logs
		exit 2
	fi

elif [ -z "$NDS_BUILD_PATH" ]; then
	echo "Build path missing. Indicate the output path with the option \"-path\" !"
	error="true"
fi

if [ "${error}" = "true" ]; then
    help
    echo "exiting ..."
    exit 1
fi

#-----------------------------------------------------------------------------
# Main
#-----------------------------------------------------------------------------

cd $BLDPATH || exit $?

rm -f $FTP_LOG $FTP_XFER $OUTFILE $ERRFILE

#get NDS cfg version
CONFIGFILE=$BLDMN/config/version.cfg
NDS_SW_VERSION=`get_cfg_val NDS_SW_VERSION`

if [ "$NDS_SW_VERSION" = "" ] ; then
	NDS_SW_VERSION='UNKNOWN'
fi

if [ "$PUMA_ON" = "n" ] ; then
	NDS_SW_VERSION=${NDS_SW_VERSION}_nfs
fi

# mkdir -p $BD_REPOS_PATH/$NDS_SW_VERSION

if ! [ -d diag_binary ] || ! [ -d unstripped_processes ]; then
	echo "Error: build Directories in $BLDPATH not found"
	exit 1
fi

echo "Working with DIAG Binary NDS $rel_type release: '$NDS_SW_VERSION'"
md5string=`diag_binary/diag_bin_parser -g diag_binary/log_table.diag`

if [ -z "$md5string" ]; then
	echo "Error: unable to produce md5 string"
   echo "exiting ..."
	exit 1;
fi
NDS_DIAG_NAME=Tbl_${NDS_MW_PROJECT}_${NDS_SW_VERSION}_$md5string

found_error=false
if [ "$UNAME" = "" ]; then
  found_error=true
fi

if $USE_SSH; then
	 # double check in case things have changed since start of compile
	 cd $CRNT_PATH
    fn_run_ssh_check
	 $USE_SSH || fn_write_logs
	 cd $BLDPATH 
fi

if [ "$USE_SSH" = "false" ]; then
	echo "Creating tar archive of diag binary tables and unstripped_processes ..."
	if [ -f "$FTP_LOG" ]; then
		TMP_LOG=$FTP_LOG
	else
		TMP_LOG=""
	fi
	tar zcvf ./${NDS_DIAG_NAME}.tgz diag_binary $TMP_LOG unstripped_processes \
	 || (
		rm -f $FTP_LOG
		echo "diag binary: Error tarring archive"
		)
		
	echo "DIAG Binary Tables written to $BLDPATH/${NDS_DIAG_NAME}.tgz"
	echo "-------"
	echo "diag binary sending via ftp archive ..."
	cd $BLDMN
	FTP_DLVD=false
	no_network=true
	if [ -f "./test_conn.sh" ]; then
		./test_conn.sh "$BD_REPOS_SVR" 21 && no_network=false
	else
		echo "WARNING: diag binary - $BLDMN/test_conn.sh not found"
		no_network=false
	fi

	if ! $no_network; then
		which ftp 2>/dev/null || no_network=true
		$no_network && echo "ftp NOT found, transfer cancelled"
	fi

	cd $BLDPATH 
	$no_network ||
	 fn_ftp_file $BD_REPOS_USER $BD_REPOS_PASS $BD_REPOS_SVR "${NDS_DIAG_NAME}.tgz" \
		"$BD_REPOS_FTP_PATH/${NDS_DIAG_NAME}.tgz"
	if $FTP_DLVD; then
		# not removing file when sending via ftp
		# rm ${NDS_DIAG_NAME}.tgz
		echo "archive sent to ${BD_REPOS_SVR}:$BD_REPOS_FTP_PATH/${NDS_DIAG_NAME}.tgz"
		echo "diag binary ftp complete"
		exit 0
	else
		echo "WARNING: diag binary ftp to repository $BD_REPOS_SVR NOT performed"
		exit 0
	fi
fi

echo "Copying diag binary tables and unstripped_processes ..."
# echo "making directory"
ssh -n $UNAME@$BD_REPOS_SVR "mkdir $BD_REPOS_PATH/$NDS_DIAG_NAME" || exit $?
# echo "syncing diag_binary with $BD_REPOS_PATH/$NDS_DIAG_NAME"
rsync -rtv --rsh=ssh diag_binary ${UNAME}@${BD_REPOS_SVR}:$BD_REPOS_PATH/$NDS_DIAG_NAME
ssh -n $UNAME@$BD_REPOS_SVR "chmod -R 777 $BD_REPOS_PATH/$NDS_DIAG_NAME/diag_binary" || exit $?
# echo "syncing unstripped processes"
rsync -rtv --rsh=ssh unstripped_processes ${UNAME}@${BD_REPOS_SVR}:$BD_REPOS_PATH/$NDS_DIAG_NAME

echo "-------"
echo "Complete: DIAG Binary Tables copied to taloslogs repository"

