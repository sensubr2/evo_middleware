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
#  File Name    :  libraries.mk
#  Version      :
#  Type of file :  makefile
#  Description  :  This file has the propect specific library's. Either to build
#                  or are pre-built. It is called from the orginal libraries.mk
#
# RULE:
# Do not use spaces in the name of a library!
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision:   1.4  $$Author:   vinayv  $$Date:   Oct 10 2006 10:45:52  $
#
##############################################################################
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
# COMPONENT_SOURCE_LIBRARIES:           A space separated list of
#                                       library names.
##############################################################################

LIBRARIES_MAKEDIR_fusion_mfs:=migration_fusion_playback/fusion_mfs/src
LIBRARIES_OUTDIR_fusion_mfs:=migration_fusion_playback/fusion_mfs
LIBRARIES_INCDIR_fusion_mfs:=migration_fusion_playback/fusion_mfs/inc

LIBRARIES_MAKEDIR_fusion_metadata:=migration_fusion_playback/fusion_metadata/src
LIBRARIES_OUTDIR_fusion_metadata:=migration_fusion_playback/fusion_metadata
LIBRARIES_INCDIR_fusion_metadata:=migration_fusion_playback/fusion_metadata/inc

LIBRARIES_MAKEDIR_fusion_mediastreamer:=migration_fusion_playback/fusion_mediastreamer/src
LIBRARIES_OUTDIR_fusion_mediastreamer:=migration_fusion_playback/fusion_mediastreamer
LIBRARIES_INCDIR_fusion_mediastreamer:=migration_fusion_playback/fusion_mediastreamer/inc

LIBRARIES_MAKEDIR_fusion_wrapper:=migration_fusion_playback/fusion_wrapper/src
LIBRARIES_OUTDIR_fusion_wrapper:=migration_fusion_playback/fusion_wrapper
LIBRARIES_INCDIR_fusion_wrapper:=migration_fusion_playback/fusion_wrapper/inc