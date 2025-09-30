#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y	&    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name	:  makefile
#  Type of file :  makefile
#  Description  :  Project makefile for Fusion 2 RMF project.
##############################################################################

LOCAL_COMPONENTS:=
PROJECT_PREBUILT_LIBRARIES:=

#default build is for Fusion & upc (unless specified from the outside)
ifeq ($(NDS_PLATFORM),$(findstring $(NDS_PLATFORM), NDS_APPLE_ARM7_IOS_01 NDS_INTEL_X86_MAC_01 NDS_APPLE_X86_IOS_SIM_01))
export PAN_MK_MW:=ios
export PAN_MK_PROJ:=cox
else
export PAN_MK_MW:=fusion
export PAN_MK_PROJ:=upc
endif

ifneq ($(PAN_MK_MW), mha)
ifneq ($(PAN_MK_MW), evo)
	PROJECT_DEFINES+=MEMMAN_FORCE_ALLOC_DEBUG
endif
endif
ifeq ($(NDS_PLATFORM),NDS_INTEL_X86_NATIVE)
	PROJECT_DEFINES+=TEST_NATIVE_LINUX
endif	


ifeq ($(NDS_PLATFORM),NDS_INTEL_X86_WIN_STBS_02)
PROJECT_DEFINES+=WIN32
PROJECT_DEFINES+=_USE_DIAG
PROJECT_DEFINES+=snprintf=_snprintf
endif
	
export LIBRARIES_DIR_panorama_agent_$(PAN_MK_MW) := ../projects/pan_bld/lib_$(PAN_MK_MW)/

#default config profiles - can be overriden from cmd
PAN_MK_CFG_PROFILES:=PAN_UNITTEST PAN_UNITTEST_$(PAN_MK_MW)

ifeq ($(PAN_MK_TRG), lib)
	LOCAL_COMPONENTS+=../projects/pan_bld/lib_$(PAN_MK_MW)/
else
	LOCAL_COMPONENTS+=../projects/pan_bld/process/
endif

ifeq ($(PAN_MK_MW), ios)
	override CP_OPTIONS+=-R
	ifeq ($(PAN_MK_PROJ), cox)
		PAN_AGENT:=components/darwin_system_platform_components/panorama_agent
		PAN_TEST:=components/panorama_test
		ifdef WANT_TEST_LIB
			TEST_LIBS:=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_BUILD_TYPE)/$(PAN_TEST)/common/libpanorama_test_common.a \
					   $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_BUILD_TYPE)/$(PAN_TEST)/common/xmlrpc/libxml2/src/liblibxml2.a \
					   $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_BUILD_TYPE)/$(PAN_TEST)/common/xmlrpc/xmlrpc/src/libxmlrpc.a \
					   $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_BUILD_TYPE)/$(PAN_TEST)/ios/libpanorama_test_ios.a
		endif
		PAN_LIB:=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_BUILD_TYPE)/$(PAN_AGENT)/src/server/libpanorama_agent_server.a
		DATE_SUFFIX=$(shell date | sed -e 's/ /_/g;s/:/_/g')
		TMP_PATH=/$(NDS_BUILD_ROOT)/pan_$(DATE_SUFFIX)
		ifeq ($(NDS_PLATFORM),NDS_APPLE_ARM7_IOS_01)
			LIBCURL=$(NDS_ROOT)/components/3rdParty/filesystem/platforms/apple/ipad/lib/libcurl.a
		endif
		ifeq ($(NDS_PLATFORM), NDS_APPLE_X86_IOS_SIM_01)
			LIBCURL=$(NDS_ROOT)/components/3rdParty/filesystem/platforms/apple/ipad_sim/lib/libcurl.a
		endif
	endif
endif


include ../fusion2/makefile

epilogue::
# copy test files....
	mkdir -vp ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/test
	mkdir -vp ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/test/framework
	mkdir -vp ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/test/upc
	cp -rf ../../../test/driver/* ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/test
	cp -rf ../../components/darwin_system_platform_components/panorama_agent/inc/config/pan_master_config.xml ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/test/framework/
	cp -rf ../../components/darwin_system_platform_components/panorama_agent/src/server/dm/* ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/test/upc/
	echo $(PAN_MK_MW) > ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/test/mw
	echo $(PAN_MK_PROJ) > ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/test/proj
	chmod -R 777 ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/test
	@if [ -f ${NDS_BUILD_ROOT}/FusionConfig/FusionConfigExport ]; then \
	(cd ${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/fs/NDS/config ; \
	${NDS_BUILD_ROOT}/FusionConfig/FusionConfigExport AUTO ./ pan_unittest_cfg.xml BASESET $(PAN_MK_CFG_PROFILES)) \
	fi;

	@if [[ $(PAN_MK_MW) ==  ios ]]; then \
		if [ -n "$(LIBCURL)" ]; then \
			mkdir -p $(TMP_PATH)/inc ; \
			mkdir -p $(TMP_PATH)/lib/$(NDS_PLATFORM)/$(NDS_BUILD_TYPE); \
			cd $(TMP_PATH)/lib/$(NDS_PLATFORM)/$(NDS_BUILD_TYPE); \
			ar x $(PAN_LIB); \
			wait ; \
			if [ -n "$(TEST_LIBS)" ]; then \
				for lib in $(TEST_LIBS); do \
					if [[ `basename $${lib}` == liblibxml2.a || `basename $${lib}` == libxmlrpc.a ]]; then \
						s=`basename $${lib} .a | sed -e 's/^\(lib\)//g'`; \
						cd  $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_BUILD_TYPE)/$(PAN_TEST)/common/xmlrpc/$${s} ; \
						for f in `find . -name "*.o"`; do \
							cp $${f} $${OLDPWD}/$${s}_`dirname $${f} | sed -e  's/[\/\.]/_/g;s/^_*//g'`_`basename $${f}`; \
						done;  \
						cd -; \
					else \
						ar x $${lib}; \
						wait; \
					fi ; \
				done; \
			fi ; \
			mkdir CURL; \
			cd CURL; \
			ar x $(LIBCURL); \
			wait ; \
			FILES=`find . -name "*.o"`; \
			for f in $${FILES}; do \
				mv $${f} `echo $${f} | sed 's/\.o//g'`_curl.o; \
			done ; \
			cp * ..; \
			cd  $(TMP_PATH)/lib/$(NDS_PLATFORM)/$(NDS_BUILD_TYPE); \
			rm -rf CURL; \
			ar cvr libpanorama_agent_server.a *.o; \
			wait ; \
			rm -f __.SYM*; \
			rm -f *.o; \
			cp $(NDS_ROOT)/$(PAN_AGENT)/src/server/gen/export/*  $(TMP_PATH)/inc; \
			cp $(NDS_ROOT)/$(PAN_AGENT)/src/server/ios/pan_params.h $(TMP_PATH)/inc; \
			cd $(TMP_PATH); \
			if [ -z "$(TEST_LIBS)" ]; then \
				tar cvfz $(NDS_BUILD_ROOT)/pan_$(NDS_PLATFORM)_$(NDS_BUILD_TYPE)_$(DATE_SUFFIX).tgz  inc lib; \
				wait ; \
			fi ; \
			cp -R lib $(NDS_ROOT); \
			cd $(NDS_ROOT); \
			rm -rf $(TMP_PATH); \
		fi ; \
	fi


