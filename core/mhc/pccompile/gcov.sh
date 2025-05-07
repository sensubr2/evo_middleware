rm -fr objects/*
rm -fr mhc.e*
rm -fr log.txt
cp Makefiles/GCOV_makefile makefile
make
if [ -f mhc.exe ];
then
./mhc.exe > log.txt
lcov -t "MHC CODE COVERAGE REPORT" -o code_coverage.info -c -d objects/. -b ./../pccompile/
genhtml -o CodeCoverage_Report code_coverage.info
#cygstart CodeCoverage_Report/index.html
else
echo "File mhc.exe does not Exit."
exit
fi