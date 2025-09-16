/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: splicer manager manages the pool of splicer objects, i.e. it is in charge of
   allocating de-allocating and finding splicer.
 
\*****************************************************************************/

#ifndef SPLICER_MGR_H
#define SPLICER_MGR_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

#ifdef __cplusplus
/* project include files */
#include "splicer.hpp"
extern "C"
{
#include "ms_types.h"
#include "ms_staticlist.h"
}

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

namespace MSCPP
{
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
class SPLICER_MGR
{
public:

/*===========================================================================*/
static MS_STATUS InitMemory(void);
/*!<
  \Description: Declares memory needed for the splicer manager
  \Parameters:
  \-  :
  \Returns: MS_STATUS_OK or else otherwise
  \*===========================================================================*/

/*===========================================================================*/
static MS_STATUS Init(void);
/*!<
  \Description: Initializes the splicer manager
  \Parameters:
  \-  :
  \Returns: MS_STATUS_OK
  \*===========================================================================*/

/*===========================================================================*/
static MS_STATUS NewSplicer(_out_ SPLICER  **pp_splicer);
/*!<
  \Description: Allocates a new splicer object.
  \Parameters:
  \- pp_splicer : Will point to the newly created splicer.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/

/*===========================================================================*/
static MS_STATUS DeleteSplicer(_in_ SPLICER	*p_splicer);
/*!<
  \Description: Delete the given splicer and free resources.
  \Parameters:
  \- p_splicer : Pointer to the splicer to be deleted
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/

/*===========================================================================*/
static SPLICER* GetSplicerByXcon(_in_ XCONNECTION	xcon);
/*!< 
  \Description: Finds the SPLICER that the given xcon is belongs to.
  \Parameters:
  \- xcon : The xconnection to compare by.
  \Returns: pointer to the splicer object if such exists, XNULL otherwise
  \*===========================================================================*/


/*===========================================================================*/
static MS_STATUS Term(void);
/*!<
  \Description: Terminates the splicer manager
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
\*===========================================================================*/
private:

static ms_staticlist SplicerList;

/* maximum number of splicer objects allowed in all the media streamer (in total) */
static XLONG MaxSplicers;

static unsigned char CompareIsXconInSplicer(_in_ const void *p_void_xcon,
				     _in_  const void *p_void_splicer_node);

static XULONG SplicersBufferSize(void);

};
};
#endif
#endif /* SPLICER_MGR_H */
