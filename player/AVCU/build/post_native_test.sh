#!/bin/bash

# Analyze results from outout.txt
awk '/>>>>>>ffextract/ {printf "\n"$6" "} /TEST RESULT/{printf $4}' logs_and_reports/run_cunit_on_native.log  | tr -d '<>' | awk '$0{print $0" UNKNOWN"}' | awk '{print $2,$1}' > results.txt
awk '/AVCU CLIENT TEST/ {printf "\nAVCU CLIENT FAILURE\t" $15}' logs_and_reports/run_cunit_on_native.log  >> results.txt
awk '/AVCU TEST/ {printf "\nAVCU SERVER FAILURE\t" $14}' logs_and_reports/run_cunit_on_native.log  >> results.txt

echo "Match  Expected  Actual                   Sample Name                      " >  final.log
echo "===========================================================================" >> final.log

# Compare final results with expected results
awk 'NR==FNR{a[$2]=$1;next}  {print $1,$2,a[$2],"NOT-RUN"}' results.txt expected_results.txt | awk '{print $1,$3,$2}' | awk '$1==$2{printf "  V  "} $1!=$2{printf "  X  "} {print "  "$1"  "$2"   "$3}' >> final.log
awk '/AVCU CLIENT/ {print $1, $2, $4}' results.txt | awk '$3==0{printf "  V  "} $3!=0{printf "  X  "} {print "  "$1"  "$2"   "$3}' >> final.log
awk '/AVCU SERVER/ {print $1, $2, $4}' results.txt | awk '$3==0{printf "  V  "} $3!=0{printf "  X  "} {print "  "$1"  "$2"   "$3}' >> final.log

echo "=================="	>> final.log
echo "Final Test Result:"	>> final.log
echo "=================="	>> final.log

# Sumerize the comparison
# If at least one test wasn't match with expected result, fail the suite
if grep "  X  " final.log > /dev/null ; then
	echo "RESULT=FAIL" 		>> final.log
else
	echo "RESULT=PASS" 		>> final.log
fi

cat final.log

# Files involved:
# logs_and_reports/run_cunit_on_native.log			The log output of the AVCU test process
# expected_results.txt						Enumerates the expected result for each of the samples in this test suite.
# results.txt							According to output.txt, enumerates the result of each 
#								sample (SUCCESS/FAILURE/UNKNOWN[If no result found in output.txt])
# final.log							According to results.txt, for each sample prints the expected result 
#								(taken from /NDS/expected_results.ci.txt), actual result (taken from results.txt),
#								and decides if those are match (V checked if expected==actual, else X is checked).
#								[If a sample mentioned in expected_results.ci.txt but not in results.txt(means - 
#								not found in output.txt), the "actual" result will be "NOT-RUN"]
#								At last, if not even one "X" is found, the suite test entitled as RESULT=PASS.
#								This is the file CI watch to conclude the test final result.
