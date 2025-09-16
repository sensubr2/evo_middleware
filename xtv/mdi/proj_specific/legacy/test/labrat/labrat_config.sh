#! /bin/sh

TREE_ROOT=`cygpath -m "$NDS_ROOT"`


export LABRAT_CONFIG_DIR=$TREE_ROOT/$TARGET/$NDS/xtvser/$LRT_COMP/test/labrat/config
export LABRAT_DIR=$TREE_ROOT/$TARGET/$NDS/xtvser/test_tools/labrat
echo +++ $LABRAT_DIR
export BUILD_OUTPUT_ROOT=c:/legacy/build
