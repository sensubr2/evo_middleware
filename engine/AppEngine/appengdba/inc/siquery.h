/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  DataProviderEngine                                  *
*  Task/Module Name    :  SI Service Module                                   *
*  File Name           :  siquery.h                                           *
*  Author              :   Mitritius										  *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Header file includes structure and Prototype of SI db functions   *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.00  $$Author:   Mitritius  $$Date:   May 09 2012 10:45:02  $ *
*                                                                             *
******************************************************************************/
#ifndef _SI_QUERY_H_
#define _SI_QUERY_H_

#define SI_QUERY_MAX_BOUQUET_IN_TS                      (20)
#define SI_QUERY_MAX_SERVICE_NAME_LENGTH                (40+1)
#define SI_QUERY_MAX_SERVICE_PROVIDER_NAME_LENGTH       (40+1)
#define SI_QUERY_MAX_NETWORK_NAME_LENGTH                (255)

typedef struct _SI_NETWORK
{
    int     nwId;
    char    nwName[SI_QUERY_MAX_NETWORK_NAME_LENGTH];
} SI_NETWORK;


typedef struct _SI_NETWORK_DETAILS
{
    int         nwCount;
    SI_NETWORK *networks;
} SI_NETWORK_DETAILS;


typedef struct _SI_TS_PARAMS
{
    USHORT networkID;
    USHORT transport_stream_id;
    USHORT original_network_id;
    USHORT bouquetID[SI_QUERY_MAX_BOUQUET_IN_TS];
    USHORT bouquetCount;
} SI_TS_PARAMS;


typedef struct _SI_TS_DETAILS
{
    USHORT          tsCount;
    SI_TS_PARAMS    *tsParams;
} SI_TS_DETAILS;


typedef struct _SI_SERVICE_PARAMS
{
    USHORT network_id;
    USHORT original_network_id;
    USHORT transport_stream_id;
    USHORT service_id;
    USHORT logical_channel_number;
    USHORT pcr_pid;
    USHORT service_type;
    UBYTE eit_present_following_flag;
    UBYTE eit_schedule_flag;
    UBYTE free_ca_mode;
    UBYTE service_name[SI_QUERY_MAX_SERVICE_NAME_LENGTH];
    UBYTE service_provider_name[SI_QUERY_MAX_SERVICE_PROVIDER_NAME_LENGTH];
} SI_SERVICE_PARAMS;


typedef struct _SI_SERVICE_DETAILS
{
    USHORT              serviceCount;
    SI_SERVICE_PARAMS   *serviceParams;
} SI_SERVICE_DETAILS;

typedef STATUS (*SIQUERY_ClBk)(void *arg, void *payload);

/*******************************************************************************
 *
 *  Function Name : SIQUERY_RetriveTransportStream
 *  Description   : Method for retrieve TS details.
 *
 *  Parameters    : OUT:    SI_TS_DETAILS *tsDetails
 *  Changes       :
 *  Returns       : OK On success. NOT_OK on Failure.
 *
 ******************************************************************************/
STATUS SIQUERY_RetriveTransportStream(SI_TS_DETAILS *tsDetails);

/*******************************************************************************
 *
 *  Function Name : SIQUERY_RetriveServiceList
 *  Description   : Method for retrieve service list.
 *
 *  Parameters    : IN:     SHORT tsID
 *                          SHORT onID
 *                          SHORT servID
 *
 *                  OUT:    SI_SERVICE_DETAILS *serviceDetails
 *  Changes       :
 *  Returns       : OK On success. NOT_OK on Failure.
 *
 ******************************************************************************/
STATUS SIQUERY_RetriveServiceList(SHORT tsID,
                                  SHORT onID,
                                  SHORT servID,
                                  SI_SERVICE_DETAILS *serviceDetails);

/*******************************************************************************
 *
 *  Function Name : SIQUERY_GetTransportStreamCount
 *  Description   : Method for retrieve TS count.
 *
 *  Parameters    : OUT:    USHORT tsCount
 *  Changes       :
 *  Returns       : OK On success. NOT_OK on Failure.
 *
 ******************************************************************************/
STATUS SIQUERY_GetTransportStreamCount(USHORT *tsCount);

/*******************************************************************************
 *
 *  Function Name : SIQUERY_GetServiceCount
 *  Description   : Method for retrieve service count.
 *
 *  Parameters    : IN:     SHORT tsID
 *                          SHORT onID
 *
 *                  OUT:    USHORT *serviceCount
 *  Changes       :
 *  Returns       : OK On success. NOT_OK on Failure.
 *
 ******************************************************************************/
STATUS SIQUERY_GetServiceCount(SHORT tsID,
                               SHORT onID,
                               USHORT *serviceCount);

/*******************************************************************************
 *
 *  Function Name : SIQUERY_RetrieveAllNetworkIDs
 *  Description   : Method for retrieve all n/w id.
 *
 *  Parameters    : IN:     void* arg
 *                          SIQUERY_ClBk si_query_clbk
 *
 *  Changes       :
 *  Returns       : OK On success. NULL on Failure.
 *
 ******************************************************************************/
int SIQUERY_RetrieveAllNetworkIDs(void *arg, SIQUERY_ClBk si_query_clbk);

/*******************************************************************************
 *
 *  Function Name : SIQUERY_RetrieveNetworkName
 *  Description   : Method for retrieve n/w name.
 *
 *  Parameters    : IN:     USHORT network_id
 *                          USHORT size
 *
 *                  OUT:    UBYTE *network_name
 *  Changes       :
 *  Returns       : OK On success. NULL on Failure.
 *
 ******************************************************************************/
int SIQUERY_RetrieveNetworkName(USHORT network_id,
                                UBYTE *network_name,
                                USHORT size);

/*******************************************************************************
 *
 *  Function Name : SIQUERY_RetrieveProgramServiceByLogicNumber
 *  Description   : Method for retrieve program service.
 *
 *  Parameters    : IN:     USHORT network_id
 *                          USHORT logic_number
 *
 *                  OUT:    SI_SERVICE_PARAMS *service_params
 *  Changes       :
 *  Returns       : OK On success. NULL on Failure.
 *
 ******************************************************************************/
int SIQUERY_RetrieveProgramServiceByLogicNumber(USHORT network_id,
                                                USHORT logic_number,
                                                SI_SERVICE_PARAMS *service_params);

/*******************************************************************************
 *
 *  Function Name : SIQUERY_RetrieveNetworkIdByLocator
 *  Description   : Method for retrieve network id.
 *
 *  Parameters    : IN:     USHORT original_network_id
 *                          USHORT transport_stream_id
 *                          USHORT service_id
 *
 *                  OUT:    USHORT *network_id
 *  Changes       :
 *  Returns       : OK On success. NULL on Failure.
 *
 ******************************************************************************/
int SIQUERY_RetrieveNetworkIdByLocator(USHORT original_network_id,
                                       USHORT transport_stream_id,
                                       USHORT service_id,
                                       USHORT *network_id);

/*******************************************************************************
 *
 *  Function Name : SIQUERY_RetrieveProgramServiceByLocator
 *  Description   : Method for retrieve programe service.
 *
 *  Parameters    : IN: USHORT network_id
 *                      USHORT original_network_id
 *                      USHORT transport_stream_id
 *                      ULONG  service_id
 *                  OUT: SI_SERVICE_PARAMS *service_params
 *  Changes       :
 *  Returns       : OK On success. NULL on Failure.
 *
 ******************************************************************************/
int SIQUERY_RetrieveProgramServiceByLocator(USHORT network_id,
                                            USHORT original_network_id,
                                            USHORT transport_stream_id,
                                            USHORT service_id,
                                            SI_SERVICE_PARAMS *service_params);

/*******************************************************************************
 *
 *  Function Name : SIQUERY_RetrieveAllProgramServices
 *  Description   : Method for get program service details.
 *
 *  Parameters    : IN: void* arg
 *                      SIQUERY_ClBk si_query_clbk
 *  Changes       :
 *  Returns       : OK On success. NULL on Failure.
 *
 ******************************************************************************/
int SIQUERY_RetrieveAllProgramServices(void *arg, SIQUERY_ClBk si_query_clbk);

/*******************************************************************************
 *
 *  Function Name : SIQUERY_GetServiceHashKey
 *  Description   : Method for get service details.
 *
 *  Parameters    : IN: USHORT original_network_id
 *                      USHORT transport_stream_id
 *                      USHORT service_id
 *                      ULONG *service_hash_key
 *  Changes       :
 *  Returns       : OK On success. NULL on Failure.
 *
 ******************************************************************************/
int SIQUERY_GetServiceHashKey(USHORT original_network_id,
                              USHORT transport_stream_id,
                              USHORT service_id,
                              ULONG *service_hash_key);


/*******************************************************************************
 *
 *  Function Name : SIQUERY_GetServiceIndexAndVersionNo
 *  Description   : Method for get service index and version no.
 *
 *  Parameters    : IN: ULONG service_hash_Key
 *                      USHORT sub_table
 *                      USHORT *service_ref_index
 *                      USHORT *version_no
 *  Changes       :
 *  Returns       : OK On success. NULL on Failure.
 *
 ******************************************************************************/
int SIQUERY_GetServiceIndexAndVersionNo(ULONG service_hash_Key,
                                        USHORT sub_table,
                                        USHORT *service_ref_index,
                                        USHORT *version_no);

/*******************************************************************************
 *
 *  Function Name : SI_QUERY_RetriveNetworkCount
 *  Description   : Method for retrieve n/w count
 *
 *  Parameters    : OUT: int *nwCount
 *
 *  Changes       :
 *  Returns       : OK On success. NOT_OK on Failure.
 *
 ******************************************************************************/
STATUS SIQUERY_RetriveNetworkCount(int *nwCount);

/*******************************************************************************
 *
 *  Function Name : SIQUERY_RetriveNetwork
 *  Description   : Method for retrieve n/w details
 *
 *  Parameters    : OUT: SI_NETWORK_DETAILS *nwDetails
 *
 *  Changes       :
 *  Returns       : OK On success. NOT_OK on Failure.
 *
 ******************************************************************************/
STATUS SIQUERY_RetriveNetwork(SI_NETWORK_DETAILS *nwDetails);

/*******************************************************************************
 *
 *  Function Name : SIQUERY_GetSerivceHashKeyAndVersionNoFromSubTable
 *  Description   : Method for get version no.
 *
 *  Parameters    : IN: USHORT service_index
 *                      UBYTE sub_table
 *                      ULONG *service_hash_key
 *                      UBYTE *version_no
 *  Changes       :
 *  Returns       : None.
 *
 ******************************************************************************/
void SIQUERY_GetSerivceHashKeyAndVersionNoFromSubTable(USHORT service_index,
                                                       UBYTE sub_table,
                                                       ULONG *service_hash_key,
                                                       UBYTE *version_no);

/*******************************************************************************
 *
 *  Function Name : SIQUERY_RetrieveIDsFromServiceHashKey
 *  Description   : Method for retrieve id from service
 *
 *  Parameters    : IN: ULONG serviceHashKey
 *                      ULONG service_id
 *                      ULONG *transport_stream_id
 *                      ULONG *original_network_id
 *  Changes       :
 *  Returns       : OK On success. NULL on Failure.
 *
 ******************************************************************************/
ULONG SIQUERY_RetrieveIDsFromServiceHashKey(ULONG serviceHashKey,
                                            ULONG *service_id,
                                            ULONG *transport_stream_id,
                                            ULONG *original_network_id);
#endif /* _SI_QUERY_H_ */

