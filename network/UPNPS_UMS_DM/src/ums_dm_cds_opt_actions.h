/*****************************************************************************
*  Copyright (c) 2011  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           : Content Streaming And Transcoding, Sync And Go
*  Task/Module Name       : UMS Data Manager, optional CDS actions
*  File Name              : ums_cds_opt_actions.h
*  Author                 : Kishan Godugu
*  Originated             :
*
*  Description            : This header file is internal to UMS DM module.
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _UMS_CDS_DM_OPT_ACT_H
#define _UMS_CDS_DM_OPT_ACT_H
#ifdef __cplusplus
extern "C" {
#endif

#include "type.h"

/* Action ID(2 Bytes) + Desc Lenght(2 Bytes) + Private Data(4 Bytes) + Program ID type (1 Byte ) + Program ID (4 Bytes)*/
#define DELETE_RESOURCE_DESC_SIZE  (2u + 2u + 4u + 1u + 4u)

/* Action ID Size */
#define DELETE_RESOURCE_ACTION_ID_SIZE         (2u)

/* Action Desc Length Size */
#define DELETE_RESOURCE_ACTION_DESC_LEN_SIZE   (2u)

/*******************************************************************************
 *
  *  Function Name : UMS_DM_CDS_OptionalAction_DeleteResourceCb
 *  Description   :  UMS Callback function used to delete transcoded item from the list..
 *
 *  param[in] resource_uri - URI of the item to be deleted.
 *  param[in] request_handle - UMS action request handle to be used when sending reply to UMS..

 *  Returns #UMS_DM_SOAP_E_ACTION_SUCCESS - If successful
 *  Returns #UMS_DM_SOAP_E_ACTION_FAILED - If failed
 *  Returns #UMS_DM_SOAP_E_INVALID_ARGS - If invalid param was passed
 *
 ******************************************************************************/

uint32_t UMS_DM_CDS_OptionalAction_DeleteResourceCb(const UMS_String resource_uri,
                                                    void *request_handle);
/*******************************************************************************
 *  Function Name : UMS_DM_CDS_OptionalActions_Init
 *  Description   : *  UMS Optional  CDS actions initialization .
 *
 *  param[in] none
 *  param[out] None.
 *
 *  Returns #OK - If successful
 *  Returns #NOT_OK - If failed
 *  Returns #NOT_OK - If invalid param was passed
 *
 ******************************************************************************/
STATUS UMS_DM_CDS_OptionalActions_Init(void);

/*******************************************************************************
  *  Function Name : PrepareDeleteResourceReq
 *  Description   : *  This function converts uri to program ID.
 *  param[in] resource_uri - URI to be deleted.
 *  param[in] request_handle - UMS action request handle to be used when sending reply to UMS..
 *
 *  Returns #OK - If successful
 *  Returns #NOT_OK - If failed
 *  Returns #NOT_OK - If invalid param was passed
 *
 ******************************************************************************/


STATUS PrepareAndSendDeleteResReq(const UMS_String resource_uri,
                                                    void *request_handle);

/*******************************************************************************
 *
 *  Function Name : PostDeleteResourceReq
 *  Description   : This function prepares delete resource  descriptor and post event to Engine
 *  Parameters    : [In]program_id  - Event ID to be deleted.
 *  Parameters....: [In]prog_id_type..- 1= Transcoded item and 0= Normal PVR recorded
 *  Parameters....: [In]private_data..- Private data used in response
 *
 *  Changes       : None
 *  Returns       : OK - On success
 *                  NOT_OK - On failure
 ******************************************************************************/

STATUS PostDeleteResourceReq(ULONG program_id,
                                       UBYTE prog_id_type,
                                       void* private_data);

#ifdef __cplusplus
};
#endif

#endif /* _UMS_CDS_DM_OPT_ACT_H */

