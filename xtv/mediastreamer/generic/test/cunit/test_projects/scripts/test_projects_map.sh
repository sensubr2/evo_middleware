#!/bin/sh

if [ `pwd | sed "s|.*/||"` != "scripts" ] ; then
    echo "$0 must be run from /"scripts/" directory"
    exit 1
fi

all_tests_index=0
short_tests_index=0
for project in `ls ../`
  do
  params_file=../$project/proj_params
  if [ -f $params_file ] ; then
      if [ `grep -c "SHOW_IN_AUTO_RUN=true" $params_file` == 1 ] ; then
          TEST_PROJECTS_ARRAY[$all_tests_index]=$project
	  TEST_PROJECTS_ARRAY_IS_MULTI_PLATFORM[$all_tests_index]=0
          TEST_PROJECTS_ARRAY_BUILD_ONLY[$all_tests_index]=`grep -c "BUILD_ONLY=true" $params_file`
	  TEST_PROJECTS_ARRAY_BUILDS[$all_tests_index]=$project
	  if [ `grep -c "AUTO_RUN_SHORT=true" $params_file` == 1 ] ; then
	      SHORT_RUN_PROJECT_SUBSET[$short_tests_index]=$all_tests_index
	      short_tests_index=$[$short_tests_index+1]
	  fi
          all_tests_index=$[$all_tests_index+1]
      fi
  fi
  params_file=../$project/multi_platform_proj_params
  if [ -f $params_file ] ; then
      if [ `grep -c "SHOW_IN_AUTO_RUN=true" $params_file` == 1 ] ; then
          TEST_PROJECTS_ARRAY[$all_tests_index]=$project
	  TEST_PROJECTS_ARRAY_IS_MULTI_PLATFORM[$all_tests_index]=1 #mark it as multi platform (not used today)
	  TEST_PROJECTS_ARRAY_BUILD_ONLY[$all_tests_index]=`grep -c "BUILD_ONLY=true" $params_file`
	  TEST_PROJECTS_ARRAY_BUILDS[$all_tests_index]="`grep MASTER_TEST_PROJECT $params_file | sed 's|.*=\(.*\)|\1|g'` `grep SLAVE_TEST_PROJECT $params_file | sed 's|.*=\(.*\)|\1|g'`" # will store the master's test project then space and then the slave test project
	  if [ `grep -c "AUTO_RUN_SHORT=true" $params_file` == 1 ] ; then
	      SHORT_RUN_PROJECT_SUBSET[$short_tests_index]=$all_tests_index
	      short_tests_index=$[$short_tests_index+1]
	  fi
          all_tests_index=$[$all_tests_index+1]
      fi
  fi
done
