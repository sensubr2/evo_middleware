#!/bin/bash

PRJNAME=$1
BUILDNAME=
PRJ_COPY_EXT="TMP_COPY"
#PRJ_COPY_EXT="COPY_2011_11_07"
#Uncomment to keep project copy
#KEEP_PRJ_COPY=

# Global references (common)
CC_BINROOT="/opt/rational/clearcase/bin/"
KW_BINROOT="/srv/klocwork/server/bin"

#Source Server (assumes paswordless SSH login configured)
KW_SOURCEHOST="ukklocwork.uk.nds.com"
KW_SOURCEUSER="pardoej"

#Master KW Server
KW_HOSTNAME="ukklocwork1.uk.nds.com"
KW_HOSTPORT=9997
KW_HOSTURL="http://"$KW_HOSTNAME:$KW_HOSTPORT

#Target KW Server
KW_TARGETNAME="ukklocwork1.uk.nds.com"
KW_TARGETPORT=9999
KW_TARGETURL="http://"$KW_TARGETNAME:$KW_TARGETPORT

# set temporary PATH environment
PATH=${PATH}:${KW_BINROOT}:${CC_BINROOT}

KW_SRCROOT=$HOME"/src"
KW_OUTROOT=$HOME"/kw/data"
KW_RPTROOT=$HOME"/kw/reports"
KW_WORKDIR=$KW_OUTROOT/$PRJNAME
KW_TABLES=$KW_WORKDIR/tables

################################################################################

main ()
{
    dump_config

    echo TS:`date +%F-%H_%M_%S`
    create_project_copy
    echo TS:`date +%F-%H_%M_%S`
    sync_to_target
    echo TS:`date +%F-%H_%M_%S`
    delete_project_copy
    echo TS:`date +%F-%H_%M_%S`
}

dump_config ()
{
    PRJNAME_COPY=$PRJNAME"_"$PRJ_COPY_EXT

    echo ">> Configuration..."
    echo ">> PRJNAME:             "$PRJNAME
    echo ">> TARGET_PROJECT:     "$TARGET_PROJECT
    echo ">> BUILDNAME:          "$BUILDNAME
    echo ">> PRJNAME_COPY:       "$PRJNAME_COPY
    echo ">> PRJ_COPY_EXT:       "$PRJ_COPY_EXT
    echo ">> KW_SRCROOT:         "$KW_SRCROOT
    echo ">> KW_OUTROOT:         "$KW_OUTROOT
    echo ">> KW_RPTROOT:         "$KW_RPTROOT
    echo ">> KW_TABLES:          "$KW_TABLES
    echo ">> KW_HOSTURL:         "$KW_HOSTURL

    echo ">> KW_TARGETURL:         "$KW_TARGETURL

    # Check if host project exists
    if [ -z $(kwadmin --url $KW_HOSTURL list-projects | grep -E "^$PRJNAME\$") ]
    then
        echo ">> ERROR: Project $PRJNAME does not exist on $KW_HOSTURL"
        exit 1
    fi

    if [ -z $BUILDNAME ]
    then
        # Get latest build
        BUILDNAME=$(kwadmin --url $KW_HOSTURL list-builds $PRJNAME | head -n 1)
    fi

    # Now check to see if the build exists
    if [ -z $(kwadmin --url $KW_HOSTURL list-builds $PRJNAME | grep -E "^$BUILDNAME\$") ]
    then
        echo ">> ERROR: $PRJNAME does not have build $BUILDNAME"
        exit 1
    fi

    echo ">> BUILDNAME:      "$BUILDNAME
}

create_project_copy ()
{
    local kwflags=$kwflags" -a \"-D_Bool=int\" "

    echo ">> Create project copy: "$PRJNAME_COPY

    kwadmin --url $KW_HOSTURL duplicate-project $PRJNAME $PRJNAME_COPY

    kwadmin --url $KW_HOSTURL load $PRJNAME_COPY $KW_TABLES --name $BUILDNAME

    #Sync up Master and Copy
    local time_now=$(date +%F-%H_%M_%S)
    local reportname="COPY_SYNC_"$KW_HOSTNAME"_"$KW_HOSTPORT"_"$PRJNAME"_TO_"$KW_HOSTTNAME"_"$KW_HOSTPORT"_"$PRJNAME_COPY"_"$time_now
    local rptfile=$KW_RPTROOT/$reportname".log"
    echo ">> Synchronising Copy: "$reportname

    echo TS:`date +%F-%H_%M_%S`
    #no --tag to avoid cluttering comment
    #0nly transfer "not a problem" & "ignore" from Master
    kwxsync $KW_HOSTURL/$PRJNAME $KW_HOSTURL/$PRJNAME_COPY --statuses "not a problem,ignore" > $rptfile
    echo TS:`date +%F-%H_%M_%S`
}


sync_to_target ()
{
    #Sync only to 'TIP_XYX_src_fup[d|v]_pac0302kw' project targets
    for target_project in $(kwadmin --url $KW_TARGETURL list-projects |  grep -E "^TIP_.+_src_fup[dv]_pac0302kw\$" | tr '\n' ' ')
    do
        echo TS:`date +%F-%H_%M_%S`
        echo ">> Synchronising $PRJNAME with $target_project"

        local time_now=$(date +%F-%H_%M_%S)
        local reportname="SYNC_"$KW_HOSTNAME"_"$KW_HOSTPORT"_"$PRJNAME_COPY"_TO_"$KW_TARGETNAME"_"$KW_TARGETPORT"_"$target_project"_"$time_now
        local rptfile=$KW_RPTROOT/$reportname".log"

        echo ">> Synchronising Report: "$reportname
        #no --tag to avoid cluttering comment
        #Transfer "not a problem" & "ignore" from Copy to Target and
        #Import "Defer" from Target (i.e requests from DEV for changes to be approved by KWADMIN)
        echo "KW sync "$KW_HOSTURL/$PRJNAME_COPY" to "$KW_TARGETURL/$target_project
        kwxsync $KW_HOSTURL/$PRJNAME_COPY $KW_TARGETURL/$target_project --statuses "not a problem,ignore,defer" > $rptfile
        echo TS:`date +%F-%H_%M_%S`
    done
}

delete_project_copy ()
{
    if [ -z KEEP_PRJ_COPY ]
    then
        echo ">> Delete project copy: "$KW_HOSTURL"/"$PRJNAME_COPY
        kwadmin --url $KW_HOSTURL delete-project $PRJNAME_COPY
    fi
}

################################################################################

main $@

exit


