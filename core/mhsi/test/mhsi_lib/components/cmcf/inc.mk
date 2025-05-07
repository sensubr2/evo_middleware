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
#  Description  :  Build option for CMCF components
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision:
#
##############################################################################
#
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Name of the component library
#  COMPONENT_INCLUDE_PATHS              Include path for headers used by this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  NDS_ROOT                             Root directory
#
##############################################################################

ENABLE_CMCF_TEST:=unused

FEATURE_MHC_SUPPORT := used

FEATURE_MHSI_SUPPORT := used

FEATURE_HE_PURCHASE_SUPPORT := unused
MHC_HTTP_WRAPPER_USES := none

#########################
#      RMD SUPPORT      #
#########################

FEATURE_RICH_METADATA := none
FEATURE_MDM_THUMBNAIL_CACHING := none
FEATURE_CHANNEL_LOGO := none

#########################
# GLOBAL SEARCH FEATURE #
#########################

FEATURE_GLOBAL_SEARCH := unused
FEATURE_IP_CMDC_CLIENT := unused
FEATURE_IP_CMDC_SI_CLIENT := unused

###########################
# UNIFIED PLANNER FEATURE #
###########################

FEATURE_UNIFIED_PLANNER_SUPPORT := unused

################
# NPVR FEATURE #
################

FEATURE_NPVR_SUPPORT := unused

############################
# CMCF SYSTEM ITC SUPPORT  #
############################

CMCF_INC_SYSTEM_ITC := unused

###############################
# CMCF SYSTEM STRING SUPPORT  #
###############################

CMCF_INC_SYSTEM_STRING := unused

##############################
# CMCF SYSTEM ALARM SUPPORT  #
##############################

CMCF_INC_SYSTEM_ALARM := unused

###############################
# CMCF SYSTEM LOCATOR SUPPORT #
###############################

CMCF_INC_SYSTEM_LOCATOR := unused

#####################
# Remote UI Service #
#####################

FEATURE_UPNP_REMOTE_UI_SERVICE := unused

#######################
# UPNP Media Renderer #
#######################

FEATURE_UPNP_MEDIARENDERER := unused

###########################
#UPNP Media Server Support#
###########################

FEATURE_UPNP_MEDIASERVER := unused

###########################
#  Media Center Support   #
###########################

FEATURE_MEDIA_CENTER := unused
FEATURE_MR_DVR_CLIENT_PH2 := unused

######################################
# PANORAMA COREDIAG REMOTE DEBUGGING #
######################################

FEATURE_REMOTEDIAG_PANORAMA := unused

############ VWS INFRA ##############
FEATURE_VWS_SUPPORT := unused

###########################
#Multi Process FW Support #
###########################

FEATURE_MULTI_PROC_SYSTEM := unused

##############################
#          FOR DUPM          #
##############################

FEATURE_CONTENT_USER_RATING := unused

###############################
#        For HTTP SERVER      #
###############################

FEATURE_HTTP_SERVER := unused

###############################
#         For PCDB Support    #
###############################

FEATURE_PCDB_SUPPORT := unused

###############################
#         Other CMCF Support  #
###############################

CMCF_INC_DBENGINE	:= used

CMCF_INC_SYSTEMUTIL_DLIST := unused

CMCF_INC_SYSTEMUTIL_MUTEX :=unused

CMCF_INC_SYSTEMUTIL_THREAD :=unused

CMCF_INC_SYSTEMUTIL_THREAD_CFG :=used

CMCF_INC_SYSTEMUTIL_CTX :=used

CMCF_INC_SYSTEM_TIME :=unused

CMCF_INC_SYSTEM_CONFIG :=unused

CMCF_INC_MEMMAN := unused

CMCF_INC_DIAG := unused

CMCF_INC_NSA := used

CMCF_INC_ZLIB := unused

#*********************************************************
# If component is build in debug mode then enable debug
# level for CMC.
#*********************************************************

CMCF_D := none

################################
#    XDEBUG FEATURE SUPPORT    #
################################
CORE_XDEBUG_PATH := none
FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT := unused

#####################################
# Enables compilation of test code###
#####################################

USE_BASIC_CUNIT_TESTING := unused
CMCF_MEMMAN_MEM_CHECKER := unused
FEATURE_DEBUG_STACK_TRACE := unused

###################
# End of makefile #
###################

