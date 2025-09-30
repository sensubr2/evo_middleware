#!/bin/sh
#---------------------------------------------------------------
# Project         : build
# File            : extract-sources.sh
# Copyright       : (C) 2012 by NDS
# Author          : Frederic Lepied 
# Created On      : Wed Oct  3 09:55:41 2012
# Purpose         : extract qt and webkit git repositories at
#                   specified references.
#---------------------------------------------------------------

cloneOrUpdate() {
    PROJ=$1
    REPO=$2
    BRANCH=$3

    if $update
    then
        echo "Updating $REPO ..."
        cd $REPO; $gitcommand pull --ff-only origin $BRANCH || error "unable to pull $REPO"; cd ..
    else
        echo "Removing $topdir/$REPO"
        rm -rf $topdir/$REPO
        echo "Cloning $REPO from scratch..."
        $gitcommand clone --no-checkout git@github-chf01.synamedia.com:$PROJ/${REPO}.git -b $BRANCH --single-branch || error "unable to clone $REPO" 
    fi
}

checkout() {
    REPO=$1
    SHA1=$2

    echo "Checking out $SHA1 in $REPO"
    cd $REPO
    $gitcommand checkout --quiet $SHA1 || error "unable to checkout $REPO tag $SHA1"
    cd ..
}

progname="$0"
dir=`dirname $progname`
topdir=`cd $dir/..; pwd`
tagsfile="$topdir/tags"
gitcommand="git"

echo "git is `which $gitcommand`"

error() {
    echo "$progname: $*" 1>&2
    exit 1
}

[ ! -r "$tagsfile" ] && error "unable to find tags file in $topdir"
. "$tagsfile"

[ -z "$CMCWK_SHA1" ]	&& error "no CMCWK_SHA1 variable in tags file"
[ -z "$QTBASE_SHA1" ]	&& error "no QTBASE_SHA1 variable in tags file"
[ -z "$QTWEBKIT_SHA1" ]	&& error "no QTWEBKIT_SHA1 variable in tags file"
[ -z "$QTSVG_SHA1" ]	&& error "no QTSVG_SHA1 variable in tags file"

[ -z "$QTDECLARATIVE_SHA1" ]	&& error "no QTDECLARATIVE_SHA1 variable in tags file"
[ -z "$QTQUICKCONTROLS_SHA1" ]	&& error "no QTQUICKCONTROLS_SHA1 variable in tags file"
[ -z "$QTGRPHICALEFFECTS_SHA1" ]	&& error "no QTGRPHICALEFFECTS_SHA1 variable in tags file"
[ -z "$QTMULTIMEDIA_SHA1" ]	&& error "no QTMULTIMEDIA_SHA1 variable in tags file"
[ -z "$QTQUICK1_SHA1" ]	&& error "no QTQUICK1_SHA1 variable in tags file"
[ -z "$QTSCRIPT_SHA1" ]	&& error "no QTSCRIPT_SHA1 variable in tags file"
[ -z "$QTIMAGEFORMATS_SHA1" ] && error "no QTIMAGEFORMATS_SHA1 variable in tags file"

type $gitcommand >/dev/null 2>&1 || error "git command not found"

# By default, git repositories will be removed.
# Use --update or -u to update git repository.

update=false
if [ $# -gt 0  ] && ( [ "$1" == '--update' ] || [ "$1" == '-u' ] )
then
    update=true
else
    echo "WARNING: existing repositories will be erased in 10 seconds"
    echo "Use --update or -u to update existing repositories"
    sleep 10
fi

cd "$topdir"
cloneOrUpdate	qt	cmcwk		master
cloneOrUpdate	qt	qtbase		cisco-5-cmc-ivpdth
cloneOrUpdate	qt	qtwebkit	cisco-5-cmc
cloneOrUpdate	qt	qtsvg   	cisco-5-cmc
cloneOrUpdate	qt	qtdeclarative   	cisco-5-cmc-ivpdth
cloneOrUpdate	qt	qtquickcontrols   	cisco-5-cmc
cloneOrUpdate	qt	qtgraphicaleffects   	cisco-5-cmc
cloneOrUpdate	qt	qtmultimedia	cisco-5-cmc
cloneOrUpdate	qt	qtscript	5.4.2
cloneOrUpdate	qt	qtquick1	5.4.2
cloneOrUpdate	qt	qtimageformats	cisco-5-cmc

checkout cmcwk		$CMCWK_SHA1
checkout qtbase		$QTBASE_SHA1
checkout qtwebkit	$QTWEBKIT_SHA1
checkout qtsvg  	$QTSVG_SHA1
checkout qtdeclarative	$QTDECLARATIVE_SHA1
checkout qtquickcontrols	$QTQUICKCONTROLS_SHA1
checkout qtgraphicaleffects	$QTGRPHICALEFFECTS_SHA1
checkout qtmultimedia	$QTMULTIMEDIA_SHA1
checkout qtscript	$QTSCRIPT_SHA1
checkout qtquick1	$QTQUICK1_SHA1
checkout qtimageformats	$QTIMAGEFORMATS_SHA1

# extract-sources.sh ends here

