#! /bin/sh

BUILD_TYPE=$1
TARGET=$2
PROJECT=$3
OPERATION=$4
LOCAL_COMPONENTS=
TREE_ROOT=`cygpath -m "$NDS_ROOT"`
#Usage to be called in case of bad parameters to the shell
Usage()
{
echo "Usage: sh scripts/build_ams.sh <build-type (debug|nondebug|debug_fld|release)> <platform ()>  <customer (bskyb|foxtel|dogan|hot|yes|skit|directv)> <clean - OPTIONAL> <extra parameters>"

echo "	build-type :"
echo "	------------"
echo ""
echo "		debug		full debug of all components "
echo "		nondebug	no debug"
echo "		release 	light debug (supported on DirecTV only)"
echo "		"
echo "	++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++"
echo "	platform :"
echo "	----------"
echo ""
echo "	Directv Platforms:"
echo "	------------------------------------"
echo "		dsnh		R15/R16 Humax 5528   - st20 (1.9.6) HUV02MS                    pvr"
echo "		dsnp		R15/R16 Philips 5528 - st20 (1.9.6) PHV05MS                    pvr"
echo "		dcnt		R15 Thomson ARM      - arm 1.2 THA02MS                         pvr"
echo "		lsnp		LR15 Philips 5528    - st20 (1.9.6) PHV04MS                    pvr"
echo "		da1nh1		D11 Humax ARM ARM_12 - arm 1.2 HUA01MS						   digibox"
echo "		da2nh2		D12 Humax ARM926     - arm 1.2 (diff flags) HUAC02MS           digibox"
echo "		de1nn		D11 NEC EMMA2        - ghs_mips35 (mips16) NEQ01MS             digibox"
echo "		db3nt1		D11 Thomson Broadcom - BCM-M32   - sde 5.03  (mips32) THK01MS  digibox"
echo "		db3nt2		D12 Thomson Broadcom - BCM-M32   - sde 5.03  (mips32)  THK04MS digibox"
echo "		dlb3nt3		L11 Thomson Broadcom - BCM-M32   - sde 5.03  (mips32) THK03MS  digibox"
echo "		db3nt4		H20 Thomson Broadcom - BCM-M32   - sde 5.03  (mips32) THK02MS  digibox"
echo "		db3nl1		H20 LG Broadcom      - BCM-M32   - sde 5.03  (mips32) LGK01MS  digibox"
echo "		db3nt5		H21 Thomson Broadcom - BCM-M32   - sde 5.03  (mips32) THK05MS  digibox"
echo "		db3ns1		H21 Samsung Broadcom - BCM-M32   - sde 5.03  (mips32) SAK03MS  digibox"
echo "		db3nl2		H23 LG Broadcom      - BCM-M32   - sde 5.03  (mips32) LGK03MS  digibox"
echo "		h_db3nt1	H23 LG Broadcom      - BCM-M32   - sde 5.03  (mips32)          hbox"
echo "		ds1np1		D10 Philips 5517     - st20 (1.9.6) PHV01MS                    digibox"
echo "		ds1ns2		Samsung 5517         - st20 (1.9.6) SAV01MS                    digibox"
echo "		ds1nt6		D10 Thomson 5517     - st20 (1.9.6) THV01MS                    digibox"
echo "		dls1nt7		L10 Thomson 5517     - st20 (1.9.6) THV02MS                    digibox"
echo "		ds1np2		D11 Philips 5528     - st20 (1.9.6) PHV03MS                    digibox"
echo "		ds2np3		D10 Philips 5301     - st200-42 PHV01MS                        digibox"
echo "		h_ds9nl1	H20 LG               - st40_7109                               hbox"
echo ""
echo "	Yes Platforms:"
echo "	------------------------------------"
echo "		dncu		mips_35 EMMA2    pvr"
echo "		d_ds8na		st20_196 5512    digibox"
echo "		d_ds7na		st20_212 5100    digibox"
echo ""
echo "	Dogan Platforms:"
echo "	------------------------------------"
echo "		d_dns3nkn  Kaon 5107 st20_221	     digibox"
echo "		d_dns3nc   Coship 5517 st20 (1.9.6)  digibox"
echo "		d_dnanh	   Humax arm1.2	             digibox"
echo ""
echo "	Hot Platforms:"
echo "	------------------------------------"
echo "		d_hts5ot	st20_212_2 (DCI5211 )	 digibox"
echo "		d_hts6ot	ST40_311_2 (DCI7210)	 digibox"
echo ""
echo "	Sky_NZ Platform:"
echo "	------------------------------------"
echo "		d_zs3op        st20 (1.9.6) 5512                      digibox"
echo "		d_zt1op        st20 (1.9.6) TP3                       digibox"
echo "		"
echo ""
echo "	Foxtel Platform:"
echo "	------------------------------------"
echo "		d_fs3op        st20 R1.9.6           digibox"
echo "		"
echo "	++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++"
echo "	Customer :"
echo "	------------------"
echo ""
echo "		bskyb|foxtel|dogan|hot|yes|skit|directv|sky_nz"
echo "		"
echo "             "
}

export TREE_ROOT=$TREE_ROOT
export TARGET=$TARGET
. $NDS_ROOT/generic/tools/platforms.sh

export BUILD_TYPE=$BUILD_TYPE
. $NDS_ROOT/tools/generic/build_type.sh

. $NDS_ROOT/tools/generic/k_drive_checking.sh

if [ ! -d $NDS_ROOT/projects/$PROJECT ] ; then
    echo "Unexpected Project <$PROJECT>"
	Usage
    exit 1
  fi

#exporting the argument line in order to see if COMP is defines
export $*

mkdir -p ./$TARGET/$NDS/xtvser_build/$BUILD_TYPE/$SPECIAL_TYPE
mkdir -p ./$TARGET/hermes_tree/mware/nds_xtv/bcm7038/$XTV_BUILD_TYPE/$SPECIAL_TYPE

case "$OPERATION" in

    clean)
	   echo "CLEANING ..."
	   echo "Removing $SPECIAL_TYPE libraries"

       rm -f -R $TREE_ROOT/build_artifacts/$PROJECT/$BUILD_TYPE/$SPECIAL_TYPE/$TARGET/*"$COMP"*/*
       rm -f -R $TREE_ROOT/build_artifacts/$PROJECT/$BUILD_TYPE/$SPECIAL_TYPE/$TARGET/*/"$COMP"*/*
       rm -f -R ./$TARGET/nds/xtvser_build/$BUILD_TYPE/$SPECIAL_TYPE/"$COMP"*"$BUILD_TYPE".*  
	   find $TREE_ROOT/AMS/nds/ams/libs/$PROJECT/$BOXTYPE_VERSION/${TARGET}_$TOOLSET_NAME -name *ams_${BUILD_TYPE}*.* -type f | xargs rm -fr
       exit 0
	break ;;
    *)
		shift 3
		ARGS=$*
        echo "$ARGS BUILDING ..."

esac

cd $NDS_ROOT

NDS_BUILD_ROOT="NDS_BUILD_ROOT:=$TREE_ROOT/build_artifacts/$PROJECT/$BUILD_TYPE/$SPECIAL_TYPE"
NDS_PROJECT="NDS_PROJECT:=$PROJECT"
NDS_PLATFORM_TREE="NDS_PLATFORM_TREE:=AMS"
NDS=nds
BOXTYPE="BOXTYPE:=$BOXTYPE"
BOXTYPE_VERSION="BOXTYPE_VERSION:=$BOXTYPE_VERSION"
TOOLSET_NAME="TOOLSET_NAME:=$TOOLSET_NAME"

if [ $PROJECT = "sky_nz" ]
then
PROJ_NAME="PROJ_NAME:=sky_nz"
echo PROJ_NAME: $PROJ_NAME
read $TRTR
fi

make $NDS_BUILD_ROOT $NDS_PLATFORM_TREE $NDS_PLATFORM $NDS_STB $NDS_PROJECT $NDS_BUILD_TYPE NDS:=$NDS OS:=$OS $PLATFORM XTV_BUILD_TYPE=$XTV_BUILD_TYPE $LOCAL_COMPONENTS $OCP_LOCATION SPECIAL_TYPE=$SPECIAL_TYPE XTV_PATH=. $COMPILER $BOXTYPE $BOXTYPE_VERSION $TOOLSET_NAME COMP:=ams $K_DRIVE $PROJ_NAME MODE:=regular $ARGS 

if [ $? -ne 0 ]
then
	echo "BUILD FAILED"
	exit 1
fi



