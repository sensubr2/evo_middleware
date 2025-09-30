#! /bin/bash

##
# Example makecomponent.sh script.
# (c)2010 NDS Ltd
#
# Authors P.Thomas
##

##################################################################################################################
# It is possible to define one's own targets.
# Targets which have the same name and variant as exisiting ones WILL OVERRIDE the ones defined by the generic build system
# This may be necessary in case one needs to use a different NDS_MW_PROJECT for instance
# variant may be used to run different builds and tests on the same configuration (in this case it will usually be the
# NDS_MW_PROJECT which will changed)
#
# It is possible to create component specific NDS_MW_PROJECT. Templates are avialable in the build/scripts/templates directory
# Make sure that the name is not the same as an official NDS_MW_PROJECT and store it in the $(NDS_BUILD_PROJECT) directory
#
# Params here are target name, variant, NDS_PLATFORM, target args, NDS_VGV_PROJECT, configuration profile, NDS_MW_PROJECT
#
##################################################################################################################
#TARGET_PLATFORMS=(skpd-sbs0102 1 NDS_INTEL_X86_WIN_STBS_02 " " darwin BASESET BSKYB_HD_PVR
#                  fupd-nat0302 0 NDS_INTEL_X86_NATIVE " " darwin BASESET PRODUCT_XSI_HD_PVR
#                  fupv-pac0302 2 FUSION_PACE865_BCM7335_LNUX_01 " " gpvr BASESET  PRODUCT_DVB_MH_HD_PVR)


##################################################################################################################
# When using the -a or --all option, it is possible to override the default list of targets and build types
# that will be run for the different builds.
# To do so, uncomment the below lists, and fill them with the required values
##################################################################################################################
# all_targets='fupd-pac0302 fupv-pac0302 fug1-sam0601'
# all_build_types='debug release_dbg release'

# TEST last version
if [ -e "last_ssm_upnp_version.c" ]
then
	LAST_VERSION_VALID=$(cleartool diff last_ssm_upnp_version.c ../ssm_upnp_version.c@@/main/SSM_UPNP_MAIN_Int/LATEST | tr -d '\n')
else
	LAST_VERSION_VALID=""
fi

if [ "$LAST_VERSION_VALID" != "Files are identical" ]
then
	echo "update last version file"
	if [ -e "last_ssm_upnp_version.c" ]
	then
		rm -f last_ssm_upnp_version.c;
	fi
	if [ -e "../test/inc/last_ssm_upnp_version.h" ]
	then
		rm -f ../test/inc/last_ssm_upnp_version.h
	fi
	# The following will not work in CI, test only valid for manual tests
	cleartool get -to last_ssm_upnp_version.c ../ssm_upnp_version.c@@/main/SSM_UPNP_MAIN_Int/LATEST
	if [ $? == 0 ]
	then
		SSM_UPNP_LAST_VERSION=$(cat last_ssm_upnp_version.c | grep "#define\s*SSM_UPNP_VERSION_STRING" | sed "s/#define\s*SSM_UPNP_VERSION_STRING\s*(\"\([^\"]*\)\")/\1/" | tr -d '\r' | tr -d '\n' )
		SSM_UPNP_FILES_CHANGED=$(cleartool ls -l -r .. | grep "@@/main/" | grep -v "@@/main/0" | grep -c -v "@@/main/SSM_UPNP_MAIN_Int/[0-9].*")
		echo "#ifndef __LAST_SSM_UPNP_VERSION_H__" > ../test/inc/last_ssm_upnp_version.h
		echo "#define __LAST_SSM_UPNP_VERSION_H__" >> ../test/inc/last_ssm_upnp_version.h
		echo "" >> ../test/inc/last_ssm_upnp_version.h
		echo "#define SSM_UPNP_LAST_VERSION \"${SSM_UPNP_LAST_VERSION}\"" >> ../test/inc/last_ssm_upnp_version.h
		echo "#define SSM_UPNP_FILES_CHANGED ${SSM_UPNP_FILES_CHANGED}" >> ../test/inc/last_ssm_upnp_version.h
		echo "" >> ../test/inc/last_ssm_upnp_version.h
		echo "#endif /*__LAST_SSM_UPNP_VERSION_H__*/" >> ../test/inc/last_ssm_upnp_version.h
		echo "" >> ../test/inc/last_ssm_upnp_version.h
	fi
fi

# DO NOT REMOVE THIS LINE
source scripts/make_component/gen_makecomponent.sh

##################################################################################################################
# Parameters that may depend on the target can be defined here
# At this stage, TARGET_NAME, NDS_PLATFORM, NDS_VGV_PROJECT and NDS_MW_PROJECT are available:
#
##################################################################################################################
component_settings()
{
    # Default the build root in case anyone forgets it
    if [ "X$NDS_BUILD_ROOT" == "X" ] ; then
        if [ `uname` != "Linux" ]; then
            NDS_BUILD_ROOT="/cygdrive/d/build/${TARGET_NAME}"
        else
            NDS_BUILD_ROOT=`pwd`/buildroot/${TARGET_NAME}
        fi
    fi

    NDS_BUILD_PROJECT="fusion2_ssm_upnp"
    NDS_BOOT_PROCESS="SCD_PROCESS"
}

##################################################################################################################
# If you have a component THAT DOES NOT FOLLOW THE USUAL RULES for LINT or GCOV
# (run Lint on files in src and test subdirectories, run GCOV on files in src subdirectories)
# you can specify your LINT or GCOV string.
#
# PLEASE MAKE SURE THIS IS REALLY NECESSARY FOR YOUR COMPONENT
#
##################################################################################################################
#LINT_STRING="NDS_LINT_memman=$LINT_OUT"
#GCOV_STRING="NDS_GCOV_memman=YES"


##################################################################################################################
# In case the generic text displayed to run your test
# is not convenient, it is possible to override it
# in a display_test function
##################################################################################################################
display_test()
{
    # if we are on Linux, we'll get the host IP to use later for launch strings
    if [ `uname` == "Linux" ]; then
        HOST_IP=`/sbin/ifconfig eth0 | awk '/addr:(\w)/ {print $2}' | awk -F":" '{print $2}'`
    fi
    if [ "$RUN_GCOV" != "yes" ] ; then
	    echo ""
	   	echo "**********************************************************"
	   	echo "To run test enter the following from the STB login prompt:"
	   	echo "root"
	   	echo "mkdir /host"
	   	echo "mount ${HOST_IP}:${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN} /host"
	    echo "ulimit -c unlimited"
	   	echo "/host/unified_startup.sh \"\" /host"
	   	echo "**********************************************************"
	   	echo ""
   	else
	    echo ""
	   	echo "**********************************************************"
	   	echo "To run test enter the following from the STB login prompt:"
	   	echo "root"
	   	echo "mkdir /host"
	   	echo "mount ${HOST_IP}:${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN} /host"
	   	echo "mkdir /home"
	   	echo "mount ${HOST_IP}:/home /home"
	    echo "ulimit -c unlimited"
	    echo "cd /host"
	    echo "unified_startup.sh \"\" /host"
	    echo "OWNER_GROUP=\`ls -l /host/ | grep ${NDS_BUILD_TYPE} | sed 's/^\([drwx-]*\)[ ]*\([0-9]*\)[ ]*\([0-9]*\) \([0-9]*\).*/\3:\4/'\`"
	    echo "chown \$OWNER_GROUP /host/${NDS_BUILD_TYPE}/components/common_middleware/SSM_UPNP/* -R"
	   	echo "**********************************************************"
	   	echo ""
	fi
}

##################################################################################################################
# It is possible to define here actions to perform after the build
# By returning a value different from 0 in case of error,
# the global script will exit with the same error number
# Please don't use the code error 1, which is already used for
# build failure
##################################################################################################################
postbuild()
{
    #if [ "${CONFIG_PROFILE}" = "" ] ; then
        CONFIG_PROFILE="BASESET"
    #fi

    if [ "PRODUCT_XSI_HD_PVR" = ${NDS_MW_PROJECT} ]; then
        PROFILE_EXTRA="BSKYB_HD_PVR"
    else
        if [ "PRODUCT_DVB_MH_HD_PVR" = ${NDS_MW_PROJECT} ]; then
            PROFILE_EXTRA="SKYD_HD_PVR"
        else
            PROFILE_EXTRA=""
        fi
    fi

    CONFIG_PROFILE="${CONFIG_PROFILE} ${PROFILE_EXTRA} ${NDS_MW_PROJECT} ${EXTRA}"
    echo "CONFIG_PROFILE=${CONFIG_PROFILE}"

#    eval make NDS_BUILD_ROOT=${NDS_BUILD_ROOT} NDS_PLATFORM=${NDS_PLATFORM} NDS_BUILD_PROJECT=${NDS_BUILD_PROJECT} ${BOOT_PROCESS} ${TARGET_ARGS} ${PLATFORM_ARGS} ${NDS_DEFINES} NDS_BUILD_TYPE=${NDS_BUILD_TYPE} NDS_VGV_PROJECT=${VGV_ARGS} NDS_MW_PROJECT=${NDS_MW_PROJECT} ${EXTRA} gen_config
	${NDS_BUILD_ROOT}/FusionConfig/FusionConfigExport AUTO ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config/ ./projects/fusion2_ssm_upnp/fs/NDS/config/ssm_upnp_test.xml ${CONFIG_PROFILE} ASYNC_DOWNLOAD1
	mv ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config/ssm_upnp.cfg ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config/async_download1.cfg
	${NDS_BUILD_ROOT}/FusionConfig/FusionConfigExport AUTO ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config/ ./projects/fusion2_ssm_upnp/fs/NDS/config/ssm_upnp_test.xml ${CONFIG_PROFILE} ASYNC_DOWNLOAD2
	mv ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config/ssm_upnp.cfg ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config/async_download2.cfg
	${NDS_BUILD_ROOT}/FusionConfig/FusionConfigExport AUTO ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config/ ./projects/fusion2_ssm_upnp/fs/NDS/config/ssm_upnp_test.xml ${CONFIG_PROFILE} ASYNC_DOWNLOAD3
	mv ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config/ssm_upnp.cfg ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config/async_download3.cfg
	${NDS_BUILD_ROOT}/FusionConfig/FusionConfigExport AUTO ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config/ ./projects/fusion2_ssm_upnp/fs/NDS/config/ssm_upnp_test.xml ${CONFIG_PROFILE} ASYNC_DOWNLOAD4
	mv ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config/ssm_upnp.cfg ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config/async_download4.cfg
	${NDS_BUILD_ROOT}/FusionConfig/FusionConfigExport AUTO ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config/ ./projects/fusion2_ssm_upnp/fs/NDS/config/ssm_upnp_test.xml ${CONFIG_PROFILE} BIG_XML_FILE_TESTS
	mv ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config/ssm_upnp.cfg ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config/big_xml_file_tests.cfg
	${NDS_BUILD_ROOT}/FusionConfig/FusionConfigExport AUTO ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config/ ./projects/fusion2_ssm_upnp/fs/NDS/config/ssm_upnp_test.xml ${CONFIG_PROFILE} BSKYB_HD_PVR
	mv ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config/ssm_upnp.cfg ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config/wp790_tests.cfg
	${NDS_BUILD_ROOT}/FusionConfig/FusionConfigExport AUTO ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config/ ./projects/fusion2_ssm_upnp/fs/NDS/config/ssm_upnp_test.xml ${CONFIG_PROFILE}
	cd ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config/  ; ${NDS_BUILD_ROOT}/FusionConfig/FusionConfigImport CFG2BIN ./ *.[cC][fF][gG]

    return 0
}
#
#  work around until someone has a better idea
#  everyone using ssm will have links into ssm_upnp
#  so create the link
#
mkdir -p  components/system_resource_management/ssm/src/ssm_server
rm components/system_resource_management/ssm/src/ssm_server/ssm_upnp
ln -s ../../../../../../src components/system_resource_management/ssm/src/ssm_server/ssm_upnp

# DO NOT REMOVE THIS LINE
run_make
