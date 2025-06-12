#!/bin/bash

# Global references (common)
CC_BINROOT="/opt/rational/clearcase/bin/"
KW_BINROOT="/srv/klocwork/server"

#Source Server (assumes paswordless SSH login configured)
KW_SOURCEHOST="ukklocwork.uk.nds.com"
KW_SOURCEUSER="pardoej"

#Master KW Server
KW_HOSTNAME="ukklocwork1.uk.nds.com"
KW_HOSTPORT=9997
KW_HOSTURL="http://"$KW_HOSTNAME:$KW_HOSTPORT

#Remote Command function
REMOTE_CMD="ssh -l "$KW_SOURCEUSER" -o BatchMode=yes -o StrictHostKeyChecking=no "$KW_SOURCEHOST" "

#KWTOOLS source
KWTOOLS_NAME="klocwork_gp_KWTOOLS_MAIN"
KWTOOLS_SRC=$HOME"/src/"$KWTOOLS_NAME
KWSUPPORT=$KWTOOLS_SRC"/vobs/NDS_TOOLSETS/KWTOOLS/KW-SUPPORT"

# set temporary PATH environment
PATH=${PATH}:${KW_BINROOT}/bin:${CC_BINROOT}

KW_SRCROOT=$HOME"/src"
KW_OUTROOT=$HOME"/kw/data"

# and where am I now?
RTNROOT=$(pwd)
KW_WORKDIR=

# These values are set by the CONF files
# Default values, i.e. defines what should be in the config files!
PRJNAME=
SRCNAME=
BLDROOT=
BUILDCMD=
CLEANCMD=
SRCCHILDSTREAM=

# These are build/execution conditionals that are not mandatory
CC_USEREBASE=
CC_FORCERUN=
CC_DONOTUSEBLNAME=
KW_REBUILD=
KW_USEKWWRAP=
KW_INCREMENTAL=

################################################################################

main ()
{
    echo TS:`date +%F-%H_%M_%S`

    if [ -z $1 ]
    then
        echo ">> No config file defined on the script command line!"
        exit
    else
        # Check that the file exists
        if [ ! -f $1 ]
        then
            echo ">> Config file not found: $1"
            exit
        fi
    fi

    read_config_file $1

    refresh_kwtools_source

    echo TS:`date +%F-%H_%M_%S`
    get_source  #exits if failure

    check_build_config

    clean_source

    get_build_name #returns True if build name already loaded (0=False, 1=True)
    if [ $? -eq 0 ]
    then
        echo ">> Create build trace"
        echo TS:`date +%F-%H_%M_%S`
        create_build_trace
        echo TS:`date +%F-%H_%M_%S`

        echo ">> Analyse & Load project $PRJNAME on to host server $KW_HOSTURL"
        $KWSUPPORT/kwserver.pl --verbose --buildroot $KW_WORKDIR --kwprofile=gp --srcroot=$KW_SRCROOT/$SRCNAME --kwexepath=$KW_BINROOT --kwurl=$KW_HOSTURL --kwproject=$PRJNAME --kwbuildspec=$BUILDSPEC --kwbuild=$BUILDNAME
        EXIT_STATUS=$?

        if [ $EXIT_STATUS -ne 0 ]
        then
            echo ">> ERROR: kwserver.pl $SRCNAME failed: $EXIT_STATUS"
            exit $EXIT_STATUS
        fi
     fi

    echo TS:`date +%F-%H_%M_%S`
    echo ">> KW scan and upload complete for $PRJNAME/$BUILDNAME"
    # Return back to the source working directory
    pushd ${RTNROOT} > /dev/null
}

read_config_file ()
{
    CONFIGFILE=$1
    echo ">> Processing configuration file: ${CONFIGFILE}"

    # Populate the variables
    while read line
    do
        # Ignore ANY line that have comments in them
        if [ $(expr index "$line" '\#') -eq 0 ]
        then
            eval "${line%=*}=${line#*=}"
        fi
    done <${CONFIGFILE}

    # Create the working directory root
    KW_WORKDIR=$KW_OUTROOT/$PRJNAME

    dump_config

    if [ -z "$PRJNAME" ] || [ -z "$SRCNAME" ] || [ -z "$BLDROOT" ] || [ -z "$BUILDCMD" ] || [ -z "$CLEANCMD" ]
    then
        echo ">> Some mandatory values are not defined!"
        exit
    fi

    prepare_folders
}

check_build_config ()
{
    echo ">>  check_build_config"

    if [ ! -d $KW_SRCROOT/$SRCNAME/$BLDROOT ]
    then
        echo ">> The srcs that have been specified do not exist! ( $KW_SRCROOT/$SRCNAME/$BLDROOT )"
        exit
    fi
}

dump_config ()
{
    SRCSTREAM=$SRCSTREAM"@/vobs/"$SRCVOB
    SRCCHILDSTREAM=$SRCNAME"@/vobs/"$SRCVOB

    echo ">> Configuration as read from config file..."
    echo ">> PRJNAME:             "$PRJNAME
    echo ">> SRCNAME:             "$SRCNAME
    echo ">> SRCSTREAM:           "$SRCSTREAM
    echo ">> SRCVOB:              "$SRCVOB
    echo ">> SRCCHILDSTREAM:      "$SRCCHILDSTREAM
    echo ">> SRCBASELINE:         "$SRCBASELINE

    for RULE in "${SRCRULES[@]}"
    do
        echo ">> SRCRULE:             "$RULE
    done

    echo ">> BUILDNAME:           "$BUILDNAME

    echo ">> BLDROOT:             "$BLDROOT
    echo ">> BUILDEXE:            "$BUILDEXE
    echo ">> BUILDCMD:            "$BUILDCMD
    echo ">> CLEANCMD:            "$CLEANCMD

    echo ">> KW_REBUILD:          "$KW_REBUILD
    echo ">> KW_USEKWWRAP:        "$KW_USEKWWRAP
    echo ">> KW_INCREMENTAL:      "$KW_INCREMENTAL

    echo ">> CC_USEREBASE:        "$CC_USEREBASE
    echo ">> CC_FORCERUN:         "$CC_FORCERUN
    echo ">> CC_DONOTUSEBLNAME:   "$CC_DONOTUSEBLNAME

    echo ">> KW_SRCROOT:         "$KW_SRCROOT
    echo ">> KW_OUTROOT:         "$KW_OUTROOT
    echo ">> KW_HOSTURL:         "$KW_HOSTURL

    echo ">> REMOTE_CMD:         "$REMOTE_CMD
}

get_source ()
{
    echo ">> Get Source:"$SRCNAME

    local result=$($REMOTE_CMD "./kwgpgetsource.sh $SRCNAME $SRCSTREAM $SRCCHILDSTREAM './src' ${SRCRULES[@]}")
    EXIT_STATUS=$?

    if [ $EXIT_STATUS -ne 0 ]
    then
        echo ">> ERROR: failed to get source for $SRCNAME: $result"
        exit $EXIT_STATUS
    else
        echo ">> Got source for $SRCNAME OK"
    fi

    copy_source
}


copy_source ()
{
    echo TS:`date +%F-%H_%M_%S`
    echo ">> Removing old source"
    rm -fr ~/src/${SRCNAME}
    echo ">> Copying new build source"
    mkdir -p ~/src/${SRCNAME}
    $(rsync -avzr $KW_SOURCEUSER@$KW_SOURCEHOST:src/${SRCNAME}/vobs ~/src/${SRCNAME})
    echo TS:`date +%F-%H_%M_%S`
}


clean_source ()
{
    echo ">> Cleaning the source tree: [$CLEANCMD]"

    pushd $KW_SRCROOT/$SRCNAME/$BLDROOT > /dev/null
    $CLEANCMD
}

prepare_folders ()
{
    echo ">> Preparing the folders for the project: $PRJNAME in: $KW_WORKDIR"

    mkdir -p $KW_OUTROOT
    mkdir $KW_WORKDIR
    mkdir $KW_WORKDIR/builds
    #Ensure any previous anlaysis is removed (equivalent to 'force' full scan)
    rm -fr $KW_WORKDIR/tables
}

create_build_trace ()
{
    BUILDTRACE=$KW_WORKDIR/builds/buildtrace
    BUILDSPEC=$KW_WORKDIR/builds/buildspec

    pushd $KW_SRCROOT/$SRCNAME/$BLDROOT > /dev/null
    #Ensure build command is executable
    chmod 744 $BUILDEXE

    rm -fr $BUILDSPEC

    # Do I need to run a build trace or can I assume it is already created?+
    if [ ! -z $KW_REBUILD ] || [ ! -f $BUILDTRACE ]
    then
        rm -fr $BUILDTRACE
        echo ">> Starting a rebuild of the buildtrace.."

        # Steps - do I need to run kwinject or is there a kwwrap in the makefiles?
        if [ ! -z $KW_USEKWWRAP ]
        then
        echo ">> No need to run kwinject, executing the build command..."
            # If yes, just build it
            $BUILD_CMD 1> /dev/null
        else
            echo ">> Running kwinject on build command for project..."
            # If no, run kwinject
            kwinject -T $BUILDTRACE ./$BUILDEXE $BUILDCMD

            EXIT_STATUS=$?
            echo "kwinject BUILDCMD ret":$EXIT_STATUS

            if [ $EXIT_STATUS -ne 0 ]
            then
                echo ">> ERROR: "$SRCNAME" build failed"
                exit $EXIT_STATUS
            else
                echo ">> $SRCNAME build OK"
            fi
        fi
    else
        echo ">> Not rebuilding the buildtrace"
    fi

    # I need to know where the build file is - and copy it (in the KWWRAP variable)
    if [ ! -z $KW_USEKWWRAP ]
    then
        echo ">> Copying buildtrace to default kw build folder: $KW_WORKDIR/builds"
        cp $PRJ_BUILDSPEC $BUILDTRACE
    fi

    # Convert it to a buildspec
    rm -fr $BUILDSPEC
    kwinject --trace-in $BUILDTRACE --output $BUILDSPEC
    EXIT_STATUS=$?

    if [ $EXIT_STATUS -ne 0 ]
    then
        echo ">> ERROR: kwinject failed [$EXIT_STATUS] on: $BUILDTRACE"
        exit $EXIT_STATUS
    fi
}


get_build_name ()
{
    echo ">>  get_build_name"

    local rtn=0

    if [ -z $BUILDNAME ]
    then
        #Get 'stream_name' from "stream_name@VOB'
        SRCSTREAMNAME=$(echo $SRCSTREAM | cut -d "@" -f1)
        echo ">> SRCSTREAMNAME: "$SRCSTREAMNAME

        #Find last (i.e latest as in ascending chronological order) baseline for this stream, that is prefixed with $SRCBASELINE
        local baseline=$($REMOTE_CMD "cd $KW_SRCROOT/$SRCNAME; cleartool lsbl -s -stream $SRCSTREAM | grep -E '^$SRCBASELINE' | tail -n 1" 2> /dev/null)
        echo ">> latest baseline: "$baseline

        if [ -z $baseline ]
        then
            baseline=$($REMOTE_CMD "cd $KW_SRCROOT/$SRCNAME; cleartool lsstream -fmt '%[found_bls]Xp'" 2> /dev/null)
            echo ">> foundation latest baseline: "$baseline

            if [ -z $baseline ]
            then
                echo ">> ERROR: failed to find baseline for stream $SRCSTREAM"
                exit 1
            fi
        fi

        BUILDNAME=${baseline#$SRCBASELINE}     # remove $SRCBASELINE from start of baseline
        echo ">> BUILDNAME1: "$BUILDNAME
        BUILDNAME=${BUILDNAME%$SRCSTREAMNAME}  # remove $SRCSTREAMNAME from end of build name
        echo ">> BUILDNAME2: "$BUILDNAME
        BUILDNAME=${BUILDNAME/#_/}   #remove leading '_'
        echo ">> BUILDNAME3: "$BUILDNAME
        BUILDNAME=${BUILDNAME/%_/}   #remove trailing '_'
        echo ">> BUILDNAME4: "$BUILDNAME
        BUILDNAME=${BUILDNAME//./_}  #replace '.' with '_'
        echo ">> $SRCBASELINE Build name : "$BUILDNAME

        if [ -z $BUILDNAME ]
        then
            echo ">> ERROR: cannot determine build name for stream $SRCSTREAM"
            exit 1
        fi
    else
        echo ">> using specified BUILDNAME: $BUILDNAME for stream $SRCSTREAM"
    fi

    # Now check to see if the build has already been run
    if [ ! -z $(kwadmin --url $KW_HOSTURL list-builds $PRJNAME | grep -E "^$BUILDNAME\$") ]
    then
        echo ">> Build "$BUILDNAME" has already loaded into server"
        rtn=1
    fi

    echo ">> Build name : "$BUILDNAME

    return $rtn
}


refresh_kwtools_source ()
{
    #Ensure KWTOOLS sources at latest baseline
    echo $($REMOTE_CMD "cd $KWTOOLS_SRC; cleartool rebase -force -recommended -complete")

    #Copy KWTOOLS sources
    echo mkdir -p $KWTOOLS_SRC
    echo $(rsync -avzr $KW_SOURCEUSER@$KW_SOURCEHOST:src/${KWTOOLS_NAME}/vobs ~/src/${KWTOOLS_NAME})
}

################################################################################

main $@

exit


