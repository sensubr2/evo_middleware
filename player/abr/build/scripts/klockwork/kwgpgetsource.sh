#!/bin/bash

SRCNAME=
SRCSTREAM=
SRCCHILDSTREAM=
SRCROOT=

# Global references (common)
CC_BINROOT="/opt/rational/clearcase/bin/"

main ()
{
    echo "HOST:"$(hostname)
    echo "WHO:"$(whoami)
    echo "PWD:"$(pwd)    
#    echo ">> 1:      "$1
#    echo ">> 2:      "$2
#    echo ">> 3:      "$3
#    echo ">> 4:      "$4
#    echo ">> 5:      "$5
#    echo ">> 6:      "$6
#    echo ">> 7:      "$7
#    echo ">> 8:      "$8    
#    echo ">> 9:      "$9
#    echo ">> 10:     "${10}    
#    echo ">> 11:     "${11}      
    
    if [ -z $1 ]
    then
        echo ">> ERROR: missing param 1, source name"
        exit 1
    else
        SRCNAME=$1
    fi

    if [ -z $2 ]
    then
        echo ">> ERROR: missing param 2, source stream"
        exit 1
    else
        SRCSTREAM=$2
    fi

    if [ -z $3 ]
    then
        echo ">> ERROR: missing param 3, source child stream"
        exit 1
    else
        SRCCHILDSTREAM=$3
    fi

    if [ -z $4 ]
    then
        echo ">> ERROR: missing param 4, source root"
        exit 1
    else
        SRCROOT=$4
    fi
    
    if [ -z $5 ]
    then
        echo ">> ERROR: missing params 5-10, source rules array"
        exit 1
    else
        SRCRULES=($5 $6 $7 $8 $9 ${10})
    fi
  
    if [ ! -z ${11} ]
    then
        echo ">> ERROR: too many parameters. Note limited to 6 load rules at present"
        exit 1
    fi
  
  
    echo ">> SRCNAME:             "$SRCNAME
    echo ">> SRCSTREAM:           "$SRCSTREAM
    echo ">> SRCCHILDSTREAM:      "$SRCCHILDSTREAM
    echo ">> SRCROOT:             "$SRCROOT
  
    for RULE in "${SRCRULES[@]}"
    do
        echo ">> SRCRULE:             "$RULE 
    done

    echo TS:`date +%F-%H_%M_%S`
    
    get_source  #exits if failure
}

get_source ()
{
    echo ">> Get Source:"$SRCNAME
  
    remove_view
    remove_stream
    make_stream
    make_view
    load_view
}

remove_view ()
{
    #Check if view exists
    LIST_VIEW=$(cleartool lsview -short $SRCNAME | grep $SRCNAME)
    echo "LIST_VIEW:"$LIST_VIEW

    if [ ! -z $LIST_VIEW ]
    then
        echo ">> Remove view $SRCNAME"

        #Remove old view
        RET_VAL=$(cleartool rmview -tag $SRCNAME)
        EXIT_STATUS=$?    
    
        if [ $EXIT_STATUS -ne 0 ] 
        then
            echo ">> ERROR: rmview $SRCNAME failed: $RET_VAL"
            exit $EXIT_STATUS
        fi

        echo ">> rmview $SRCNAME OK"
    fi
}


remove_stream  ()
{
    #Check if stream exists
    LIST_STREAM=$(cleartool lsstream -short $SRCCHILDSTREAM | grep $SRCNAME)
    echo "LIST_STREAM:"$LIST_STREAM

    if [ ! -z $LIST_STREAM ]
    then
        echo "REMOVE CHILD STREAM: "$SRCCHILDSTREAM

        #Remove child stream
        RET_VAL=$(cleartool rmstream -force $SRCCHILDSTREAM)
        EXIT_STATUS=$?    
    
        if [ $EXIT_STATUS -ne 0 ] 
        then
            echo ">> ERROR: rmstream $SRCCHILDSTREAM failed: RET_VAL"
            exit $EXIT_STATUS
        fi
        
        echo ">> rmstream $SRCCHILDSTREAM OK"
    fi
}


make_stream ()
{
    # Make stream
    RET_VAL=$(cleartool mkstream -readonly -in $SRCSTREAM $SRCCHILDSTREAM 2>&1)
    EXIT_STATUS=$?    
    
    if [ $EXIT_STATUS -ne 0 ] 
    then
        echo ">> ERROR: mkstream $SRCCHILDSTREAM failed: $RET_VAL"
        exit $EXIT_STATUS
    fi

    echo ">> mkstream $SRCCHILDSTREAM OK"
}


make_view ()
{
    # Make view
    RET_VAL=$(cleartool mkview -snapshot -tag $SRCNAME -tmode transparent -stream $SRCSTREAM -col $SRCROOT/$SRCNAME 2>&1)
    EXIT_STATUS=$?
        
    if [ $EXIT_STATUS -ne 0 ]    
    then
        echo ">> ERROR: mkview $SRCNAME failed: $RET_VAL"
        exit $EXIT_STATUS
    fi

    echo ">> mkview $SRCNAME OK" 
}


load_view ()
{
    echo ">> LOAD RULES:"$SRCRULES

    for RULE in "${SRCRULES[@]}"
    do
        echo ">> LOAD: "$SRCNAME" rule "$RULE
        $(cd $SRCROOT/$SRCNAME; cleartool update -add -ctime vobs/$RULE &> /dev/null)
        EXIT_STATUS=$?

        if [ $EXIT_STATUS -ne 0 ]
        then
            echo ">> ERROR: $SRCNAME load rule $RULE failed. See update log"
            exit $EXIT_STATUS
        fi
    done

    echo ">> $SRCNAME source rules loaded OK"
}

################################################################################

main $@

exit