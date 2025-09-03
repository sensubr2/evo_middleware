#!/bin/tcsh

rm -rf test
mkdir test
cd test

foreach h ( ../nds/*.h )
set h=`echo $h | sed 's/\.\.\/nds\/\(.*\.h\)/\1/'`
set c=`echo $h | sed 's/\(.*\).h$/\1.c/'`
set x=`echo $h | sed 's/\(.*\).h$/\1.x/'`
echo '######' $h '######'
echo '#include <'$h'>' > $c
echo 'void dummy (void) { return; };' >> $c
gcc -Wall -I../nds -o wibble.o -c $c >& $x && rm $x
rm $c wibble.o
if (-e $x) cat $x
end

cd ..
echo '### Here follows the list of files containing compilation errors. ###'
ls test/*
echo '### End of (hopefully empty) list ###'
