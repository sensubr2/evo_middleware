#! /bin/sh
 
TREE_ROOT=`cygpath -m "$NDS_ROOT"`

export LABRAT_CONFIG_DIR=$TREE_ROOT/$TARGET/$NDS/xtvser/$LRT_COMP/test/labrat/config
export LABRAT_DIR=$TREE_ROOT/$TARGET/$NDS/xtvser/test_tools/labrat
export BUILD_OUTPUT_ROOT=c:/legacy/build

if [ "$RCM_BUILD" = "TRUE" ]
then BUILD_OUTPUT_ROOT=c:/legacy/$RCM_PROJ/$BUILD_TYPE/build
fi
