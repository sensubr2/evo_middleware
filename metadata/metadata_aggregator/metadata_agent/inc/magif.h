/*
   Copyright (c) NDS Limited Now part of Cisco: 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */


#ifndef MAGIF_H
#define MAGIF_H

#include "magtype.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "data_util_api.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAG_MAX_UDN_LEN    (256)

typedef struct _MAG_MONITOR_SERVER_INFO
{
    MAG_UBYTE udn[MAG_MAX_UDN_LEN];
} MAG_MONITOR_SERVER_INFO;

typedef struct mag_server_list_pld
{
    MAG_USHORT server_count;
    MAG_MONITOR_SERVER_INFO *server_list;
}MAG_SERVER_LIST_PLD;

typedef enum mag_content_source
{
    MAG_CONTENT_SOURCE_UNDEF,
    MAG_CONTENT_SOURCE_LOCAL,
    MAG_CONTENT_SOURCE_MRDVR
} MAG_CONTENT_SOURCE;

typedef enum mag_aggregate_type
{
    MAG_AGGREGATE_TYPE_UNDEF,
    MAG_AGGREGATE_TYPE_INSERT,
    MAG_AGGREGATE_TYPE_DELETE
} MAG_AGGREGATE_TYPE;

typedef enum mag_aggregate_status
{
    MAG_AGGREGATE_STATUS_UNDEF,
    MAG_AGGREGATE_STATUS_SUCCESS,
    MAG_AGGREGATE_STATUS_FAILED
} MAG_AGGREGATE_STATUS;

typedef union _mag_data_
{
    MAG_UBYTE               char_value;
    MAG_ULONG               ulong_value;
    MAG_BOOL                bool_value;
    MAG_STRING_DATA         string;
    SYSTEMLOCATOR_Handle    sys_locator;
    SYSTEMTIME_TIMEDATE     sys_datetime;
}MAG_DATA;

/* DB Filter Params */
typedef struct _mag_property_info_
{
   DATA_PROPERTY_ID property_id;
   MAG_DATA property_value;
}MAG_PROPERTY_INFO;

typedef struct mag_aggregate_info MAG_AGGREGATE_INFO;

/** @brief Callback to notify that update of the object is complete
 *  @param [in] self - update info instance passed in MA_DB_Update_Item() API.
 *  @retval None
 *
 */
typedef void (*AGGREGATION_COMPLETED_CB)(MAG_AGGREGATE_INFO *aggregate_info,
                                         MAG_AGGREGATE_STATUS aggregation_status);

struct mag_aggregate_info
{
    MAG_AGGREGATE_TYPE aggregate_type; /* Insert or Delete */
    MAG_CONTENT_SOURCE source;  /* source to search for the info */

    MAG_ULONG num_of_property;
    MAG_PROPERTY_INFO *property; /* Property params */

    AGGREGATION_COMPLETED_CB aggregation_complete_cb;
};

typedef struct mag_aggregate_info_pld
{
    MAG_AGGREGATE_INFO   aggregate_info;
}MAG_AGGREGATE_INFO_PLD;

/*===========================================================================*/
/* Media Aggregator API's */
/*===========================================================================*/

MAG_STATUS MAG_Init (void);


/******************************************************************************
 *  Function Name : MAG_SetServerListToMonitor
 *****************************************************************************/
 /*!
 *  \brief            Updates the device/server list for aggregation. Caller is
 *                    expected to give the complete list
 *
 *  \param[in]        server_list_to_monitor - list of the servers
 *                    server_count - number of servers in the list
 *
 *  \param[out]       None
 *
 *  \return           MAG_STATUS_OK on success
 *                    MAG_STATUS_ERR on failure
 *****************************************************************************/
MAG_STATUS MAG_SetServerListToMonitor(MAG_MONITOR_SERVER_INFO *server_list_to_monitor,
                                      MAG_USHORT server_count);

/* Summary: Aggregation of specified item (property passed) into the DB.

    1. When aggregate_type is MAG_AGGREGATE_TYPE_INSERT, Using the souce,
        plugin (upnp/pcdb) will be selected.

        Note: Currently only upnp source (MAG_CONTENT_SOURCE_MRDVR) supported.
        (a) Navigator search will be triggered with the property passed.
        (b) On Search success (NAV_SEARCH_OK), item will be populated into the DB via MA_DB_Write()

        Properties required: DATA_UTIL_PROPERTY_UDN and DATA_UTIL_PROPERTY_LOCATOR_EVENT

    2. When aggregate_type is MAG_AGGREGATE_TYPE_DELETE, the entries matches with the
        property passed will be deleted by MA_DB_Delete()

        Properties required: DATA_UTIL_PROPERTY_UDN and DATA_UTIL_PROPERTY_OBJECT_ID

   Precondition: MAG initialized.
   Postcondition: DB gets populated and aggregation_complete_cb called on completion.
   Arguments: Pointer to the structure MAG_AGGREGATE_INFO with below parameters
        aggregate_type : IN : Insert or Delete from the db
        source: IN : decided which aggregator plugin used for fetching the info.
        num_of_property: IN : No of property present in the request.
        property: IN : Pointer to the list of property ID of size num_of_property
        aggregation_complete_cb : IN : Callback to be notified after update completed.
   Return Value:
    MAG_STATUS_OK - if success
    Others - if failed
*/
MAG_STATUS MAG_AggregateItem(MAG_AGGREGATE_INFO *aggregate_info);

#ifdef __cplusplus
};
#endif
#endif

