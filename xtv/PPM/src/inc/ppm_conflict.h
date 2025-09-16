/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : PPM
*  Task/Module Name    : Conflict
*  File Name           : ppm_conflict.h
*  Author              : Ashwin N
*  Originated          :
*
*  Description         : Conflict related header information
*
******************************************************************************/
#ifndef _PPM_CONFLICT_H_
#define _PPM_CONFLICT_H_

/* Contains information related to booking conflict */
typedef struct _PPM_CONFLCIT_DATA_
{
    bool                           conflict_exists; /* Variable desribes whether conflict exists */
    PPM_API_REQUEST_HANDLE         request_handle;  /* Handle for which conflict check was done */
    uint32_t                       ppm_agent_mask;  /* Contains info about which conflict exists */
    PPM_API_RESPONSE_EXTRA_INFO    extra_info;      /* Extra info related to conflict */
} PPM_CONFLCIT_DATA;

/******************************************************************************
*  Function Name : PPM_Conflict_ValidateAndTriggerConflictCheck
******************************************************************************/
/*!
*  \brief         Check for booking conflict with URCM. This will check
*                 whether conflcit check is required. If required, fill
*                 URCM conflict initiator and check for conflcit with URCM.
*
*  \param[in]     request_handle - request handle corresponding to which
*                 conflict needs to be checked.
*
*  \param[out]     triggered - Whether conflict check is triggered
*
*  \return        PPM_INT_STATUS_OK     - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_Conflict_ValidateAndTriggerConflictCheck(
                                        PPM_API_REQUEST_HANDLE request_handle,
                                        bool *triggered);

#endif /* _PPM_CONFLICT_H_ */
