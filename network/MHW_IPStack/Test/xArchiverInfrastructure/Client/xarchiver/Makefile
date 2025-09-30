#
# export all variables for use in sub-makes
#
.EXPORT_ALL_VARIABLES:

#
# this makefile name - for recursive calls to itself if necessary
#
MAKEFILENAME = Makefile

####################
# general variables
####################

#
#command for deleting files
#
RM = rm

#
#copy command
#
CP = cp


#
#name of object and source dirs in sub-components
#
OBJ_DIR = obj
SRC_DIR = src


#
#path to the directories where the libraries reside
# the libraries are the output product of making
# the sub-component.
#
TOP_BUILD_DIR_nondebug := ../xtvser_build/non_debug
TOP_BUILD_DIR_debug := ../xtvser_build/debug

#
#path to the directories where the libraries reside
# the libraries are the output product of making
# the sub-component.
#
BUILD_DIR_nondebug := ../$(TOP_BUILD_DIR_nondebug)
BUILD_DIR_debug := ../$(TOP_BUILD_DIR_debug)

#
#path to the directories where the libraries reside.
# this path has a format of slashes that is useable
# when deleting under windows
#
BUILD_DIRECTORY_FOR_DEL_nondebug := ..\..\xtvser_build\non_debug
BUILD_DIRECTORY_FOR_DEL_debug := ..\..\xtvser_build\debug

#
# compile utilitites dir
#
BIN_DIR = ../../bin

#
# MNOP tree dir
#
TREE_DIR = ../../mnop


#
# MHW dir
#
MHW_DIR = ../../mhw

#
# Hermes tree libs directory
#
DEPLOY_DIR_DEBUG = e:/mbot/hermes_tree/mware/nds_xtv/bcm7038/debug
DEPLOY_DIR_NONDEBUG = e:/mbot/hermes_tree/mware/nds_xtv/bcm7038/non_debug

###########################################################################
#                    BEGINNIG OF PVR2 DEFINITIONS                         #
#                    PVR2 = Sky+ HD - using Multi 4.05                    #
###########################################################################

#
#batch files that perform compilation and link for the pvr2 platform
#
pvr2_CC := $(BIN_DIR)/pvr2CC.bat
pvr2_CPP := $(BIN_DIR)/pvr2CCPP.bat 
pvr2_LIB := $(BIN_DIR)/pvr2LL.bat


#
#library and object files extension for the pvr2 platform
#
pvr2_LIB_EXT = lib
pvr2_OBJ_EXT = o


#
#common compiler flags for the pvr2 platform
#
pvr2_CCFLAGS_COMMON := -sda=0 \
  -O0 -G --diag_suppress 494 -cpu=mips64_5kf -gnu -signedchar -noshortenum \
  -bigendian -D__mips64_5kf__ \
  -D__BIG_ENDIAN__ -D__LONG_INT__ -D__LONG_ALIGN__ -D__FLAT__ \
  -D_REENTRANT -DGHS -DOSA_TYPE -DOSA_TYPE_NUCLEUS \
  -DXTVSER_CONFIG_PROJECT_SKY_PLUS \
  -DXTVSER_CONFIG_PSC_ON \
  -DXTVSER_CONFIG_XVOD_ON \
  -DXTVSER_CONFIG_OTV_ENV \
  -DROLLBACK_SUPPORT \
  -DOPENTV -DNATIVE -DMLC_IN_NATIVE \
  -DXTVSER_CONFIG_PLATFORM_PVR1 \
  -DXTVSER_SKY_HD_PROJECT \
  -DXTVSER_CONFIG_XTV_ROADMAP_5 \
  
  
#
#common debug compiler flags for the pvr2 platform
#
pvr2_CCFLAGS_debug := -O0 -ga \
  -DDEBUG \
  -DPSC_DEBUG_ON \
  -DSERIES_CONFIG_XVOD_DEBUG_ON \
  -DSERIES_CONFIG_SERIES_QC_TEST \
  -DDEVICEMAN_CONFIG_DEBUG_ON \
#  -DXDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_TRACE1 \
  -DXDEBUG_CONFIG_COMPILE_LEVEL=XDEBUG_LEVEL_MAX \
  -DPANEL_CONFIG_DEBUG_ON \
  -DCOREPORTING_DEBUG_ON 
  
#
#common non-debug compiler flags for the pvr2 platform
#
pvr2_CCFLAGS_nondebug := -O0 \
#    -DXDEBUG_CONFIG_COMPILE_LEVEL="XDEBUG_LEVEL_NONE"
    -DXDEBUG_CONFIG_COMPILE_LEVEL="XDEBUG_LEVEL_MAX"

#
#common debug compiler include paths for the pvr2 platform
#
#pvr2_CCFLAGS_INC := -I ./inc  -I ../include -I ../CorePorting_SkyPlus/inc -I ../AppPorting_SkyPlus/inc -I ../../../opentv/include \
#  -I ../inc -I ../../include -I ../../../../opentv/include \
#  -I ../../inc -I ../../../include -I ../../../../../opentv/include

#pvr2_CCFLAGS_INC := -I./inc  -I$(TREE_DIR)/nds/xtrvser/inc -I$(TREE_DIR)/nds/include -I$(TREE_DIR)/opentv/include -I$(TREE_DIR)/nds/xtrvser/pscser/inc
pvr2_CCFLAGS_INC :=  -I$(TREE_DIR)/nds/xtrvser/inc -I$(TREE_DIR)/nds/include -I$(TREE_DIR)/opentv/include \
-I$(TREE_DIR)/nds/xtrvser/pscser/inc -I$(MHW_DIR) 


###########################################################################
#                       END OF PVR2 DEFINITIONS                           #
###########################################################################




###########################
# Building sub-components #
###########################


#
# names of pvr2 sub-components
#
pvr2_SUB_COMPONENTS = posix_fs tftp_bsd dl_man protocol applogic tcpclient

#pvr2_SUB_COMPONENTS = posix_fs tftp_bsd dl_man protocol applogic xtv_project tcpclient

#pvr2_SUB_COMPONENTS = dl_man ocodebridge xtv_project pscser xosglue

#pvr2_SUB_COMPONENTS = pscser xosglue tftp

#pvr2_SUB_COMPONENTS = xtv_project coreporting xosglue xdebug xutils xclient xsetup xdb ocodebridge pscser newbdom series deviceman mdi rhl rembook bgtask cmdhist xtvfs tftp

#pvr2_SUB_COMPONENTS = xtv_project coreporting xosglue xdebug xutils xclient xsetup xdb ocodebridge pscser pscser_4min newbdom series deviceman mdi rhl rembook bgtask cmdhist xdebug_dtd xdebug_abort xdebug_dtd_abort

.PHONY : all clean cleanpvr1 cleanpvr2 pvr1 $(pvr1_SUB_COMPONENTS) $(pvr2_SUB_COMPONENTS)

all: ;

#
#call sub-component's makefile's clean target to delete it's library files
#
clean:
	$(MAKE) -f $(MAKEFILENAME) $($(PROJ)_SUB_COMPONENTS) SUBTARGET=clean

cleanpvr1:
	$(MAKE) -f $(MAKEFILENAME) PROJ=pvr1 clean

cleanpvr2:
	$(MAKE) -f $(MAKEFILENAME) PROJ=pvr2 clean


pvr1:
	$(MAKE) -f $(MAKEFILENAME) PROJ=pvr1 $(pvr1_SUB_COMPONENTS)

pvr2:
	$(MAKE) -f $(MAKEFILENAME) PROJ=pvr2 $(pvr2_SUB_COMPONENTS)
	
pvr2deploy: pvr2
	$(CP) $(TOP_BUILD_DIR_nondebug)/dl_man_nondebug.lib $(DEPLOY_DIR_NONDEBUG)
	$(CP) $(TOP_BUILD_DIR_debug)/dl_man_debug.lib $(DEPLOY_DIR_DEBUG)
	$(CP) $(TOP_BUILD_DIR_nondebug)/tftp_bsd_nondebug.lib $(DEPLOY_DIR_NONDEBUG)
	$(CP) $(TOP_BUILD_DIR_debug)/tftp_bsd_debug.lib $(DEPLOY_DIR_DEBUG)
	$(CP) $(TOP_BUILD_DIR_nondebug)/protocol_nondebug.lib $(DEPLOY_DIR_NONDEBUG)
	$(CP) $(TOP_BUILD_DIR_debug)/protocol_debug.lib $(DEPLOY_DIR_DEBUG)
	$(CP) $(TOP_BUILD_DIR_nondebug)/applogic_nondebug.lib $(DEPLOY_DIR_NONDEBUG)
	$(CP) $(TOP_BUILD_DIR_debug)/applogic_debug.lib $(DEPLOY_DIR_DEBUG)
#	$(CP) $(TOP_BUILD_DIR_nondebug)/xtv_project_nondebug.lib $(DEPLOY_DIR_NONDEBUG)
#	$(CP) $(TOP_BUILD_DIR_debug)/xtv_project_debug.lib $(DEPLOY_DIR_DEBUG)
	$(CP) $(TOP_BUILD_DIR_nondebug)/posix_fs_nondebug.lib $(DEPLOY_DIR_NONDEBUG)
	$(CP) $(TOP_BUILD_DIR_debug)/posix_fs_debug.lib $(DEPLOY_DIR_DEBUG)
	$(CP) $(TOP_BUILD_DIR_nondebug)/tcp_client_nondebug.lib $(DEPLOY_DIR_NONDEBUG)
	$(CP) $(TOP_BUILD_DIR_debug)/tcp_client_debug.lib $(DEPLOY_DIR_DEBUG)

#
#call each sub-component's makefile with relevant parameters
#

$(pvr1_SUB_COMPONENTS):
	$(MAKE) -C $@ -f $@.make $(SUBTARGET) BUILD_TYPE=nondebug BUILD_DIRECTORY=$(BUILD_DIR_nondebug) BUILD_DIRECTORY_FOR_DEL=$(BUILD_DIRECTORY_FOR_DEL_nondebug)
	$(MAKE) -C $@ -f $@.make $(SUBTARGET) BUILD_TYPE=debug BUILD_DIRECTORY=$(BUILD_DIR_debug) BUILD_DIRECTORY_FOR_DEL=$(BUILD_DIRECTORY_FOR_DEL_debug)


$(pvr2_SUB_COMPONENTS):
	$(MAKE) -C $@ -f $@.make $(SUBTARGET) BUILD_TYPE=nondebug BUILD_DIRECTORY=$(BUILD_DIR_nondebug) BUILD_DIRECTORY_FOR_DEL=$(BUILD_DIRECTORY_FOR_DEL_nondebug)
	$(MAKE) -C $@ -f $@.make $(SUBTARGET) BUILD_TYPE=debug BUILD_DIRECTORY=$(BUILD_DIR_debug) BUILD_DIRECTORY_FOR_DEL=$(BUILD_DIRECTORY_FOR_DEL_debug)

#pscser_4min:
#	$(MAKE) -C pscser -f $@.make $(SUBTARGET) BUILD_TYPE=nondebug BUILD_DIRECTORY=$(BUILD_DIR_nondebug) BUILD_DIRECTORY_FOR_DEL=$(BUILD_DIRECTORY_FOR_DEL_nondebug)
#	$(MAKE) -C pscser -f $@.make $(SUBTARGET) BUILD_TYPE=debug BUILD_DIRECTORY=$(BUILD_DIR_debug) BUILD_DIRECTORY_FOR_DEL=$(BUILD_DIRECTORY_FOR_DEL_debug)
#
xtv_project:
	$(MAKE) -C $@/skyplus -f $@.make $(SUBTARGET) BUILD_TYPE=nondebug BUILD_DIRECTORY=../../../xtvser_build/non_debug BUILD_DIRECTORY_FOR_DEL=..\..\..\xtvser_build\non_debug
	$(MAKE) -C $@/skyplus -f $@.make $(SUBTARGET) BUILD_TYPE=debug BUILD_DIRECTORY=../../../xtvser_build/debug BUILD_DIRECTORY_FOR_DEL=..\..\..\xtvser_build\debug
#
coreporting:
	$(MAKE) -C $@/opentv -f $@.make $(SUBTARGET) BUILD_TYPE=nondebug BUILD_DIRECTORY=../../../xtvser_build/non_debug BUILD_DIRECTORY_FOR_DEL=..\..\..\xtvser_build\non_debug
	$(MAKE) -C $@/opentv -f $@.make $(SUBTARGET) BUILD_TYPE=debug BUILD_DIRECTORY=../../../xtvser_build/debug BUILD_DIRECTORY_FOR_DEL=..\..\..\xtvser_build\debug
#
xosglue:
	$(MAKE) -C $@/nucleus -f $@.make $(SUBTARGET) BUILD_TYPE=nondebug BUILD_DIRECTORY=../../../xtvser_build/non_debug BUILD_DIRECTORY_FOR_DEL=..\..\..\xtvser_build\non_debug
	$(MAKE) -C $@/nucleus -f $@.make $(SUBTARGET) BUILD_TYPE=debug BUILD_DIRECTORY=../../../xtvser_build/debug BUILD_DIRECTORY_FOR_DEL=..\..\..\xtvser_build\debug
#
cmdhist:
	$(MAKE) -C rembook/$@ -f $@.make $(SUBTARGET) BUILD_TYPE=nondebug BUILD_DIRECTORY=../../../xtvser_build/non_debug BUILD_DIRECTORY_FOR_DEL=..\..\..\xtvser_build\non_debug
	$(MAKE) -C rembook/$@ -f $@.make $(SUBTARGET) BUILD_TYPE=debug BUILD_DIRECTORY=../../../xtvser_build/debug BUILD_DIRECTORY_FOR_DEL=..\..\..\xtvser_build\non_debug
#
#xdebug_dtd:
#	$(MAKE) -C xdebug -f $@.make $(SUBTARGET) BUILD_TYPE=nondebug BUILD_DIRECTORY=$(BUILD_DIR_nondebug) BUILD_DIRECTORY_FOR_DEL=$(BUILD_DIRECTORY_FOR_DEL_nondebug)
#	$(MAKE) -C xdebug -f $@.make $(SUBTARGET) BUILD_TYPE=debug BUILD_DIRECTORY=$(BUILD_DIR_debug) BUILD_DIRECTORY_FOR_DEL=$(BUILD_DIRECTORY_FOR_DEL_debug)
#
#xdebug_abort:
#	$(MAKE) -C xdebug -f $@.make $(SUBTARGET) BUILD_TYPE=nondebug BUILD_DIRECTORY=$(BUILD_DIR_nondebug) BUILD_DIRECTORY_FOR_DEL=$(BUILD_DIRECTORY_FOR_DEL_nondebug)
#	$(MAKE) -C xdebug -f $@.make $(SUBTARGET) BUILD_TYPE=debug BUILD_DIRECTORY=$(BUILD_DIR_debug) BUILD_DIRECTORY_FOR_DEL=$(BUILD_DIRECTORY_FOR_DEL_debug)
#
#xdebug_dtd_abort:
#	$(MAKE) -C xdebug -f $@.make $(SUBTARGET) BUILD_TYPE=nondebug BUILD_DIRECTORY=$(BUILD_DIR_nondebug) BUILD_DIRECTORY_FOR_DEL=$(BUILD_DIRECTORY_FOR_DEL_nondebug)
#	$(MAKE) -C xdebug -f $@.make $(SUBTARGET) BUILD_TYPE=debug BUILD_DIRECTORY=$(BUILD_DIR_debug) BUILD_DIRECTORY_FOR_DEL=$(BUILD_DIRECTORY_FOR_DEL_debug)
#
xtvfs:
	$(MAKE) -C $@ -f $@.make skyhd
