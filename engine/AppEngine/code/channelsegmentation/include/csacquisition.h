/******************************************************************************
*           Copyright (c) 2019       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Channel Segmentation    main                        *
*  File Name           :  acaquisition.h                                      *
*  Author              :  Revathi                                             *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  acquisition of profile and campaign files           *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
* 
*                                                                             *
******************************************************************************/
#ifndef _ACQUISITION_H_
#define _ACQUISITION_H_

#ifdef _DEBUG
#define CS_DBUG_PRINT
#define CS_DBUG_PRINT_TIMESTAMP
#endif

#define CAMPAIGN_BINARY_FILE "campaign-binary.dat"
#define PROFILE_BINARY_FILE "profile-binary.dat"

typedef enum _CS_MHC_CLIENT
{
    CS_MHC_CLIENT_PROFILE,
    CS_MHC_CLIENT_CAMPAIGN
} CS_MHC_CLIENT;

/**********************************************************************/
/* Function: CSACQUISITION_AcquisitionStart                           */
/*                                                                    */
/* Description:function to acquire the channel segment binary files   */
/*                                                                    */
/* Parameters: void                                                   */
/* Return    :void                                                    */
/**********************************************************************/
void CSACQUISITION_AcquisitionStart(void);

/* Called after Profile processing is terminal and transient ownership is clear.
 * Releases the module synchronously, removes its file, then services pending work. */
STATUS CSACQUISITION_ProfileProcessingComplete(void);
/* Acquisition, cleanup or a queued carousel request takes reevaluation priority. */
BOOLEAN CSACQUISITION_ProfileUpdatePending(void);

#endif /*_ACQUISITION_H_*/
