#!/bin/bash

start_time=`date +%s`
LOCAL_HOST=`/bin/uname -o`

function fixCachePermissions () {
        # give everyone write and execute permission on directories and
        # write access on files in the ivy cache so they can be overwritten
        if [ -f /usr/local/bin/set-cache-permissions ]
        then
                /usr/local/bin/set-cache-permissions > /dev/null 2>&1
        fi
}

# Helper to extract all libs dependencies that start with a given name
# Skips untarring if marker file exists
# use like:
# untarLibs 'boost-' 'libs/boost'
function untarLibs () {
    mkdir -p "$2"
    for file in ${1}*.tar.gz; do 
        if ! [ -f "$2/.$file.extracted" ]
        then
            echo "Untaring $file to $2" && tar -zxf "$file" -C "$2" 2>&1
            touch "$2/.$file.extracted"
        else
            echo "Skipped untarring $file because $2/.$file.extracted exists, remove to force untarring"
        fi
    done
}
# Helper to force Ivy to retrieve dependency from cache
# use like:
# cleanLibs 'boost-'
function cleanLibs () {
    for file in ${1}*.tar.gz; do
        if [ -f "$file" ]
        then
            rm -f "$file"
        fi
    done
}

export GIT="git"
export GIT_REPO_ROOT_DIR=`git rev-parse --show-toplevel`

export IVY_CACHE=`git config --get ivy.cache`
export IVY_JAR="/usr/share/java/ivy.jar"

export IVY_FILES_DIR="${GIT_REPO_ROOT_DIR}/Resolve_Deps/ivy_files/"
export IVY_SETTINGS="${GIT_REPO_ROOT_DIR}/Resolve_Deps/ivy_settings/retrieve-ivysettings.xml"
export INI_FILES_DIR="${GIT_REPO_ROOT_DIR}/Resolve_Deps/ini_files/"

#install local copy of ivy if not present
if [ ! -f $IVY_JAR ] 
then
	export IVY_JAR=$HOME"/.ivy2/ivy.jar"
	if [ ! -f $IVY_JAR ]
	then
		rsync -av tbird2.cicf.synamedialabs.com::binaries/ivy/ivy.jar $HOME/.ivy2/
		rc=$?
		if [ $rc -ne 0 ]
		then
			echo "Unable to fetch Ivy, rsync failed with error $rc"
			exit 2
		fi
	fi
fi

# Is ivy cache defined?
if [ -z $IVY_CACHE ]
then
	echo "Ivy cache folder not defined using default folder.ivy2/cache"
	echo ""
	echo "To define an Ivy cache folder to be used by this script, use command:"
	echo ""
	echo " git config ivy.cache <target folder>"
	export IVY_CACHE=$HOME"/.ivy2/cache/"
fi

#Check to see we are in a git environment
if [ -z $GIT_REPO_ROOT_DIR ]
then
        echo "Script needs to be run within a git clone"
        exit 1
else
        echo "Git root directory is $GIT_REPO_ROOT_DIR"
fi

#Check that java is present and executable
if ! [ -x "$(command -v java)" ]; then
    echo 'java command not found or not executable, check PATH ?.'
    exit 1
fi

export LIBS_TARGET=$GIT_REPO_ROOT_DIR/../libs/abr_libs
if [ ! -d $LIBS_TARGET ]
then
  mkdir -p $LIBS_TARGET
fi

fixCachePermissions

pushd "$LIBS_TARGET"
  echo "Extracting 3rd-party libs to $LIBS_TARGET/libs"
  # remove existing dependency files so there are no clashes with updated versions
  cleanLibs boost-
  cleanLibs cryptopp-
  cleanLibs curl-
  cleanLibs google
  cleanLibs zlib-
  cleanLibs openssl-
  # get dependencies from local cache or artifactory
  echo "Fetching libs"
  java -jar ${IVY_JAR} -cache ${IVY_CACHE} -ivy ${IVY_FILES_DIR}"download_abr_libs_ivy.xml" -settings ${IVY_SETTINGS} -retrieve $LIBS_TARGET'/[artifact]-[revision].tar.gz'
  # extract tar-balls to required locations
  echo "Extracting libs"
  untarLibs boost- "$LIBS_TARGET/libs/boost"
  untarLibs cryptopp- "$LIBS_TARGET/libs/cryptopp"
  untarLibs curl- "$LIBS_TARGET/libs/curl"
  untarLibs google "$LIBS_TARGET/libs/gmock"
  untarLibs zlib- "$LIBS_TARGET/libs/zlib"
  untarLibs openssl- "$LIBS_TARGET/libs/openssl"
  echo "Extracted libs"
popd

pushd "$LIBS_TARGET"
  echo "Extracting test files to $LIBS_TARGET/test"
  rm -f abr_test.tar.gz
  java -jar ${IVY_JAR} -cache ${IVY_CACHE} -ivy ${IVY_FILES_DIR}"download_abr_test_ivy.xml" -settings ${IVY_SETTINGS} -retrieve $LIBS_TARGET'/[artifact].tar.gz'
  tar -zxf abr_test.tar.gz
  echo "Extracted test files"
popd

fixCachePermissions

exit 0
