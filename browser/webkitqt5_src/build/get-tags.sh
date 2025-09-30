#!/bin/sh
#---------------------------------------------------------------
# Project         : build
# File            : get-tags.sh
# Copyright       : (C) 2012 by 
# Author          : Frederic Lepied
# Created On      : Thu Oct  4 13:44:50 2012
# Purpose         : 
#---------------------------------------------------------------

function error
{
    echo "$0: $*" 1>&2
    exit -1
}

tag="$1"

URL=git://nuxepg2.fr.nds.com

QTBASE_SHA1=`git ls-remote $URL/OSR/qtbase.git --tags "$tag"|sed 's/\s.*//'`
QTWEBKIT_SHA1=`git ls-remote $URL/OSR/qtwebkit.git --tags "$tag"|sed 's/\s.*//'`
CMCWK_SHA1=`git ls-remote $URL/CMC_OSS/cmcwk.git --tags "$tag"|sed 's/\s.*//'`

( [ -z "$QTBASE_SHA1" ] || [ -z "$QTWEBKIT_SHA1" ] || [ -z "$CMCWK_SHA1" ] ) && error "Tag $tag does NOT look to be applied on ALL the expected git repositories."

echo QTBASE_TAG="$tag"
echo QTBASE_SHA1=${QTBASE_SHA1}
echo QTWEBKIT_TAG="$tag"
echo QTWEBKIT_SHA1=${QTWEBKIT_SHA1}
echo CMCWK_TAG="$tag"
echo CMCWK_SHA1=${CMCWK_SHA1}

# get-tags.sh ends here
