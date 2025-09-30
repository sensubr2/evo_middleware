#/******************************************************************************\
#  Copyright (C) 2003  : NDS Ltd.

#  P R O P R I E T A R Y        C O N F I D E N T I A L

#  The copyright of this document is vested in NDS Ltd. without whose prior
#  written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.

#  ===========================================================================
#  \Common Makefile for Signaling Detector. This makefile lists all the generic
#  source files, includes and defines. This file will be included by all
#  project-specific makefile, which will define appropriate make-variables
#  beforehand in order to cater the requested Signaling Detector profile.

#  ===========================================================================
#  VSS file:    $Workfile: $    $Revision: $
#  VSS last change:    $Author: $    $Date: $    $Modtime: $

#\******************************************************************************/

#
# sub-components that this component relies on, if such exist
# the components must be compiled before this one
#
DEPENDANT_COMPONENTS := \

#
# source files
#
SRCS := \
asmlib_sd_api.c \
asmlib_sd_index.c \
asmlib_sd_record.c \
asmlib_sd_playback.c \
asmlib_sd_common.c \
asmlib_sd_initerm.c \
asmlib_sd_reactor.c \
asmlib_sd_client_nfy.c \
asmlib_sd_os_port_cmc.c \
asmlib_sd_shared_session.c \
asmlib_sd_shared_session_list.c \
asmlib_sd_conn_session.c \
asmlib_sd_event.c \
asmlib_sd_inpoint_delayer.c \
asmlib_sd_matcher_port_mor.c \
asmlib_sd_parser.c \
asmlib_sd_parser_port_scte35.c
