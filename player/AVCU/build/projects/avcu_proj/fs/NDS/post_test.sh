#!/bin/bash
echo "start post_test.sh"

# Analyze results from outout.txt
awk '/>>>>>>ffextract/ {printf "\n"$6" "} /TEST RESULT/{printf $4}' /NDS/output.txt | tr -d '<>' | awk '$0{print $0" UNKNOWN"}' | awk '{print $2,$1}' > /NDS/results.txt
awk '/AVCU CLIENT TEST/ {printf "\nAVCU CLIENT FAILURE\t" $15}' /NDS/output.txt  >> /NDS/results.txt
awk '/AVCU TEST/ {printf "\nAVCU SERVER FAILURE\t" $14}' /NDS/output.txt  >> /NDS/results.txt

echo "Match  Expected  Actual                   Sample Name                      " >  /NDS/final.log
echo "===========================================================================" >> /NDS/final.log

# Compare final results with expected results
awk 'NR==FNR{a[$2]=$1;next}  {print $1,$2,a[$2],"NOT-RUN"}' /NDS/results.txt /NDS/expected_results.ci.txt | awk '{print $1,$3,$2}' | awk '$1==$2{printf "  V  "} $1!=$2{printf "  X  "} {print "  "$1"  "$2"   "$3}' >> /NDS/final.log
awk '/AVCU CLIENT/ {print $1, $2, $4}' /NDS/results.txt | awk '$3==0{printf "  V  "} $3!=0{printf "  X  "} {print "  "$1"  "$2"   "$3}' >> /NDS/final.log
awk '/AVCU SERVER/ {print $1, $2, $4}' /NDS/results.txt | awk '$3==0{printf "  V  "} $3!=0{printf "  X  "} {print "  "$1"  "$2"   "$3}' >> /NDS/final.log

echo "=================="	>> /NDS/final.log
echo "Final Test Result:"	>> /NDS/final.log
echo "=================="	>> /NDS/final.log

# Sumerize the comparison
# If at least one test wasn't match with expected result, fail the suite
if grep "  X  " /NDS/final.log > /dev/null ; then
	echo "RESULT=FAIL" 		>> /NDS/final.log
else 
	echo "RESULT=PASS" 		>> /NDS/final.log
fi

cat /NDS/final.log >> /NDS/results.txt

# Files involved:
# /NDS/output.txt				The log output of the AVCU test process
# /NDS/expected_results.ci.txt	Enumerates the expected result for each of the samples in this test suite.
# /NDS/results.txt				According to output.txt, enumerates the result of each 
#								sample (SUCCESS/FAILURE/UNKNOWN[If no result found in output.txt])
# /NDS/final.log				According to results.txt, for each sample prints the expected result 
#								(taken from /NDS/expected_results.ci.txt), actual result (taken from results.txt),
#								and decides if those are match (V checked if expected==actual, else X is checked).
#								[If a sample mentioned in expected_results.ci.txt but not in results.txt(means - 
#								not found in output.txt), the "actual" result will be "NOT-RUN"]
#								At last, if not even one "X" is found, the suite test entitled as RESULT=PASS.
#								This is the file CI watch to conclude the test final result.
