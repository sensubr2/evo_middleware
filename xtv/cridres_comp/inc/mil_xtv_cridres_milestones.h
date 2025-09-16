/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/
#ifndef _XTV_CRIDRESOLVER_MS_
#define _XTV_CRIDRESOLVER_MS_



#include "mil_xtv_sub_components.h"


#define MS_COMPONENTS_ID MS_COMP_XTV
#define MS_SUB_COMPONENTS_ID _MIL_G_CRID

typedef enum
{
    /*Crid Resolver init status*/
    CRID_RESOLVER_INIT__ = 1,
    /*The Crid Resolver is ready*/
    CRID_RESOLVER_READY__,
    /*Add a crid to the Crid Resolver*/
    CRID_RESOLVER_ADD__CRID_NAME_s,
    /*Process a crid*/
    CRID_RESOLVER_PROCESS_CRID__NAME_s,
    /*A result is found and cached!*/
    CRID_RESOLVER_RESULT_AVAILABLE__HANDLE_d,
    /*Client take the CRID info result*/
    CRID_RESOLVER_CLIENT_RETRIEVE_INFO__HANDLE_d,
    /*A CRID infor was released*/
    CRID_RESOLVER_RELEASE_INFO__HANDLE_d
} XTV_CRID_RESOLVER_MILESTONES;

#endif /*_XTV_CRIDRESOLVER_MS_*/

