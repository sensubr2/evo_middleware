set -e

PYTHONVERSION='2.6.6'
ZLIBVERSION='1.2.5'
HOST_PATH=${PATH}
TARGET_PATH=''
TARGET_PREFIX=''
CURR_DIR=`pwd`
ARCH=''
ENDIAN=''
OUTPUT_DIR=''

while [ $# -gt 0 ] ; do
	case $1 in
		--arch)
			shift
			ARCH=$1
			shift
			;;
		--target-path)
			shift
			TARGET_PATH=$1
			shift
			;;
		--endian)
			shift
			ENDIAN=$1
			shift
			;;
		--output-dir)
			shift
			OUTPUT_DIR=$1
			shift
			;;

		*)
			if echo "$1" | fgrep "-" >/dev/null
			then
				echo "Unsupported option <$1>"
				Usage
				exit 6
			fi
			break
	esac
done

# The proper ARCH for MIPS Little Endian is mipsel, not mips
if [[ ${ENDIAN} = "LittleEndian" && ${ARCH} = "mips" ]]; then
	ARCH="mipsel"	
fi

TARGET_PREFIX=${ARCH}-linux
TARBALLS_DIR=${CURR_DIR}/../tarballs
PATCH_DIR=${TARBALLS_DIR}/patches/python

if [ -f ${OUTPUT_DIR}/python.built ]; then echo "Python was already built" ; exit 0; fi

mkdir -p ${OUTPUT_DIR}
cd ${OUTPUT_DIR}
# download zlib 
# export http_proxy="http://proxy:8080"  
#wget -c http://zlib.net/zlib-$ZLIBVERSION.tar.gz
tar -xvvf ${TARBALLS_DIR}/zlib-${ZLIBVERSION}.tar.gz

# compile zlib
cd zlib-${ZLIBVERSION}
export PATH=${TARGET_PATH}

# ZLib doesn't follow the normal conventions for cross compilation
LDSHARED="${TARGET_PREFIX}-gcc -shared -Wl,-soname,libz.so.1" CC=${TARGET_PREFIX}-gcc CXX=${TARGET_PREFIX}-g++ AR=${TARGET_PREFIX}-ar RANLIB=${TARGET_PREFIX}-ranlib \
LDSHARED="${TARGET_PREFIX}-gcc -shared " CC=${TARGET_PREFIX}-gcc CXX=${TARGET_PREFIX}-g++ AR=${TARGET_PREFIX}-ar RANLIB=${TARGET_PREFIX}-ranlib \
./configure --shared --prefix=$OUTPUT_DIR/zlib
make
make install 

cd -

# download python
#TODO check if file exists before download
#wget -c http://www.python.org/ftp/python/$PYTHONVERSION/Python-$PYTHONVERSION.tar.bz2
#TODO: do the whole process in the output directory...
tar -xjvf ${TARBALLS_DIR}/Python-${PYTHONVERSION}.tar.bz2

# First, we compile a version of python to be used on the host. We don't want to rely on whatever they have
cd Python-${PYTHONVERSION}
export PATH=${HOST_PATH}
./configure
make clean
make python Parser/pgen
mv -f python hostpython
mv -f Parser/pgen Parser/hostpgen
make distclean

# Now, compile Python for the STB
patch -p1 < ${PATCH_DIR}/Python-${PYTHONVERSION}-xcompile.patch
patch -p1 < ${PATCH_DIR}/Python-${PYTHONVERSION}-use_memman_api.patch
patch -p1 < ${PATCH_DIR}/Python-${PYTHONVERSION}-memman_to_malloc_for_interp.patch
export PATH=${TARGET_PATH}

CC=${TARGET_PREFIX}-gcc CXX=${TARGET_PREFIX}-g++ AR=${TARGET_PREFIX}-ar RANLIB=${TARGET_PREFIX}-ranlib \
	CFLAGS="--no-strict-aliasing -I${OUTPUT_DIR}/zlib/include -I${CURR_DIR}/../inc" \
	LDFLAGS="-L${OUTPUT_DIR}/zlib/lib" \
	./configure --enable-shared --host=${TARGET_PREFIX} --target=${TARGET_PREFIX} --prefix=${OUTPUT_DIR}/python 
# --without-pymalloc

make HOSTPYTHON=./hostpython HOSTPGEN=./Parser/hostpgen \
	BLDSHARED="${TARGET_PREFIX}-gcc -shared" CROSS_COMPILE=${TARGET_PREFIX}- \
	CROSS_COMPILE_TARGET=yes 

make install HOSTPYTHON=./hostpython HOSTPGEN=./Parser/hostpgen \
	BLDSHARED="${TARGET_PREFIX}-gcc -shared" CROSS_COMPILE=${TARGET_PREFIX}- \
	CROSS_COMPILE_TARGET=yes

find ${OUTPUT_DIR}/python -type f -iname "*.py[co]" | xargs rm

cd ${CURR_DIR}

touch ${OUTPUT_DIR}/python.built
chmod u+w,g+w ${OUTPUT_DIR} -R

echo "Finished building Python"
