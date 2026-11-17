#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  Makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile droid library component and droid testapplication.
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision: 1.0 $$Author:  $$Date:  $
#
##############################################################################
#
#  Symbols defined in this script
#  --------------------------------
# 	 Name                                				 Description
#	  ----                               					  -----------
#  COMPONENT_NAME                       	Name of the component library
#  COMPONENT_INCLUDE_PATHS       	Include path for headers used by this component
#  COMPONENT_CC_DEFINES                 	Compiler defines for this component
#
#  Symbols imported into this script
#  ---------------------------------
#  	Name                                		 Description
#  	------                                 		-----------
#  COMPONENT_C_FILES       List of ".c" files to be compiled
#  NDS_BUILD_ROOT              Build root directory
#  NDS_PLATFORM                   Platform name
#  NDS_ROOT                             Root directory
#
##############################################################################

#This is to get the directory path listing for the different components
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

COMPONENTS_DIR:= $(NDS_ROOT)/components
OUTPUT_RUN_XML_PATH:= $(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)/CI
INPUT_RUN_XML_PATH :=./../java/bin/asset/config
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_droid)
SOURCE_OFFSET:=code/
TESTCASE_DIR := ./../java/src/com/nds/droid/app/testcases
INPUT_STREAMSTATE_PATH:= $(TESTCASE_DIR)/streamState/docs
OUTPUT_STREAMSTATE_PATH:= $(TESTCASE_DIR)/streamState/html
INPUT_LIVEVIEW_PATH:= $(TESTCASE_DIR)/liveView/docs
OUTPUT_LIVEVIEW_PATH:= $(TESTCASE_DIR)/liveView/html
INPUT_SIDATA_PATH:= $(TESTCASE_DIR)/SIData/docs
OUTPUT_SIDATA_PATH:= $(TESTCASE_DIR)/SIData/html
INPUT_ALLSUITE_PATH:= $(TESTCASE_DIR)/L3_Suites_and_TestList
OUTPUT_ALLSUITE_PATH:= $(TESTCASE_DIR)/L3_Suites_and_TestList/html
SPHINX_PACKAGE_INSTALL_REQUIREMENTS_FILE := $(CURDIR)/requirements_sphinx_5_3_0.txt
INPUT_BOOKING_PATH:= $(TESTCASE_DIR)/booking/docs
OUTPUT_BOOKING_PATH:= $(TESTCASE_DIR)/booking/html
INPUT_RESOLUTION_PATH:= $(TESTCASE_DIR)/Resolution/docs
OUTPUT_RESOLUTION_PATH:= $(TESTCASE_DIR)/Resolution/html
INPUT_ServiceFilterAndSort_PATH:= $(TESTCASE_DIR)/ServiceFilterAndSort/docs
OUTPUT_ServiceFilterAndSort_PATH:= $(TESTCASE_DIR)/ServiceFilterAndSort/docs/html
INPUT_FAV_PATH:= $(TESTCASE_DIR)/favouriteService/docs
OUTPUT_FAV_PATH:= $(TESTCASE_DIR)/favouriteService/docs/html
INPUT_ASPECTRATIO_PATH:= $(TESTCASE_DIR)/AspectRatio/docs
OUTPUT_ASPECTRATIO_PATH:= $(TESTCASE_DIR)/AspectRatio/docs/html
INPUT_DIA_PATH:= $(TESTCASE_DIR)/Diagnostics/docs
OUTPUT_DIA_PATH:= $(TESTCASE_DIR)/Diagnostics/docs/html
INPUT_SERVICEGENRE_PATH:= $(TESTCASE_DIR)/ServiceGenre/docs
OUTPUT_SERVICEGENRE_PATH:= $(TESTCASE_DIR)/ServiceGenre/docs/html
INPUT_SERVICEINFORMATION_PATH:= $(TESTCASE_DIR)/ServiceInformation/docs
OUTPUT_SERVICEINFORMATION_PATH:= $(TESTCASE_DIR)/ServiceInformation/docs/html
INPUT_AUDIO_PATH:= $(TESTCASE_DIR)/Audio/docs
OUTPUT_AUDIO_PATH:= $(TESTCASE_DIR)/Audio/docs/html

include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := droid

-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

default: all
ant_args1 :=  -buildfile ../../framework/droidbuild.xml
ant_args2 :=   -DSCTVProfilerootlocation=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM) -buildfile ../java/build/build.xml

ifeq ($(PROJECT_PARENT),fusion2)
	export JAVA_APP_BUILD_ROOT:= $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/components/application_engines_rte/EpgEngine

ifeq ($(NDS_HOST),linux)
   LOCAL_FDCON:=$(NDS_ROOT)/components/application_engines_rte/EpgEngine/Java/bin/fdcon12.lnx
   LOCAL_BUILDFAT:=$(NDS_ROOT)/components/application_engines_rte/EpgEngine/Tools/BuildFAT/buildfat.lnx
else
    LOCAL_FDCON:=$(NDS_ROOT)/components/application_engines_rte/EpgEngine/Java/bin/fdcon12.exe
    LOCAL_BUILDFAT:=$(NDS_ROOT)/components/application_engines_rte/EpgEngine/Tools/BuildFAT/BuildFAT.exe
endif
else
	export JAVA_APP_BUILD_ROOT:=$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/components/$(LIBRARIES_SRCDIR_epgengine)

ifeq ($(NDS_HOST),linux)
   LOCAL_FDCON:=$(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_epgengine)/Java/bin/fdcon12.lnx
   LOCAL_BUILDFAT:=$(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_epgengine)/Tools/BuildFAT/buildfat.lnx
else
    LOCAL_FDCON:=$(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_epgengine)/Java/bin/fdcon12.exe
    LOCAL_BUILDFAT:=$(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_epgengine)/Tools/BuildFAT/BuildFAT.exe
endif

endif

export CLIENT_H_PATH:=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ipg_java)/code/cfg

export DROID_NDS_ROOT:=$(NDS_ROOT)
export DROID_BUILD_ROOT:=../build
export FDCON:=$(LOCAL_FDCON)
export BUILDFAT:=$(LOCAL_BUILDFAT)

ifeq ($(USE_EMAKE), YES)
.NOTPARALLEL : build $(COMPONENT_C_FILES)
endif

# -- HTML Generation Setup --
#  If command -v python3 fails  use the hardcoded fallback path.
PYTHON3_DIR := $(shell command -v python3 || echo /opt/rh/rh-python38/root/usr/bin/python3)

# Define the virtual environment directory
VENV_DIR := .env

# Define the path to the Python executable within the virtual environment
VENV_PYTHON := $(VENV_DIR)/bin/python3

# Define the path to the sphinx-build executable within the virtual environment
VENV_SPHINX_BUILD := $(VENV_DIR)/bin/sphinx-build

# Target to create and set up the virtual environment
venv:
	@echo "Creating virtual environment..."
	@echo "Using Python 3 executable: $(PYTHON3_DIR)"
	@$(PYTHON3_DIR) -m venv $(VENV_DIR)
	@echo "Installing Sphinx..."
	@if $(VENV_PYTHON) -m pip show sphinx > /dev/null 2>&1; then \
		echo "Sphinx already installed."; \
	else \
		echo "Sphinx not found, installing..."; \
		$(VENV_PYTHON) -m pip install -r $(SPHINX_PACKAGE_INSTALL_REQUIREMENTS_FILE); \
	fi
	@echo "Virtual environment created and set up in $(VENV_DIR)"

# Add a target for generating HTML files
# 25/08/25 Avoiding html generation through build.
html: venv
	@echo "Generating HTML files..."
	@$(VENV_SPHINX_BUILD) -b html ${INPUT_STREAMSTATE_PATH} ${OUTPUT_STREAMSTATE_PATH}
	@$(VENV_SPHINX_BUILD) -b html ${INPUT_LIVEVIEW_PATH} ${OUTPUT_LIVEVIEW_PATH}
	@$(VENV_SPHINX_BUILD) -b html ${INPUT_SIDATA_PATH} ${OUTPUT_SIDATA_PATH}
	@$(VENV_SPHINX_BUILD) -b html ${INPUT_RESOLUTION_PATH} ${OUTPUT_RESOLUTION_PATH}
	@$(VENV_SPHINX_BUILD) -b html ${INPUT_BOOKING_PATH} ${OUTPUT_BOOKING_PATH}
	@$(VENV_SPHINX_BUILD) -b html ${INPUT_ServiceFilterAndSort_PATH} ${OUTPUT_ServiceFilterAndSort_PATH}
	@$(VENV_SPHINX_BUILD) -b html ${INPUT_FAV_PATH} ${OUTPUT_FAV_PATH}
	@$(VENV_SPHINX_BUILD) -b html ${INPUT_ASPECTRATIO_PATH} ${OUTPUT_ASPECTRATIO_PATH}
	@$(VENV_SPHINX_BUILD) -b html ${INPUT_DIA_PATH} ${OUTPUT_DIA_PATH}
	@$(VENV_SPHINX_BUILD) -b html ${INPUT_SERVICEGENRE_PATH} ${OUTPUT_SERVICEGENRE_PATH}
	@$(VENV_SPHINX_BUILD) -b html ${INPUT_SERVICEINFORMATION_PATH} ${OUTPUT_SERVICEINFORMATION_PATH}
	@$(VENV_SPHINX_BUILD) -b html ${INPUT_AUDIO_PATH} ${OUTPUT_AUDIO_PATH}
	@$(VENV_SPHINX_BUILD) -b html ${INPUT_ALLSUITE_PATH} ${OUTPUT_ALLSUITE_PATH}
	@echo "HTML files generated in ${OUTPUT_PATH}"

	cp ${OUTPUT_ALLSUITE_PATH}/L3_Suites_and_TestList.html ${INPUT_ALLSUITE_PATH}
	cp -r ${OUTPUT_ALLSUITE_PATH}/_static/ ${INPUT_ALLSUITE_PATH}/_static/
	cp ${OUTPUT_LIVEVIEW_PATH}/liveView.html ${INPUT_LIVEVIEW_PATH}
	cp -r ${OUTPUT_LIVEVIEW_PATH}/_static/ ${INPUT_LIVEVIEW_PATH}/_static/
	cp ${OUTPUT_SIDATA_PATH}/S7_T1_SIData.html ${INPUT_SIDATA_PATH}
	cp -r ${OUTPUT_SIDATA_PATH}/_static/ ${INPUT_SIDATA_PATH}/_static/
	cp ${OUTPUT_RESOLUTION_PATH}/S10_T1_Resolution.html ${INPUT_RESOLUTION_PATH}
	cp -r ${OUTPUT_RESOLUTION_PATH}/_static/ ${INPUT_RESOLUTION_PATH}/_static/
	cp ${OUTPUT_ServiceFilterAndSort_PATH}/S14_T1_ServFilterAndSortByNetworkID.html ${INPUT_ServiceFilterAndSort_PATH}
	cp -r ${OUTPUT_ServiceFilterAndSort_PATH}/_static/ ${INPUT_ServiceFilterAndSort_PATH}/_static/
	cp ${OUTPUT_FAV_PATH}/*.html ${INPUT_FAV_PATH}
	cp ${OUTPUT_DIA_PATH}/*.html ${INPUT_DIA_PATH}
	cp ${OUTPUT_STREAMSTATE_PATH}/streamState.html ${INPUT_STREAMSTATE_PATH}
	cp ${OUTPUT_STREAMSTATE_PATH}/StreamStateRBWithLiveCases.html ${INPUT_STREAMSTATE_PATH}
	cp ${OUTPUT_STREAMSTATE_PATH}/StreamStateRBWithPlaybackCases.html ${INPUT_STREAMSTATE_PATH}
	cp ${OUTPUT_STREAMSTATE_PATH}/StreamStateRBWithTrickmodeCases.html ${INPUT_STREAMSTATE_PATH}
	cp ${OUTPUT_ASPECTRATIO_PATH}/AspectRatioSuite.html ${INPUT_ASPECTRATIO_PATH}
	cp ${OUTPUT_ASPECTRATIO_PATH}/S17_T1_AspectRatio.html ${INPUT_ASPECTRATIO_PATH}
	cp ${OUTPUT_ASPECTRATIO_PATH}/S17_T2_AspectRatio.html ${INPUT_ASPECTRATIO_PATH}
	cp ${OUTPUT_ASPECTRATIO_PATH}/S17_T3_AspectRatio.html ${INPUT_ASPECTRATIO_PATH}
	cp -r ${OUTPUT_ASPECTRATIO_PATH}/_static/ ${INPUT_ASPECTRATIO_PATH}/_static/

	cp -r ${OUTPUT_STREAMSTATE_PATH}/_static/ ${INPUT_STREAMSTATE_PATH}/_static/
	cp ${OUTPUT_BOOKING_PATH}/S2_T1_BookReminderDelSortTestCase.html ${INPUT_BOOKING_PATH}
	cp -r ${OUTPUT_BOOKING_PATH}/_static/ ${INPUT_BOOKING_PATH}/_static/
	cp ${OUTPUT_SERVICEGENRE_PATH}/ServiceGenreSuite.html ${INPUT_SERVICEGENRE_PATH}
	cp ${OUTPUT_SERVICEGENRE_PATH}/S18_T1_ServiceGenre.html ${INPUT_SERVICEGENRE_PATH}
	cp ${OUTPUT_SERVICEINFORMATION_PATH}/ServiceInformationSuite.html ${INPUT_SERVICEINFORMATION_PATH}
	cp ${OUTPUT_SERVICEINFORMATION_PATH}/S19_T1_ServiceInformationOperations.html ${INPUT_SERVICEINFORMATION_PATH}
	cp ${OUTPUT_SERVICEINFORMATION_PATH}/S19_T2_ServiceInformationRollbackOperations.html ${INPUT_SERVICEINFORMATION_PATH}
	cp ${OUTPUT_AUDIO_PATH}/*.html ${INPUT_AUDIO_PATH}


	rm -rf ${OUTPUT_STREAMSTATE_PATH}
	rm -rf ${OUTPUT_LIVEVIEW_PATH}
	rm -rf ${OUTPUT_SIDATA_PATH}
	rm -rf ${OUTPUT_RESOLUTION_PATH}
	rm -rf ${OUTPUT_ServiceFilterAndSort_PATH}
	rm -rf ${OUTPUT_FAV_PATH}
	rm -rf ${OUTPUT_DIA_PATH}
	rm -rf ${OUTPUT_ALLSUITE_PATH}
	rm -rf ${OUTPUT_ASPECTRATIO_PATH}
	rm -rf ${OUTPUT_SERVICEGENRE_PATH}
	rm -rf ${OUTPUT_SERVICEINFORMATION_PATH}
	rm -rf ${OUTPUT_AUDIO_PATH}

build:
ifeq ($(EPG_EPGE_OFF), on)
		@echo "Skipping DROID Java compilation"
else
		${ANT_HOME}/bin/ant ${ant_args1}
		${ANT_HOME}/bin/ant ${ant_args2}
		if [ ! -d "$(OUTPUT_RUN_XML_PATH)" ]; then \
			cp -r $(INPUT_RUN_XML_PATH)/CI/ $(OUTPUT_RUN_XML_PATH)/; \
		fi

endif

all::	build

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES:=

COMPONENT_CC_DEFINES+=DROID_DEBUG
COMPONENT_CC_DEFINES+=API=40

#ifeq ($(strip $(PLATFORM_HDI)), 40)
#COMPONENT_CC_DEFINES+=HDI=40
#endif

ifeq ($(strip $(PLATFORM_CPU)), CPU_BIG_ENDIAN)
COMPONENT_CC_DEFINES+=CPU_BIG_ENDIAN
endif

ifeq ($(strip $(PLATFORM_CPU)), CPU_LITTLE_ENDIAN)
COMPONENT_CC_DEFINES+=CPU_LITTLE_ENDIAN
endif

COMPONENT_CC_DEFINES+=$(CUSTOMER)
ifeq ($(FRONT_END),cable)
COMPONENT_CC_DEFINES+=CABLE_BOX
else
COMPONENT_CC_DEFINES+=SATELLITE_BOX
endif
COMPONENT_CC_DEFINES+=APPLICATION_BUILD_TYPE="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=APPLICATION_BUILD_TARGET="\"$(NDS_PLATFORM)\""
COMPONENT_TREAT_C_EXTENSION_AS_c:=YES

COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES


#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=

COMPONENT_INCLUDE_PATHS+=$(SOURCE_LOCATION)/code/cfg/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_lps)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/nvmapper/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/AppEng_Common/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_epgengine)

ifeq ($(FEATURE_OVERLAY_APP), used)
    export JAVA_FEATURE_OVERLAY_APP:=on
else
    export JAVA_FEATURE_OVERLAY_APP:=off
endif

ifeq ($(FEATURE_APPSTORE), used)
    export JAVA_FEATURE_APPSTORE:=on
else
    export JAVA_FEATURE_APPSTORE:=off
endif

ifeq ($(FEATURE_GAMESENGINE), used)
    export JAVA_FEATURE_GAMESENGINE:=on
else
    export JAVA_FEATURE_GAMESENGINE:=off
endif

ifeq ($(FEATURE_MEDIA_EXTENDER), used)
    export JAVA_FEATURE_MEDIA_EXTENDER:=on
else
    export JAVA_FEATURE_MEDIA_EXTENDER:=off
endif

ifeq ($(FEATURE_IP_OIG_CLIENT), used)
    export JAVA_FEATURE_IP_OIG_CLIENT:=on
else
    export JAVA_FEATURE_IP_OIG_CLIENT:=off
endif

ifeq ($(FEATURE_WIFI_USB_CLIENT_SUPPORT), used)
    export JAVA_FEATURE_WIFI_USB_CLIENT_SUPPORT:=on
else
    export JAVA_FEATURE_WIFI_USB_CLIENT_SUPPORT:=off
endif

ifeq ($(FEATURE_GLOBAL_SEARCH), used)
    export JAVA_FEATURE_GLOBAL_SEARCH:=on
else
    export JAVA_FEATURE_GLOBAL_SEARCH:=off
endif

ifeq ($(FEATURE_RICH_METADATA), used)
    export JAVA_FEATURE_RICH_METADATA:=on
else
    export JAVA_FEATURE_RICH_METADATA:=off
endif


ifeq ($(FEATURE_MR_DVR_CLIENT), used)
    export JAVA_FEATURE_MR_DVR_CLIENT:=on
else
    export JAVA_FEATURE_MR_DVR_CLIENT:=off
endif

ifeq ($(ENABLE_EPGE_DROID_WIFI_ACCESS_POINT), used)
    export JAVA_ENABLE_EPGE_DROID_WIFI_ACCESS_POINT:=on
else
    export JAVA_ENABLE_EPGE_DROID_WIFI_ACCESS_POINT:=off
endif


ifeq ($(FEATURE_MR_DVR_CLIENT_PH2), used)
    export JAVA_FEATURE_MR_DVR_CLIENT_PH2:=on
else
    export JAVA_FEATURE_MR_DVR_CLIENT_PH2:=off
endif

ifeq ($(FEATURE_MOSAIC), used)
    export JAVA_FEATURE_MOSAIC:=on
else
    export JAVA_FEATURE_MOSAIC:=off
endif

ifeq ($(FEATURE_UNIFIED_PLANNER_SUPPORT), used)
    export JAVA_FEATURE_UNIFIED_PLANNER_SUPPORT:=on
else
    export JAVA_FEATURE_UNIFIED_PLANNER_SUPPORT:=off
endif

ifeq ($(strip $(FEATURE_MEDIA_GATEWAY_CLIENT)),used)
	export JAVA_FEATURE_MEDIA_GATEWAY_CLIENT:=on
else
	export JAVA_FEATURE_MEDIA_GATEWAY_CLIENT:=off
endif

ifeq ($(strip $(FEATURE_DRM_ABR_LINEARTV)),used)
	export JAVA_FEATURE_DRM_ABR_LINEARTV:=on
else
	export JAVA_FEATURE_DRM_ABR_LINEARTV:=off
endif

ifeq ($(strip $(FEATURE_DRM_ABR_VOD)),used)
	export JAVA_FEATURE_DRM_ABR_VOD:=on
else
	export JAVA_FEATURE_DRM_ABR_VOD:=off
endif

ifeq ($(strip $(FEATURE_DEBUG_DIAGNOSTICS)),used)
	export JAVA_FEATURE_DEBUG_DIAGNOSTICS:=on
else
	export JAVA_FEATURE_DEBUG_DIAGNOSTICS:=off
endif

ifeq ($(strip $(FEATURE_EMD_SUPPORT)),used)
	export JAVA_FEATURE_EMD_SUPPORT:=on
else
	export JAVA_FEATURE_EMD_SUPPORT:=off
endif

ifeq ($(FEATURE_USB_CAM), used)
	export JAVA_FEATURE_USB_CAM:=on
else
	export JAVA_FEATURE_USB_CAM:=off
endif

ifeq ($(FEATURE_XTV_TWO_STEP_INIT),used)
	export JAVA_FEATURE_XTV_TWO_STEP_INIT:=on
else
	export JAVA_FEATURE_XTV_TWO_STEP_INIT:=off
endif

ifeq ($(EPGENGINE_ALPHABET_BASED_SORTING_SUPPORTED), used)
	export JAVA_EPGENGINE_ALPHABET_BASED_SORTING_SUPPORTED:=on
else
	export JAVA_EPGENGINE_ALPHABET_BASED_SORTING_SUPPORTED:=off
endif

ifeq ($(FEATURE_HD_OSD), used)
	export JAVA_FEATURE_HD_OSD:=on
else
	export JAVA_FEATURE_HD_OSD:=off
endif

ifeq ($(HEVC), on)
	export JAVA_HEVC_ON:=on
else
	export JAVA_HEVC_ON:=off
endif

ifeq ($(FEATURE_GENERIC_QR_CODE_SUPPORT), used)
	export JAVA_FEATURE_GENERIC_QR_CODE_SUPPORT:=on
else
	export JAVA_FEATURE_GENERIC_QR_CODE_SUPPORT:=off
endif

ifeq ($(FEATURE_TIME_BASED_BLOCK), used)
	export JAVA_FEATURE_TIME_BASED_BLOCK:=on
else
	export JAVA_FEATURE_TIME_BASED_BLOCK:=off
endif

ifeq ($(FEATURE_HDMI_CEC_SUPPORT), used)
	export JAVA_FEATURE_HDMI_CEC_SUPPORT:=on
else
	export JAVA_FEATURE_HDMI_CEC_SUPPORT:=off
endif

ifeq ($(FEATURE_FP_MONITORING), used)
	export JAVA_FEATURE_FP_MONITORING:=on
else
	export JAVA_FEATURE_FP_MONITORING:=off
endif

# Set FEATURE_SD_PORT_SUPPORT based on TARGET
# When used: code between markers is INCLUDED (has SD/composite ports)
# When unused: code between markers is EXCLUDED (HD ports only, no SD/composite)
ifeq ($(filter $(TARGET),asppb2_v asphb1_v),)
	FEATURE_SD_PORT_SUPPORT:=used
else
	FEATURE_SD_PORT_SUPPORT:=unused
endif

# Collect all feature defines for Preprocessor (expects FEATURE_XXX:=used/unused format)
# Preprocessor needs the original feature names with used/unused values
DROID_FEATURE_DEFINES :=
ifeq ($(FEATURE_XTV_TWO_STEP_INIT),used)
	DROID_FEATURE_DEFINES += FEATURE_XTV_TWO_STEP_INIT:=used
else
	DROID_FEATURE_DEFINES += FEATURE_XTV_TWO_STEP_INIT:=unused
endif
ifeq ($(FEATURE_USB_CAM), used)
	DROID_FEATURE_DEFINES += FEATURE_USB_CAM:=used
else
	DROID_FEATURE_DEFINES += FEATURE_USB_CAM:=unused
endif
ifeq ($(FEATURE_HD_OSD), used)
	DROID_FEATURE_DEFINES += FEATURE_HD_OSD:=used
else
	DROID_FEATURE_DEFINES += FEATURE_HD_OSD:=unused
endif
ifeq ($(FEATURE_GLOBAL_SEARCH), used)
	DROID_FEATURE_DEFINES += FEATURE_GLOBAL_SEARCH:=used
else
	DROID_FEATURE_DEFINES += FEATURE_GLOBAL_SEARCH:=unused
endif
ifeq ($(FEATURE_OVERLAY_APP), used)
	DROID_FEATURE_DEFINES += FEATURE_OVERLAY_APP:=used
else
	DROID_FEATURE_DEFINES += FEATURE_OVERLAY_APP:=unused
endif
ifeq ($(FEATURE_GENERIC_QR_CODE_SUPPORT), used)
	DROID_FEATURE_DEFINES += FEATURE_GENERIC_QR_CODE_SUPPORT:=used
else
	DROID_FEATURE_DEFINES += FEATURE_GENERIC_QR_CODE_SUPPORT:=unused
endif
ifeq ($(FEATURE_SD_PORT_SUPPORT), used)
	DROID_FEATURE_DEFINES += FEATURE_SD_PORT_SUPPORT:=used
else
	DROID_FEATURE_DEFINES += FEATURE_SD_PORT_SUPPORT:=unused
endif

ifeq ($(FEATURE_TIME_BASED_BLOCK), used)
	DROID_FEATURE_DEFINES += FEATURE_TIME_BASED_BLOCK:=used
else
	DROID_FEATURE_DEFINES += FEATURE_TIME_BASED_BLOCK:=unused
endif

ifeq ($(FEATURE_HDMI_CEC_SUPPORT), used)
	DROID_FEATURE_DEFINES += FEATURE_HDMI_CEC_SUPPORT:=used
else
	DROID_FEATURE_DEFINES += FEATURE_HDMI_CEC_SUPPORT:=unused
endif

ifeq ($(FEATURE_FP_MONITORING), used)
	DROID_FEATURE_DEFINES += FEATURE_FP_MONITORING:=used
else
	DROID_FEATURE_DEFINES += FEATURE_FP_MONITORING:=unused
endif

ifeq ($(strip $(FEATURE_CHANNEL_SEGMENTATION)), used)
	DROID_FEATURE_DEFINES += FEATURE_CHANNEL_SEGMENTATION:=used
	export JAVA_FEATURE_CHANNEL_SEGMENTATION:=on
else
	DROID_FEATURE_DEFINES += FEATURE_CHANNEL_SEGMENTATION:=unused
	export JAVA_FEATURE_CHANNEL_SEGMENTATION:=off
endif

export DROID_FEATURE_DEFINES

# Export build environment variables for Ant build.xml
export CUSTOMER:=$(CUSTOMER)
export BUILD_TOOL_PATH:=$(BUILD_TOOL_PATH)
export TARGET:=$(TARGET)

# Export feature definitions as string (same pattern as ENGINE_JAVA_FEATURES)
export DROID_JAVA_FEATURES:=$(DROID_FEATURE_DEFINES)

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


