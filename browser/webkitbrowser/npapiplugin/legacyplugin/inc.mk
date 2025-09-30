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
#  File Name    :  src.mk
#  Version      :
#  Author       :  Vinod Kumar Mishra
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling smp
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
#
##############################################################################
#
#  Symbols appearing in this script
#  --------------------------------
#  Name                 Description
#  ----                 -----------
#  SOURCE_LOCATION      Source root directory
#
##############################################################################

SRC_DIR=.
H_DIR=.

INC_DIRNAME:= ${H_DIR}
SRC_DIRNAME:= ${SRC_DIR}

NF_INCLUDE_H_FILES :=	-I ..${INC_DIRNAME}						\
						-I ..${INC_DIRNAME}/npapi-headers		\
						-I ..${SRC_DIRNAME}/plugin				\
						-I ..${SRC_DIRNAME}/plugin/legacy		\
						-I ..${SRC_DIRNAME}/plugin/legacy/appman		\
						-I ..${SRC_DIRNAME}/plugin/legacy/ca			\
						-I ..${SRC_DIRNAME}/plugin/legacy/util			\
						-I ..${SRC_DIRNAME}/plugin/legacy/services		\
						-I ..${SRC_DIRNAME}/plugin/videowindow 			\
						-I ..${SRC_DIRNAME}/plugin/legacy/dtvbank

##################### PROJECT SPECIFIC INCLUDE FILES #################

COMPONENTS_DIR:=/vobs/MHC_BUILD/MHC_BuildTree/components
NDS_ROOT:=/vobs/MHC_BUILD/MHC_BuildTree/
CUSTOMER=SCTVZapper
TARGET=svzsb1

LIBRARIES_INCDIR_casm:=casm/inc
LIBRARIES_INCDIR_api_4_0:=$(LIBRARIES_INCDIR_api_4_0)
LIBRARIES_INCDIR_interactiveheaders:=$(LIBRARIES_INCDIR_interactiveheaders)
LIBRARIES_INCDIR_verifier:=verifier/include
LIBRARIES_INCDIR_hdi_4_0:=$(LIBRARIES_INCDIR_hdi_4_0)
LIBRARIES_INCDIR_graphics:=$(LIBRARIES_INCDIR_graphics)
LIBRARIES_INCDIR_ucos_wrap:=$(LIBRARIES_INCDIR_graphics)
LIBRARIES_INCDIR_AppEngine:=$(LIBRARIES_INCDIR_AppEngine)
LIBRARIES_INCDIR_psclite:=$(LIBRARIES_INCDIR_psclite)
LIBRARIES_INCDIR_xtv:=xtv/include
LIBRARIES_INCDIR_xtvser:=xtv/xtvser/inc
LIBRARIES_INCDIR_webkitbrowser:=webkitbrowser
LIBRARIES_INCDIR_appengine :=$(LIBRARIES_INCDIR_AppEngine)
LIBRARIES_INCDIR_core_4_0 :=$(LIBRARIES_INCDIR_core_4_0)
LIBRARIES_INCDIR_storage_util :=$(LIBRARIES_INCDIR_storage_util)
LIBRARIES_INCDIR_Third_Party_Components := Third_Party_Components

LIBRARIES_INCDIR_TVPAY := $(LIBRARIES_INCDIR_Third_Party_Components)/TVPAY/Wrapper/inc

COMPONENT_INCLUDE_PATHS:= -I $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+= -I $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+= -I $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_interactiveheaders)
COMPONENT_INCLUDE_PATHS+= -I $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_verifier)
COMPONENT_INCLUDE_PATHS+= -I $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)
COMPONENT_INCLUDE_PATHS+= -I $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)/include
COMPONENT_INCLUDE_PATHS+= -I $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+= -I $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+= -I $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)
COMPONENT_INCLUDE_PATHS+= -I $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)/include
COMPONENT_INCLUDE_PATHS+= -I $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/storage/
COMPONENT_INCLUDE_PATHS+= -I $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/../code/include/
COMPONENT_INCLUDE_PATHS+= -I $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_psclite)/inc/
COMPONENT_INCLUDE_PATHS+= -I $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+= -I $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)/../xtvser/inc
COMPONENT_INCLUDE_PATHS+= -I $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+= -I $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)/include
COMPONENT_INCLUDE_PATHS+= -I $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)/include
COMPONENT_INCLUDE_PATHS+= -I $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_TVPAY)

COMPONENT_INCLUDE_PATHS+= -I $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/qtbrowser
COMPONENT_INCLUDE_PATHS+= -I $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/qtbrowser/include
COMPONENT_INCLUDE_PATHS+= -I $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/qtbrowser/code/launcher
COMPONENT_INCLUDE_PATHS+= -I $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/qtbrowser/code/graphics
COMPONENT_INCLUDE_PATHS+= -I $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/qtbrowser/code/memory
COMPONENT_INCLUDE_PATHS+= -I $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/qtbrowser/code/media
COMPONENT_INCLUDE_PATHS+= -I $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/qtbrowser/code/launcher/event
COMPONENT_INCLUDE_PATHS+= -I $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/qtbrowser/code/legacy_plugin/include
COMPONENT_INCLUDE_PATHS+= -I $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_webkitbrowser)/qtbrowser/code/launcher/progressbar

QT_LIB:=/vobs/THIRD_PARTY_LIBRARIES/QT48_LIBS/evolution/platform/SKYWORTH_BCM_MIPS4K_LNUX_SCTV_01/release
COMPONENT_INCLUDE_PATHS+= -I $(QT_LIB)/include
COMPONENT_INCLUDE_PATHS+= -I $(QT_LIB)/include/QtCore
COMPONENT_INCLUDE_PATHS+= -I $(QT_LIB)/include/QtGui
COMPONENT_INCLUDE_PATHS+= -I $(QT_LIB)/include/QtWebKit
COMPONENT_INCLUDE_PATHS+= -I $(QT_LIB)/qtglue/include 
COMPONENT_INCLUDE_PATHS+= -I $(QT_LIB)/projects/$(CUSTOMER)/$(TARGET)
COMPONENT_INCLUDE_PATHS+= -I $(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)


PROJECT_SPECIFIC_INCLUDEFILES = $(COMPONENT_INCLUDE_PATHS)




##################### PROJECT SPECIFIC INCLUDE FILES #################

NF_INCLUDE_H_FILES += $(COMPONENT_INCLUDE_PATHS)
