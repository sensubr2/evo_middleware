/*******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file sdbm_skdb.h
 *  \brief this module is resposible for Skipped Channels.
 *
 *  \author Basavaraj Natikar
 *
 *  $$Author: Basavaraj Natikar  $
 */

#ifndef _SDBMSKCHDB_H_
#define _SDBMSKCHDB_H_

/*****************************************************************************
*
* Function Name :   SDBMSKCHDB_RefreshListOnFtaUpdate
* Description   :   Refresh Skipped service List On Fta Update
*
* Parameters    :   SDBM_CLIENT_HANDLE handle
*                   SKIPPED_CHANNEL *skipped_list
*                   BOOLEAN *is_refreshed
*
* Returns       :    STATUS - if not OK, Error in handling Refresh skipped List On Fta Update
*
*****************************************************************************/

STATUS SDBMSKCHDB_RefreshListOnFtaUpdate (SDBM_CLIENT_HANDLE handle,
    SKIPPED_CHANNEL *skipped_list, BOOLEAN *is_refreshed);

/*****************************************************************************
*
* Function Name :   SDBMSKCHDB_RefreshOnFtaUpdate
* Description   :   Refresh Skipped service On Fta Update
*
* Parameters    :   SDBM_CLIENT_HANDLE handle
*
*
* Returns       :    STATUS - if not OK, Error in handling Refresh skipped service On Fta Update
*
*****************************************************************************/
STATUS SDBMSKCHDB_RefreshOnFtaUpdate (SDBM_CLIENT_HANDLE handle);

/*****************************************************************************
*
* Function Name :   SDBMSKCHDB_IsSkippedChannel
* Description   :   Function to check if service is skipped service
*
* Parameters    :   SDBM_CLIENT_HANDLE handle
*                   USHORT pseudo_ch
*                   USHORT user_id
*
*
* Returns       :    STATUS - if not OK, Error in checking Is Skipped Channel
*
*****************************************************************************/
BOOLEAN SDBMSKCHDB_IsSkippedChannel (SDBM_CLIENT_HANDLE handle, USHORT pseudo_ch, USHORT user_id);

/*****************************************************************************
*
* Function Name :   SDBMSKCHDB_RefreshOnBatUpdate
* Description   :   Function to refresh skipped list on BAT update
*
* Parameters    :   SDBM_CLIENT_HANDLE handle
*
*
*
* Returns       :    STATUS - if not OK, Error in Refresh skipped shannel On Bat Update
*
*****************************************************************************/
STATUS SDBMSKCHDB_RefreshOnBatUpdate (SDBM_CLIENT_HANDLE handle);

/*****************************************************************************
*
* Function Name :   SDBMSKCHDB_GetServiceList
* Description   :   Function to get skipped list 
*
* Parameters    :   SDBM_CLIENT_HANDLE handle
*                   SKCH_SERVICE *skch_service_array
*                   USHORT user_id
*                   EPG_SERVICE_LIST_TYPE filter
*                   USHORT size
*
*
*
* Returns       :    STATUS - if not OK, Error in Refresh skipped shannel On Bat Update
*
*****************************************************************************/
STATUS SDBMSKCHDB_GetServiceList (SDBM_CLIENT_HANDLE handle, SKCH_SERVICE *skch_service_array,
    USHORT user_id, EPG_SERVICE_LIST_TYPE filter, USHORT size);

/*! \brief Stores the list of services to the skipped database.
 *  \param[in] handle of the client
 *  \param[in] service_list Service list of type SKIPPED_CHANNEL
 *  of size EPGE_NV_MAX_SKIPPED_SERVICES respectively.
 *  \return OK/ERROR.
 */
STATUS SDBMSKCHDB_CommitList (SDBM_CLIENT_HANDLE handle,
    SKIPPED_CHANNEL *skipped_list);

/*! \brief Retrieves the list of services from the skipped database.
 *  \param[out] service_list Service list of type SKIPPED_CHANNEL
 *  of size EPGE_NV_MAX_SKIPPED_SERVICES respectively.
 *  \return OK/ERROR.
 */
STATUS SDBMSKCHDB_RetrieveList (SKIPPED_CHANNEL *skipped_list);


#endif /* _SDBMSKCHDB_H_ */

