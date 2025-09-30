/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MDM
*  Task/Module Name     : MDM Client Interface Defines
*  File Name            : mdm_client_interface.h
*  Author               : Mahind PG
*  Originated           : 29/03/2013
*
*  Description          : MDM Client Interface Defines
*
*******************************************************************************/
#ifndef __INC_MDM_CLIENT_INTERFACE__
#define __INC_MDM_CLIENT_INTERFACE__


/*!==============================================================*/
/*  ================== Structure & Defines ======================*/
/*  =============================================================*/

/*
 * MetaData Set Info Structure
 */

typedef struct _MDM_CLIENT_METADATA_SET_INFO_
{
    struct _MDM_CLIENT_METADATA_SET_INFO_ *    next;                   /* Pointer to the Next MetaData Info Node */
    API_MDM_RETRIEVAL_SOURCE                mdm_ret_src;            /* Input source Configuration */
    API_MDM_MetadataSet_Handle              metadata_handle[1];     /* Handle To the Metadata Set Created */
    uint32_t                                metadata_property_list[MDM_MAX_METADATA_ARRAY_INDEX]; /* MetaData Properties Given by the Client/App */
    uint32_t                                num_of_metadata_properties; /* No. MetaData of Properties */
}MDM_CLIENT_METADATA_SET_INFO;

typedef struct _MDM_CLIENT_PENDING_LIST_
{
    struct _MDM_CLIENT_PENDING_LIST_ *      next;           /* Pointer to the Next client pending Info Node */
    MDM_CM_CLIENT_TYPE                      client_type;    /* type of the client TNL/CHL/EVTL */
    uint32_t                                user_tag;       /* user tag value */
} MDM_CLIENT_PENDING_LIST;

/*!==============================================================*/
/*  ==================Function Prototypes =======================*/
/*  =============================================================*/


MDM_INT_STATUS MDM_CLIENT_Common_ReadFeatureSupportValues(void);

MDM_INT_STATUS MDM_CLIENT_Common_InitAssetParam(void);

MDM_INT_STATUS MDM_CLIENT_Common_Initialize(void);

uint32_t MDM_CLIENT_Common_GetFeatureEnabledMask(void);

MDM_INT_STATUS MDM_CLIENT_OnDemand_Init(void);

MDM_INT_STATUS MDM_CLIENT_Common_AddToPendingList(MDM_CLIENT_PENDING_LIST *pending_list);
bool MDM_CLIENT_Common_IsPresentInPendingList(MDM_CM_CLIENT_TYPE  client_type);
void MDM_CLIENT_Common_StartPendingCollection(void);

/*****************************************************************************
 *  Function Name : MDM_CLIENT_Common_SetSubscriberInfo
 *****************************************************************************/
 /*!
 *  \brief        This function is to set the subscriber info in MDM.
 *         
 *  \param[in]    subscriber_info  to be set.
 *
 *  \return       MDM_INT_STATUS_OK
 *  *         
 *****************************************************************************/
MDM_INT_STATUS MDM_CLIENT_Common_SetSubscriberInfo(API_MDM_SUBSCRIBER_INFO *subscriber_info);

/*****************************************************************************
 *  Function Name : MDM_CLIENT_Common_GetSubscriberIdentity
 *****************************************************************************/
 /*!
 *  \brief             This function is to get the subscriber id/card id
 *                     based on the MDM_SUBSCRIBER_TYPE.
 *         
 *  \param[in]         none
 *
 *  \return            subscriber_id or card_id
 *  *         
 *****************************************************************************/
uint32_t MDM_CLIENT_Common_GetSubscriberIdentity(void);

/*****************************************************************************
 *  Function Name : MDM_CLIENT_Common_SetSubscriberType
 *****************************************************************************/
 /*!
 *  \brief             This function is to get the subscriber type
 *                     which is defined in mdm.cfg.
 *         
 *  \param[in]         none
 *
 *  \return            none
 *  *         
 *****************************************************************************/
void MDM_CLIENT_Common_SetSubscriberType(ULONG subscriber_type);

/*****************************************************************************
 *  Function Name : MDM_CLIENT_Common_Set_DeletionInProgressState
 *****************************************************************************/
 /*!
 *  \brief             Set bootup deletion progress state
 *
 *  \param[in]         progress_state True/false
 *
 *  \return            none
 *
 *****************************************************************************/
void MDM_CLIENT_Common_Set_DeletionInProgressState(bool progress_state);

/*****************************************************************************
 *  Function Name : MDM_CLIENT_Common_Get_DeletionInProgressState
 *****************************************************************************/
 /*!
 *  \brief             Get bootup deletion progress state
 *
 *  \param[in]         none
 *
 *  \return            bool true/false
 *
 *****************************************************************************/
bool MDM_CLIENT_Common_Get_DeletionInProgressState(void);

/*****************************************************************************
 *  Function Name : MDM_CLIENT_Common_DeleteDirectory
 *****************************************************************************/
 /*!
 *  \brief             Validate the availability of a directory under sam client
 *                     recursively delete all contents of a directory
 *
 *  \param[in]         payload  Contains validation and deletion dir info
 *
 *  \return            none
 *
 *****************************************************************************/
void MDM_CLIENT_Common_DeleteDirectory(void *payload);

/*****************************************************************************
 *  Function Name : MDM_CLIENT_Common_AddStorageClient
 *****************************************************************************/
 /*!
 *  \brief             Register a new client with storage component
 *
 *  \param[in]         storage_type  
 *
 *  \return            mdm_status Success/Failure status
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CLIENT_Common_AddStorageClient(uint8_t storage_type);

/*****************************************************************************
 *  Function Name : MDM_CLIENT_Common_RemoveStorageClient
 *****************************************************************************/
 /*!
 *  \brief             De-registers the specified client
 *
 *  \param[in]         none
 *
 *  \return            none
 *
 *****************************************************************************/
void MDM_CLIENT_Common_RemoveStorageClient(void);

#endif /* __INC_MDM_CLIENT_INTERFACE__ */

