VOB_ROOT=$1
PLATFORM_DIR=$2
COMPILER_ROOT=$3
COMPILER_PREFIX=$4
LIBRARY_TYPE=$5
DEFAULT_LIBRARY_TYPE="shared"


if [ "$#" -ne 5 ]; then
  echo " "
  echo " "
  echo "***************************************************************************************" >&2
  echo " "
  echo "Usage: ./build.sh <VOB_ROOT>  <PLATFORM_DIR> <COMPILER_ROOT>  <COMPILER_PREFIX> <LIBRARY_TYPE>" >&2
  echo " "
  echo "***************************************************************************************" >&2
  echo " "
  echo " "
  echo "+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++" >&2
  echo " "
  echo "Example: ./build.sh /auto/spvss-evo-git3/pbalgar/code_24082015/code  BLD_CISCO_BCM_MIPS4K_LNUX_MEGACABLE_01 brcm_gcc_x86_linux_01  mipsel-linux-uclibc shared" >&2
  echo "Hint: Please refer project setenv.mk to find the <COMPILER_ROOT>  & <COMPILER_PREFIX> " >&2
  echo " "
  echo "+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++" >&2
  exit 1
fi
if ! [ -e "$1" ]; then
  echo "$1 not found" >&2
  exit 1
fi

if ! [ -d "$1" ]; then
  echo "$1 not a directory" >&2
  exit 1
fi

echo "++++Info: VOB_ROOT -- $VOB_ROOT"
echo "++++Info: PLATFORM_DIR -- $PLATFORM_DIR"
echo "++++Info: COMPILER_ROOT -- $COMPILER_ROOT"
echo "++++Info: COMPILER_PREFIX -- $COMPILER_PREFIX"

if [ "$5" == "$DEFAULT_LIBRARY_TYPE" ]; then 
rm -rf libxmalloc.so
make -f Makefile.shared VOB_ROOT:=$VOB_ROOT PLATFORM_DIR:=$PLATFORM_DIR COMPILER_ROOT:=$COMPILER_ROOT COMPILER_PREFIX:=$COMPILER_PREFIX LIBRARY_TYPE=$LIBRARY_TYPE 
else
rm -rf libxmalloc.a
rm -rf xmalloc.obj
make -f Makefile.static VOB_ROOT:=$VOB_ROOT PLATFORM_DIR:=$PLATFORM_DIR COMPILER_ROOT:=$COMPILER_ROOT COMPILER_PREFIX:=$COMPILER_PREFIX LIBRARY_TYPE=$LIBRARY_TYPE
fi

if [ "$?" -ne 0 ]; then
	echo "BUILD FAILED"
else
	echo "BUILD SUCCESS"
fi
