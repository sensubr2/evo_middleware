#/******************************************************************************\
#  Copyright (C) 2006  : NDS Ltd.

#  P R O P R I E T A R Y        C O N F I D E N T I A L

#  The copyright of this document is vested in NDS Ltd. without whose prior
#  written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.

#  ===========================================================================
#  \Common Makefile for Metadata Indexer. 
#  ===========================================================================
#  VSS file:    $Workfile: $    $Revision: $
#  VSS last change:    $Author: $    $Date: $    $Modtime: $

#\******************************************************************************/

#
# sub-components that this component relies on, if such exist
# the components must be compiled before this one
#
DEPENDANT_COMPONENTS := \

# redefine or add variables received from the makefile that called us
# so that we could add more compiler flags needed specifically
# for this component.
#
CPPDEFINES += \

#
# source files
#
SRCS := \
msm_indexer.c \
meta_stb.c