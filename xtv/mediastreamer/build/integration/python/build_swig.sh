#! /bin/bash
set -e

# parse input parameters
while [ $# -gt 0 ] ; do
        case $1 in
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


SWIGVERSION='2.0.2'
PCREVERSION='8.12'
TARBALLS_DIR=`pwd`/../tarballs
PATCH_DIR=${TARBALLS_DIR}/patches/swig

#check if swig was already built
if [ -f ${OUTPUT_DIR}/swig.built ]; then echo "Swig was already built" ; exit 0; fi

rm -Rf ${OUTPUT_DIR}/swig-${SWIGVERSION}
rm -f ${OUTPUT_DIR}/swig.built

#export http_proxy="http://proxy:8080"
# download swig
#wget -c \
#http://downloads.sourceforge.net/project/swig/swig/swig-${SWIGVERSION}\
#/swig-${SWIGVERSION}.tar.gz

# download pcre
#wget ftp://ftp.csx.cam.ac.uk/pub/software/programming/pcre/pcre-${PCREVERSION}.tar.gz

mkdir -p ${OUTPUT_DIR}
cd ${OUTPUT_DIR}

tar -xvvf ${TARBALLS_DIR}/swig-${SWIGVERSION}.tar.gz
cp -f ${TARBALLS_DIR}/pcre-${PCREVERSION}.tar.gz ./swig-${SWIGVERSION}

patch -p0 -i ${PATCH_DIR}/swig_shadow_decl_carray.patch
patch -p0 -i ${PATCH_DIR}/swig_use_memman_api.patch
cd swig-${SWIGVERSION}

./Tools/pcre-build.sh
./configure --disable-ccache --prefix=${OUTPUT_DIR}/swig-exec
make
make install

cd -

touch ${OUTPUT_DIR}/swig.built

