/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */
#include "xdebug_ng.h" 
#include "xt_t048.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, GMS)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/


/*===========================================================================*/
XSTATUS XMW_PROGRAM_Create (_in_ const XLOCATOR_FILE *pFile)
{
	return (XSTATUS_OK);
}

/*===========================================================================*/
XSTATUS XMW_PROGRAM_Delete (_in_ const XLOCATOR_FILE *pFile)
{
	return (XSTATUS_OK);
}

/*===========================================================================*/
XSTATUS XMW_PROGRAM_GetSize (_in_  const XLOCATOR_FILE	*pFile,
                             _out_ XULONG				*pSize)
{
	return (XSTATUS_OK);
}

/*===========================================================================*/
XSTATUS XMW_PROGRAM_IsExist (_in_  const XLOCATOR_FILE	*pFile,
                             _out_ XBOOL				*pIs_exist)
{
	return (XSTATUS_OK);
}
/*===========================================================================*/
XSTATUS XMW_PROGRAM_Cut (_in_  const XLOCATOR_FILE	*pFile,
						 _in_  XPOSITION_OFFSET		from_where,
						 _in_  XDURATION			cut_position,
						 _out_ XDURATION			*pReal_cut_position)
{
	return (XSTATUS_OK);
}

/*===========================================================================*/
XSTATUS XMW_PROGRAM_CutAndSave (_in_  const XLOCATOR_FILE	*pFile,
								_in_  const XLOCATOR_FILE	*pSave_file,
								_in_  XPOSITION_OFFSET 		from_where,
								_in_  XDURATION				cut_position,
								_out_ XDURATION				*pReal_cut_position)
{
	return (XSTATUS_OK);
}

XSTATUS  XTVMA_GetRecSafeTime (char *recName, unsigned long *recSafeTime)
{
	return (XSTATUS_OK);
}

XSTATUS  XTVMA_TruncateRec (char *recName, unsigned long timeOffset, unsigned long *actualTimeOffset)
{
	return (XSTATUS_OK);
}

