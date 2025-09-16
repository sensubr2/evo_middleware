#!/bin/sh

library_name=$1 # first param is the full path to the liabrary (.../libmediastreamer.a)
compiler=$2 # Second parameter is a full path to the compiler (.../mips-linux-uclibc-gcc) 
max_frame_size=$3 # The third and last parameter is the maximum stack frame size. 
                  #If any frame larger than this value is found, the function name 
                  # is size is printed and the script returns an error (which will fail the build)
	
# We do not have the path to the objdump utility since it is not used in the build process. 
# We therefore find the objdump utility according to the path to the compiler.
objdump=`echo $compiler | sed 's|gcc$|objdump|g'`

# We use the objdump utility in the toolchain to disassembly the library binary
$objdump -C -D $library_name > $library_name.disassembly

# We now can run the parser (which was pre-compiled using compile_parser.sh) 
# to parse the disassembly and look for large stack frames
echo ./parse_disassembly_large_stack $library_name.disassembly $max_frame_size
./parse_disassembly_large_stack $library_name.disassembly $max_frame_size
res=$?

if [ $res -eq 1 ] ; then
    echo "**********************************"
    echo "Error: large stack frame(s) found!"
    echo "**********************************"
    echo ""
fi


# return result of the parser. Will be zero if no large frames found. Otherwise 1
exit $res
