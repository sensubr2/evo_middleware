function usage()
{
    echo ""
    echo "./build_ssl.sh <options> <command>"
    echo "      Eg: ./build_ssl.sh --target=aophysb3_IVP --cross-compiler-version=stbgcc-6.3-1.8  install configure make uninstall"
    echo ""
    echo "Options:"
    echo "  -h --help"
    echo "  --target=<TARGET>   Supported Targets: BCM7346, BCM7252S, BCM7356,BCM7278, aophysb2_IVP, enphysb3_IVP, sdpkb1_IVP, aophysb4_IVP, aophysb3_IVP, enphysb4_IVP, biphyskm1_IVP, enphysb1_IVP, unozhymtk1_IVP, aozhykb1_IVP, aozhysb1_IVP, aophysb5_IVP, aophysb5_IVP_v, aophysb3_IVP_v, aozhykb1_IVP_v, bnphykb1_IVP_v"
    echo "  --version=<SSL_VERSION>  Supported SSL version: 1_1_1c (default: 1_1_1g)"
    echo "  --cross-compiler-version   cross compiler version to build the SSL"
    echo ""
    echo "Command:"
    echo "  configure"
    echo "  make"
    echo "  distclean"
    echo "  install"
    echo "  uninstall"
    echo ""
}


TARGET=aophysb3_IVP
SSL_VERSION=1_1_1g
CROSS_COMPILER_VERSION="stbgcc-6.3-1.8"

#parse command line arguments
while [ "$1" != "" ]; do
    PARAM=`echo $1 | awk -F= '{print $1}'`
    VALUE=`echo $1 | awk -F= '{print $2}'`
    case $PARAM in
        -h | --help)
            usage
            exit
            ;;
        --cross-compiler-version)
            CROSS_COMPILER_VERSION=$VALUE
            ;;
        --target)
            TARGET=$VALUE
            ;;
        --version)
            SSL_VERSION=$VALUE
            ;;
        configure)
            COMMAND="$COMMAND configure"
            ;;
        make)
            COMMAND="$COMMAND make"
            ;;
        uninstall)
            COMMAND="$COMMAND uninstall"
            ;;
        install)
            COMMAND="$COMMAND install"
            ;;
        distclean)
            COMMAND="$COMMAND distclean"
            ;;
        *)
            usage
            exit
            ;;
    esac
    shift
done


#execute make if no arguments are passed
if [ "$COMMAND" == "" ]
then
    COMMAND=make
fi

case $TARGET in
    BCM7346)
        TOOLCHAIN_PATH=$PWD/../BLD_REF_BCM7346_LNUX_02/platform_cfg/linux/compiler/stbgcc-4.8-0.5/bin/
        TOOLCHAIN_PREFIX=mipsel-linux-gnu-
        DEST_CPU=linux-mipsel
        ARCH_VARIANT=linux-mips32
        OUT_DIR=$PWD/libs/$SSL_VERSION/out/REF_BCM7346_LNUX_02
        ;;
    BCM7252S)
        TOOLCHAIN_PATH=$PWD/../BLD_IB_BCM97252S_BCM7252S_LNUX_01/platform_cfg/linux/compiler/stbgcc-4.8-1.4/bin/
        TOOLCHAIN_PREFIX=aarch64-unknown-linux-gnueabi-
        DEST_CPU=arm64
        ARCH_VARIANT=linux-aarch64
        OUT_DIR=$PWD/libs/$SSL_VERSION/out/IB_BCM97252S_BCM7252S_LNUX_01
        ;;
    BCM7356)
        TOOLCHAIN_PATH=$PWD/../BLD_SKYNZ_KAONNS1120_BCM7356_LNUX_01/platform_cfg/linux/compiler/brcm_gcc_x86_linux_06/bin/
        TOOLCHAIN_PREFIX=mipsel-linux-gnu-
        DEST_CPU=linux-mipsel
        ARCH_VARIANT=linux-mips32
        OUT_DIR=$PWD/libs/$SSL_VERSION/out/SKYNZ_KAONNS1120_BCM7356_LNUX_01
        ;;
    aophysb2_IVP)
        TOOLCHAIN_PATH=$PWD/../BLD_SAM_BCM_MIPS4K_LNUX_ASTRO_06/platform_cfg/linux/compiler/brcm_gcc_x86_linux_06/bin/
        TOOLCHAIN_PREFIX=mipsel-linux-gnu-
        DEST_CPU=linux-mipsel
        ARCH_VARIANT=linux-mips32
        OUT_DIR=$PWD/libs/$SSL_VERSION/out/SAM_BCM_MIPS4K_LNUX_ASTRO_06
        ;;
    enphysb3_IVP)
        TOOLCHAIN_PATH=$PWD/../BLD_SAM_BCM_MIPS4K_LNUX_ASTRO_06/platform_cfg/linux/compiler/brcm_gcc_x86_linux_06/bin/
        TOOLCHAIN_PREFIX=mipsel-linux-gnu-
        DEST_CPU=linux-mipsel
        ARCH_VARIANT=linux-mips32
        OUT_DIR=$PWD/libs/$SSL_VERSION/out/SAM_BCM_MIPS4K_LNUX_ASTRO_06
        ;;
    aophysb3_IVP)
        TOOLCHAIN_PATH=$PWD/../BLD_SAM_BCM_AARCH64_LNUX_ASTRO_08/platform_cfg/linux/compiler/$CROSS_COMPILER_VERSION/bin/
        TOOLCHAIN_PREFIX=aarch64-unknown-linux-gnueabi-
        DEST_CPU=arm64
        ARCH_VARIANT=linux-aarch64
        OUT_DIR=$PWD/libs/$SSL_VERSION/out/SAM_BCM_AARCH64_LNUX_ASTRO_08
        ;;
    enphysb4_IVP)
        TOOLCHAIN_PATH=$PWD/../BLD_SAM_BCM_AARCH64_LNUX_ASTRO_08/platform_cfg/linux/compiler/brcm_gcc_x86_linux_07/bin/
        TOOLCHAIN_PREFIX=aarch64-unknown-linux-gnueabi-
        DEST_CPU=arm64
        ARCH_VARIANT=linux-aarch64
        OUT_DIR=$PWD/libs/$SSL_VERSION/out/SAM_BCM_AARCH64_LNUX_ASTRO_08
        ;;
    bnphykb1_IVP)
        CROSS_COMPILER_VERSION="stbgcc-8.3-0.4"
        TOOLCHAIN_PATH=$PWD/../BLD_KAON_BCM_72180_AARCH64_LINUX_BEIN_01/platform_cfg/linux/compiler/stbgcc-8.3-0.4/bin/
        TOOLCHAIN_PREFIX=aarch64-unknown-linux-gnu-
        DEST_CPU=arm64
        ARCH_VARIANT=linux-aarch64
        OUT_DIR=$PWD/libs/$SSL_VERSION/out/KAON_BCM_72180_AARCH64_LINUX_BEIN_01
        ;;
    biphyskm1_IVP)
        TOOLCHAIN_PATH=$PWD/../BLD_SAM_BCM_AARCH64_LNUX_ASTRO_08/platform_cfg/linux/compiler/brcm_gcc_x86_linux_07/bin/
        TOOLCHAIN_PREFIX=aarch64-unknown-linux-gnueabi-
        DEST_CPU=arm64
        ARCH_VARIANT=linux-aarch64
        OUT_DIR=$PWD/libs/$SSL_VERSION/out/SAM_BCM_AARCH64_LNUX_ASTRO_08
        ;;
    enphysb1_IVP)
        TOOLCHAIN_PATH=$PWD/../BLD_SAM_BCM_AARCH64_LNUX_ASTRO_08/platform_cfg/linux/compiler/brcm_gcc_x86_linux_07/bin/
        TOOLCHAIN_PREFIX=aarch64-unknown-linux-gnueabi-
        DEST_CPU=arm64
        ARCH_VARIANT=linux-aarch64
        OUT_DIR=$PWD/libs/$SSL_VERSION/out/SAM_BCM_AARCH64_LNUX_ASTRO_08
        ;;
    sdpkb1_IVP)
        TOOLCHAIN_PATH=$PWD/../BLD_KAON_BCM_MIPS4K_LNUX_SKYNZ_01/platform_cfg/linux/compiler/brcm_gcc_x86_linux_06/bin/
        TOOLCHAIN_PREFIX=mipsel-linux-gnu-
        DEST_CPU=linux-mipsel
        ARCH_VARIANT=linux-mips32
        OUT_DIR=$PWD/libs/$SSL_VERSION/out/KAON_BCM_MIPS4K_LNUX_SKYNZ_01
        ;;
    aophysb4_IVP)
        TOOLCHAIN_PATH=$PWD/../BLD_KAON_BCM_MIPS4K_LNUX_SKYNZ_01/platform_cfg/linux/compiler/brcm_gcc_x86_linux_06/bin/
        TOOLCHAIN_PREFIX=mipsel-linux-gnu-
        DEST_CPU=linux-mipsel
        ARCH_VARIANT=linux-mips32
        OUT_DIR=$PWD/libs/$SSL_VERSION/out/KAON_BCM_MIPS4K_LNUX_SKYNZ_01
        ;;
    BCM7268)
        TOOLCHAIN_PATH=$PWD/../BLD_REF_IBBR_BCM97268_BCM7268_LNUX_01/platform_cfg/linux/compiler/stbgcc-4.8-1.5/bin/
        TOOLCHAIN_PREFIX=aarch64-unknown-linux-gnueabi-
        DEST_CPU=arm64
        ARCH_VARIANT=linux-aarch64
        OUT_DIR=$PWD/libs/$SSL_VERSION/out/REF_IBBR_BCM97268_BCM7268_LNUX_01
        ;;
    BCM72604)
        TOOLCHAIN_PATH=$PWD/../BLD_REF_IBBR_BCM972604_BCM72604_LNUX_01/platform_cfg/linux/compiler/stbgcc-4.8-1.5/bin/
        TOOLCHAIN_PREFIX=aarch64-unknown-linux-gnueabi-
        DEST_CPU=arm64
        ARCH_VARIANT=linux-aarch64
        OUT_DIR=$PWD/libs/$SSL_VERSION/out/REF_IBBR_BCM972604_BCM72604_LNUX_01
        ;;
    TCH72604)
        TOOLCHAIN_PATH=$PWD/../BLD_TCH_HMC_BCM72604_ARM_LNUX_SKYMX_01/platform_cfg/linux/compiler/stbgcc-4.8-1.6/bin/
        TOOLCHAIN_PREFIX=aarch64-unknown-linux-gnueabi-
        DEST_CPU=arm64
        ARCH_VARIANT=linux-aarch64
        OUT_DIR=$PWD/libs/$SSL_VERSION/out/TCH_HMC_BCM72604_ARM_LNUX_SKYMX_01
        ;;
    BCM7278)
        TOOLCHAIN_PATH=$PWD/../BLD_TCH_HMG_BCM7278_ARM_LNUX_SKYMX_01/platform_cfg/linux/compiler/stbgcc-6.3-1.2/bin/
        TOOLCHAIN_PREFIX=aarch64-unknown-linux-gnueabi-
        DEST_CPU=arm64
        ARCH_VARIANT=linux-aarch64
        OUT_DIR=$PWD/libs/$SSL_VERSION/out/TCH_HMG_BCM7278_ARM_LNUX_SKYMX_01
        ;;
    BCM7271)
        TOOLCHAIN_PATH=$PWD/../BLD_REF_BCM97271_BCM7271_LNUX_01/platform_cfg/linux/compiler/stbgcc-6.3-1.2/bin/
        TOOLCHAIN_PREFIX=aarch64-unknown-linux-gnueabi-
        DEST_CPU=arm64
        ARCH_VARIANT=linux-aarch64
        OUT_DIR=$PWD/libs/$SSL_VERSION/out/BLD_REF_BCM97271_BCM7271_LNUX_01
        ;;
    unozhymtk1_IVP)
        TOOLCHAIN_PATH=$PWD/../BLD_MTK_K6_AARCH64_LNUX_UNO_01/platform_cfg/linux/compiler/mtk_gcc_x86_linux_01/bin/
        TOOLCHAIN_PREFIX=aarch64-linux-gnu-
        DEST_CPU=arm64
        ARCH_VARIANT=linux-aarch64
        OUT_DIR=$PWD/libs/$SSL_VERSION/out/MTK_K6_AARCH64_LNUX_UNO_01
        ;;
    aozhykb1_IVP)
        TOOLCHAIN_PATH=$PWD/../BLD_KAON_BCM73571_AARCH64_LNUX_ASTRO_01/platform_cfg/linux/compiler/$CROSS_COMPILER_VERSION/bin/
        TOOLCHAIN_PREFIX=aarch64-linux-
        DEST_CPU=arm64
        ARCH_VARIANT=linux-aarch64
        OUT_DIR=$PWD/libs/$SSL_VERSION/out/KAON_BCM73571_AARCH64_LNUX_ASTRO_01
        ;;
    aozhysb1_IVP)
        TOOLCHAIN_PATH=$PWD/../BLD_SAM_BCM73571_AARCH64_LNUX_ASTRO_01/platform_cfg/linux/compiler/$CROSS_COMPILER_VERSION/bin/
        TOOLCHAIN_PREFIX=aarch64-linux-
        DEST_CPU=arm64
        ARCH_VARIANT=linux-aarch64
        OUT_DIR=$PWD/libs/$SSL_VERSION/out/SAM_BCM73571_AARCH64_LNUX_ASTRO_01
        ;;
    aophysb5_IVP)
        TOOLCHAIN_PATH=$PWD/../BLD_SAM_BCM72180_AARCH64_LNUX_ASTRO_09/platform_cfg/linux/compiler/$CROSS_COMPILER_VERSION/bin/
        TOOLCHAIN_PREFIX=aarch64-linux-
        DEST_CPU=arm64
        ARCH_VARIANT=linux-aarch64
        OUT_DIR=$PWD/libs/$SSL_VERSION/out/SAM_BCM72180_AARCH64_LNUX_ASTRO_09
        ;;
    aophysb5_IVP_v | aophysb3_IVP_v | aozhykb1_IVP_v | bnphykb1_IVP_v)
        TOOLCHAIN_PATH=$PWD/../BLD_VSTB_X86_64BIT_LINUX_01/platform_cfg/linux/compiler/$CROSS_COMPILER_VERSION/bin/
        TOOLCHAIN_PREFIX=x86_64-nptl-linux-gnu-
        DEST_CPU=x86_64
        ARCH_VARIANT=linux-x86_64
        OUT_DIR=$PWD/libs/$SSL_VERSION/out/VSTB_X86_64BIT_LINUX_01
        ;;
    *)
        echo "Undefined target. Supported Targets are: BCM7346, BCM7252S, BCM7356 , BCM7268, BCM7278, BCM7271 TCH72604"
        exit
        ;;
esac

export PATH=$TOOLCHAIN_PATH:$PATH
echo $PATH

for i in $COMMAND; do
    case $i in
    install)
        cd $PWD/libs/$SSL_VERSION/
        tar -xvzf openssl-OpenSSL_$SSL_VERSION.tar.gz
        cd -
        ;;
    uninstall)
        cd $PWD/libs/$SSL_VERSION/
        rm -rf openssl-OpenSSL_$SSL_VERSION.tar
        rm -rf openssl-OpenSSL_$SSL_VERSION
        cd -
        ;;
    distclean)
        cd $PWD/libs/$SSL_VERSION/"openssl-OpenSSL_$SSL_VERSION"
        make clean distclean
        cd -
        ;;
    configure)
        #Go into the SSL source folder
        cd $PWD/libs/$SSL_VERSION/"openssl-OpenSSL_$SSL_VERSION"
        if [ "$TARGET" == "BCM7346" ] || [ "$TARGET" == "BCM7356" ] || [ "$TARGET" == "aophysb2_IVP" ] || [ "$TARGET" == "enphysb3_IVP" ] || [ "$TARGET" == "sdpkb1_IVP" ] || [ "$TARGET" == "aophysb4_IVP" ]
        then
            ./Configure $ARCH_VARIANT shared --cross-compile-prefix=$TOOLCHAIN_PREFIX CFLAG= -fPIC -DOPENSSL_PIC -DOPENSSL_THREADS -D_REENTRANT -DDSO_DLFCN -DHAVE_DLFCN_H -DL_ENDIAN -DTERMIO -Wall -EL
            ./Configure $DEST_CPU shared --cross-compile-prefix=$TOOLCHAIN_PREFIX CFLAG= -fPIC -DOPENSSL_PIC -DOPENSSL_THREADS -D_REENTRANT -DDSO_DLFCN -DHAVE_DLFCN_H -DL_ENDIAN -DTERMIO -Wall -EL
        elif [ "$TARGET" == "BCM7252S" ] || [ "$TARGET" == "BCM7268" ] || [ "$TARGET" == "BCM72604" ] || [ "$TARGET" == "TCH72604" ] || [ "$TARGET" == "BCM7271" ] || [ "$TARGET" == "aophysb3_IVP" ] || [ "$TARGET" == "enphysb4_IVP" ] || [ "$TARGET" == "biphyskm1_IVP" ] || [ "$TARGET" == "enphysb1_IVP" ] || [ "$TARGET" == "BCM7278" ] || [ "$TARGET" == "unozhymtk1_IVP" ] || [ "$TARGET" == "aozhykb1_IVP" ] || [ "$TARGET" == "aozhysb1_IVP" ]  || [ "$TARGET" == "aophysb5_IVP" ] || [ "$TARGET" == "bnphykb1_IVP" ] || [ "$TARGET" == "aophysb5_IVP_v" ] || [ "$TARGET" == "aophysb3_IVP_v" ] || [ "$TARGET" == "aozhykb1_IVP_v" ] || [ "$TARGET" == "bnphykb1_IVP_v" ]
        then
            ./Configure $ARCH_VARIANT shared --cross-compile-prefix=$TOOLCHAIN_PREFIX CFLAG= -fPIC -DOPENSSL_PIC -DOPENSSL_THREADS -D_REENTRANT -DDSO_DLFCN -DHAVE_DLFCN_H -DL_ENDIAN -DTERMIO -Wall
        fi
        cd -
        ;;
    make)
        cd $PWD/libs/$SSL_VERSION/"openssl-OpenSSL_$SSL_VERSION"
        make -j16
        rm -rf $OUT_DIR/libcrypto.so*
        rm -rf $OUT_DIR/libssl.so*
        rm -rf $OUT_DIR/include
        cp -prf include $OUT_DIR/
        cp -prf libcrypto.so* $OUT_DIR/
        cp -prf libssl.so* $OUT_DIR/
        cp -prf libcrypto.a $OUT_DIR/
        cp -prf libssl.a $OUT_DIR/
        printf "Successfully copied "SSL libs" to $OUT_DIR/\n"
        cd -
        ;;
    *)
        echo "Undefined Command. Supported Commands are: distclean, configure, make, uninstall, install"
        exit
        ;;
    esac

done

printf "Exiting the script \n"

