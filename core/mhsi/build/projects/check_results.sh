#!/bin/sh

# The file checks the CUnitAutomated-Results*.xml files for anything strange
# or different from what expected.
# The system expects at least one xml file with valid data in it otherwise
# it will signal the absence of the file or the absence of valid data.
# In particular expected results are:
# Suites:
#  TOTAL = number > 0
#  RUN equal to total
#  SUCCEEDED - NA -
#  FAILED 0
# Test Cases
#  TOTAL = number > 0
#  RUN equal to total
#  SUCCEEDED equal to total
#  FAILED 0
# Assertions
#  TOTAL = number > 0
#  RUN equal to total
#  SUCCEEDED equal to total
#  FAILED 0
#

NUM_RESULTS=`find /NDS/ -name CUnitAutomated-Results*.xml | wc -l`
NUM_LISTINGS=`find /NDS/ -name CUnitAutomated-Listing*.xml | wc -l`
TEMP_FILE="temp.xml"
touch $TEMP_FILE
EXIT_STATUS=FILES_NOT_FOUND

function check_listing {
if [ "${NUM_LISTINGS}" = "${NUM_RESULTS}" ]
then
  if find /NDS/ -name CUnitAutomated-Results*.xml | xargs grep -q CUNIT_RUN_TEST_FAILURE
  then
    find /NDS/ -name CUnitAutomated-Results*.xml | xargs grep -E -H "CUNIT_RUN_TEST_FAILURE|CONDITION|LINE_NUMBER|FILE_NAME"
    EXIT_STATUS=FAIL
    break
  fi
else
  EXIT_STATUS=MISSING_LISTING
fi
}

# the function check_xml is first checking if there are files with name CUnitAutomated-Results[AnyNumber].xml
# if yes then checks if the number of test is equal to the number of test run
# if yes controls that all the SUCCEEDED are greater than 0
# if yes checks that FAILURES are equal to 0
# if any of these checks fails it the function sets EXIT_STATUS to the correct FAIL status.
function check_xml {
cur_dir=`pwd`
cd /NDS/
for file in `ls`
do
  if `echo $file | grep  CUnitAutomated-Results | grep "[0-9*]" | grep -q .xml`
  then
    cat $file | grep -e "<TOTAL>" -e "<RUN>" -e "<SUCCEEDED>" -e "<FAILED>" > $TEMP_FILE
    if [[ -s $TEMP_FILE ]];
    then
      TOTAL=`sed -n 's/.*<TOTAL>\(.*\)<\/TOTAL>.*/\1/p' $TEMP_FILE`
      RUN=`sed -n 's/.*<RUN>\(.*\)<\/RUN>.*/\1/p' $TEMP_FILE`
      SUCCEEDED=`sed -n 's/.*<SUCCEEDED>\(.*\)<\/SUCCEEDED>.*/\1/p' $TEMP_FILE`
      FAILED=`sed -n 's/.*<FAILED>\(.*\)<\/FAILED>.*/\1/p' $TEMP_FILE`
      if [[ $TOTAL == $RUN ]];
      then
        if  ! echo $SUCCEEDED | grep -q " 0 " ;
        then
          if ! echo $FAILED | grep -q '[1-9*]' ;
          then
            EXIT_STATUS=SUCCESS
          else
            # number of failures different from 0
            EXIT_STATUS=FAIL
            FAILURES_NUM=$FAILED
            break
          fi
        else
          # number of successes equal to 0
          EXIT_STATUS=FAIL
          SUCCESS_NUM=$SUCCEEDED
          break
        fi
      else
        # number of tests run different from what expected
        EXIT_STATUS=FAIL
        TOTAL_NUM=$TOTAL
        RUN_NUM=$RUN
        break
      fi
    else
      # no usable result files found
      EXIT_STATUS=FAIL
      FILE_RUN=$file
      break
    fi
  fi # if file is xml
done
cd $cur_dir
}

function print_exit {
if [[ $EXIT_STATUS == "FILES_NOT_FOUND" ]]
then
  echo
  echo TESTOTRON_SET_STATUS_FAIL
  echo "**************************************"
  echo "*** No files with usable results!! ***"
  echo "**************************************"
  echo
  echo "No CUnitAutomated-Results*.xml were found!"
elif [[ $EXIT_STATUS == "FAIL" ]]
then
  echo
  echo TESTOTRON_SET_STATUS_FAIL
  echo "**************************************"
  echo "***** Some of the tests FAILED!! *****"
  echo "**************************************"
  echo
elif [[ $EXIT_STATUS == "MISSING_LISTING" ]]
then
  echo
  echo TESTOTRON_SET_STATUS_FAIL
  echo "*************************************************************************"
  echo "***** Missing Listing files ${NUM_LISTINGS} of ${NUM_RESULTS} found *****"
  echo "*************************************************************************"
  echo
else
  echo
  echo "***********************************"
  echo "***** All of the tests passed *****"
  echo "***********************************"
  echo
fi
}

check_listing
if [[ $EXIT_STATUS == "FILES_NOT_FOUND" ]] && [[ ${NUM_RESULTS} -gt 0 ]]
then
  check_xml
fi
print_exit

