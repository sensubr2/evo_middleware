#!/bin/bash

#### Usage of this script
### 1°) Copy the result of the compilation <platform>/NDS into <my_DIR>.
###     For instance : ./makecomponent.sh --platform upgw-sam0601 --buildroot /tmp --buildtype <release/debug> --clean
### 2°) Choose as input parameter the directory used in the --buildtype option : 
###      for --buildtype release : release
###      for --buildtype release : release_dbg
####     For instance :  ./build_files.sh release


DIR_TO_SET="release"

##echo $1
##echo $2

PATTERN1=`grep "INSTALL_PREFIX=" ../../../../../WEBKITQT48_SRC/build/projects/fusion2_webkitqt48/compil_webkitqt48.sh | cut -d "=" -f 2`
PATTERN=`echo $PATTERN1 | awk -F\" '{ print $2}'`
echo "prefix  is $PATTERN"


if [ "2" != "$#" ]
then
  echo "### 2 arguments are needed"
  echo "### Usage is : ./build_files.sh <inputDir> <buildType>  ###"
  ERROR=1;
else
  if [ -z $1 ]
  then
      echo "### You should enter an input directory"
      echo "### Usage is : ./build_files.sh <inputDir> <buildType>  ###"
      ERROR=1
  else
      echo "### Input directory is : $1  ###"

  ######
      if [ -z $1 ]
      then
         echo "### You should enter a build type release or release_dbg ###"
         echo "### Usage is : ./build_files.sh <inputDir> <buildType>  ###"
         ERROR=1
      else

       ####
         if [ "release_dbg" == "$2" ]
         then
             DIR_TO_SET="release_dbg"
             RES=`ls $1$PATTERN | wc -l`
             if [ "0" == "$RES" ]
             then
                 ERROR=1
                 echo "directory $1$PATTERN does not exist "
             else 
                 ERROR=0
              fi
         else
            if [ "release" == "$2" ]
            then
               DIR_TO_SET="release"
               RES=`ls $1$PATTERN | wc -l`
               if [ "0" == "$RES" ]
               then
                  ERROR=1
                  echo "directory $1$PATTERN does not exist "
               else 
                  ERROR=0
               fi

            else
               echo "### Usage is : ./build_files.sh <inputDir> release or ./build_files.sh <inputDir>  release_dbg ###"
               ERROR=1
            fi
         fi 
       #### 
      fi
  ######
  fi

fi




if [ "0" == "$ERROR" ]
then

## Set the activity
/opt/rational/clearcase/bin/cleartool setactivity `/opt/rational/clearcase/bin/cleartool lsactivity | cut -d ' ' -f 3  | head -1 `



#Use clearfsimport
time /opt/rational/clearcase/bin/clearfsimport -recurse -rmname -nsetevent $1$PATTERN/* $PWD/$DIR_TO_SET

## unset the activity
/opt/rational/clearcase/bin/cleartool  setact -none


fi


