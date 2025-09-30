#mkdir C:/Server_Images
#cp Server_Images/*.jpg C:/Server_Images/.
#export CYGWIN="$CYGWIN error_start=gdb -nw %1 %2"
rm -fr objects/*
rm -fr HDD/*
rm -fr mdm.e*
#rm -fr *.db
rm -fr log.txt
rm -fr OFS_Images/*
cp Makefiles/GCOV_makefile makefile
make
if [ -f mdm.exe ];
then
#./Server_Images/hfs.exe &
./mdm.exe > log.txt
lcov -o code_coverage.info -c -d objects/. -b ./../pccompile/
genhtml -o CodeCoverage_Report code_coverage.info
#cygstart CodeCoverage_Report/index.html
else
echo "File mdm.exe does not exist."
exit
fi