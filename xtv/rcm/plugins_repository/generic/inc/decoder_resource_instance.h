/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: TUNER_INSTANCE derived from RESOURCE_INSTANCE.
  It represents a decoder instance in the system.

\*****************************************************************************/
#ifndef __DECODER_INSTANCE__
#define __DECODER_INSTANCE__

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
/* project include files */
#include "resource_instance.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef struct _DECODER_INSTANCE_
{
   RESOURCE_INSTANCE		 generic_info;
   RCM_DECDOER_GROUP_INFO	 decoder_group;
} DECODER_INSTANCE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS   DECODER_INSTANCE_Init(_in_ RCM_RESOURCE_USES_ASSIGNMENT* p_decoder, _out_ DECODER_INSTANCE* _this);

/*!<
  \Description: Initializes the resource instance. Sets its virtual functions
  and its data fields.
  \Parameters:
      \- p_tuner : Holds information that can identify the resource.instance.
      \- _this : Pointer to the instance itself.
  \Returns: X_OK when no problems occurred,
			X_ERROR otherwise.
\*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS   DECODER_INSTANCE_CanShare(_in_ XRCM_JOB_HANDLE requesting_job, _in_ XRCM_JOB_HANDLE holding_job, _out_ XBOOL* can_share);

/*!<
  \Description: Check if the requesting_job and holding job can share the
  same decoder.
  \Parameters:
      \- requesting_job : Job that requests decoder.
      \- holding_job : Job that already holds teh decoder.
      \- can_share : True if both jobs can use the same decoder, false otherwise.
  \Returns: X_OK when no problems occurred,
			X_ERROR otherwise.
\*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS   DECODER_INSTANCE_Print(_in_ DECODER_INSTANCE* p_decoder);

/*!<
  \Description: Print instance details.For debugging.
  \Parameters:
      \- p_decoder : Pointer to decoder instacnce.
  \Returns: X_OK when no problems occurred,
			X_ERROR otherwise.
\*===========================================================================*/
#endif /*__DECODER_INSTANCE__*/
