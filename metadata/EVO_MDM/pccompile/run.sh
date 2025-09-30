#mkdir C:/Server_Images
#cp Server_Images/*.jpg C:/Server_Images/.
#export CYGWIN="$CYGWIN error_start=gdb -nw %1 %2"
rm -fr objects/*
rm -fr HDD/*
rm -fr mdm.e*
#rm -fr *.db
rm -fr log.txt
rm -fr OFS_Images/*
cp Makefiles/MAIN_makefile makefile
make
if [ -f mdm.exe ];
then
#./Server_Images/hfs.exe &
./mdm.exe > log.txt
else
echo "File mdm.exe does not exist."
exit
fi