# need to start a view first
set -e

if [[ $# != 2 ]];then
	echo "wrong argument count"
	echo "Usage: make_<platform>.sh VIEW_ROOT DESTINATION"
	echo "e.g. make_BLD_UPCH_SAMVGW_INTELGRV_LNUX_01.sh /view/rbrook_msl_integration_gwp/vobs /users/rbrook/pty_dir"
	echo
	exit 1
fi

#first argument is the view root
#e.g. /view/rbrook_msl_integration_gwp/vobs
view_root=$1
#second argument is the destination for the exe file
dest=$2

#in case somebody 'source' this file
cur_dir=`pwd`

#make sure view exsists
cd  $view_root
cd $view_root/CMS_INTEGRATION/msa/build/integration/msl/automation/elliottslaughter-pty

#this is where the compiler for this platform is
export TOOLCHAIN_PATH=$view_root/FUSIONOS_5/BLD_UPCH_SAMVGW_INTELGRV_LNUX_01/platform_cfg/linux/compiler/i686_gcc_x86_linux_01/i686-linux-elf/

export TARGET_PREFIX=i686-cm

export PATH=$TOOLCHAIN_PATH/bin/:$PATH
export CC=$TOOLCHAIN_PATH/bin/$TARGET_PREFIX-linux-gcc
export GCC=$TOOLCHAIN_PATH/bin/$TARGET_PREFIX-uclibc-gcc

#erease previous exe if exsists
test -f $dest./pty && rm -f $dest/pty

make

if [[ $dest != $cur_dir ]];then
	mv -f ./pty $dest
fi

rm -f pty.o test_args test_args.o test_bad test_bad.o test_good test_good.o

cd $cur_dir