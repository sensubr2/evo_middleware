##  File: myc.sh
##	Module: XTVFS testing on the PC
##  Description: builds xtvfs_process for PC. 
##	Location" build_root_comp
##	must specify one argument: debug or release
##	can also specify [clean] [3TB] [init]
##	stores resulting image in C:\tests\temp
##	Updated: July 2014 D. Shavit
ERR=0

if [ $# -le 0 ]
	then
		ERR=1
fi

if [ x$1 = x"help" ]
then
		ERR=1
fi

if [ $ERR -eq 1 ]
then
	./NWNP/nds/xtvser/xtvfs/compile-NWNP.sh help "myc.sh"
	exit 1
fi

BUILD_TYPE=$1
shift 1

./NWNP/nds/xtvser/xtvfs/compile-NWNP.sh $BUILD_TYPE c:/tests/temp $* VS=_vs8
