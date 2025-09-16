/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: Catalog part of XTT037 interface for XTV Services
\*****************************************************************************/

#ifndef _X37_ARCMAN_H_
#define _X37_ARCMAN_H_

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"			/* general type information */
#include "xtvser_comp_ids.h"	/* component ids to be used in error codes generation */
#include "x37_common.h"			/* Common 37 API definitions */
#include "x37_ctlg_proj.h"		/* catalog proj 37 API definitions */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef enum XARCMAN_REQUEST_TYPE_ 
{
	E_XARCMAN_REQUEST_TYPE_UNDEF = 0,
	E_XARCMAN_REQUEST_TYPE_ARCHIVE,
	E_XARCMAN_REQUEST_TYPE_RETRIEVE,
	E_XARCMAN_REQUEST_TYPE_LAST
} XARCMAN_REQUEST_TYPE;


typedef struct XARCMAN_ARCHIVING_INFO_
{
	XCATALOG_ARCHIVE_STATUS	archive_status; 
	XULONG					actual_program_size;
	XULONG					estimated_program_size;
} XARCMAN_ARCHIVING_INFO;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief .
    @param[in] prog_id		program id
    @param[out] req_type 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise 
*/
PUBFUNC XSTATUS XARCMAN_RequestArchiving(_in_ XPROGRAM_ID 			prog_id,
										 _in_ XARCMAN_REQUEST_TYPE 	req_type);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Get information on certain program
    @param[in] prog_id	program id
    @param[out] info  
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise 
*/
PUBFUNC XSTATUS XARCMAN_GetArchivingInfo(_in_  XPROGRAM_ID 				prog_id,
										 _out_ XARCMAN_ARCHIVING_INFO 	*info);
/*===========================================================================*/



#endif      /* #ifndef _X37_ARCMAN_H_ */

