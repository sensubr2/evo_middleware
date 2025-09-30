#! /bin/bash

##
## Return Values
##
## 0 -- success
## 1 -- bad input
## 2 -- illegal NEW_ROOT_DIR (since we rm -rf it, we have to be carefull about what directories we accept)
##

function usage() {
	echo
	echo "    usage: $0 <NEW_ROOT_DIR> <clean_mode>"
	echo
	echo "    NEW_ROOT_DIR -- directory in which virtual root will be created"
	echo "    clean_mode: 'clean' means NEW_ROOT_DIR is entirely deleted and recreated"
	echo "                'noclean' means clean only the minimum required to be able to run again (pcat.db, /fifo/, ...)"
	exit 1
}

## Input validation

NEW_ROOT_DIR=$1

# make sure the directory is legal (we're going to be 'rm -rf'ing it! so be really careful...)
if [[ ! $NEW_ROOT_DIR =~ "^/test_env/`whoami`/.*" ]]; then
	echo "NEW_ROOT_DIR must be under /test_env/`whoami` !"
	exit 2
fi

if [[ $2 == 'clean' ]] ; then
	FULL_CLEAN='yes'
elif [[ $2 == 'noclean' ]]; then
	FULL_CLEAN='no'
else
	usage
fi

######################################################################

#make the dirs
mkdir -p $NEW_ROOT_DIR

# if no FULL_CLEAN, just delete what's necessary for rerunning
if [[ $FULL_CLEAN == 'no' ]]; then
	echo
	echo ===========================================
	echo ====== CLEANING THE TEST ENVIRONMENT ======
	echo ===========================================
	echo

	rm -rf $NEW_ROOT_DIR/fifo/*
	rm -f $NEW_ROOT_DIR/NDS/pcat.db 
	exit 0
fi

# otherwise, delete and recreate everything

echo
echo ===========================================
echo ====== BUILDING THE TEST ENVIRONMENT ======
echo ===========================================
echo

rm -rf $NEW_ROOT_DIR/*

mkdir $NEW_ROOT_DIR/NDS
mkdir $NEW_ROOT_DIR/fifo
mkdir $NEW_ROOT_DIR/bin
mkdir $NEW_ROOT_DIR/lib
mkdir $NEW_ROOT_DIR/lib/tls
mkdir $NEW_ROOT_DIR/tmp
mkdir $NEW_ROOT_DIR/etc

#copy the files
cp -R ./build_out/NDS_INTEL_X86_NATIVE/fs/NDS/* $NEW_ROOT_DIR/NDS/
if [[ $WITH_GCOV == 'yes' ]] ; then
	# need to make sure the object files exist in the same path where they did in the build environment
	NEW_ROOT_BUILD_OUT=${NEW_ROOT_DIR}`pwd`/build_out/NDS_INTEL_X86_NATIVE
	mkdir -p $NEW_ROOT_BUILD_OUT
	cp -dR ./build_out/NDS_INTEL_X86_NATIVE/components $NEW_ROOT_BUILD_OUT
fi
cp /bin/bash $NEW_ROOT_DIR/bin/
cp /usr/bin/strace $NEW_ROOT_DIR/bin/
cp /lib/libtermcap.so.2 $NEW_ROOT_DIR/lib/
cp /lib/libdl.so.2 $NEW_ROOT_DIR/lib/
cp /lib/ld-linux.so.2 $NEW_ROOT_DIR/lib/
cp /lib/libgcc_s.so.1 $NEW_ROOT_DIR/lib/

cp /lib/tls/libc.so.6 $NEW_ROOT_DIR/lib/tls/
cp /lib/tls/libpthread.so.0 $NEW_ROOT_DIR/lib/tls/
cp /lib/tls/librt.so.1 $NEW_ROOT_DIR/lib/tls/
cp /lib/tls/i686 $NEW_ROOT_DIR/lib/tls/

cp /etc/ld.so.preload $NEW_ROOT_DIR/etc/
cp /etc/ld.so.cache $NEW_ROOT_DIR/etc/


