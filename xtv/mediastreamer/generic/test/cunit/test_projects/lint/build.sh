#!/bin/bash

vobs_dir=`echo $PWD | grep -o .*vobs`
view=`pwd | sed 's|\(.*/vobs\).*|\1|'`
current_env=`cleartool catcs | grep /view | sed 's|.*/view/\(.*\)|\1|'`
lint_env=`cat /usr/ms/bin/ms_change_cs_from_view.sh | grep MSL | head -1 | cut -d '=' -f 2`
if [ ! -f "$view/CMS_MEDIA_SERVICES/MSM/build/cruise/ms_lint/build.sh" ] ; then
    switch_env="y"
fi

if [ "$switch_env" = "y" ] ; then
    echo "Calling ms_change_cs to move to environment where lint is available"
    source ms_change_cs_from_view.sh $lint_env n
    echo "Switched environment"
fi

cd $view/CMS_MEDIA_SERVICES/MSM/build
make NDS_BUILD_ROOT=$PWD NDS_PLATFORM=PHI_STM_ST20_OS20_GNS_01 NDS_PROJECT=dummy_ms_test NDS_LINT=xml MS_WARNINGS_AS_ERRORS=true NDS_BUILD_TYPE:=debug NDS_CODE_ORIGIN:=TI LINT_EXEC_PATH:=/users/softlib/LINUX/lint8 LINT_EXEC:=flint
cat lint/mediastreamer.lint.xml | grep "^<issue" | sed 's|number=\"[0-9]\+\" ||g'
num_issues=`cat lint/mediastreamer.lint.xml | grep "^<issue" | wc -l`
echo 
echo "------------------------"
echo " Total of $num_issues Lint issues"
echo "------------------------"
cd -

if [ "$switch_env" = "y" ] && [ ! -z "$current_env" ] ; then
    echo "Calling ms_change_cs to move back to $current_env"
    source ms_change_cs_from_view.sh $current_env n
    echo "Moved back to $current_env"
fi

exit $num_issues
