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
*  Project Name        :  SARFTEngine                                         *
*  Task/Module Name    :  DataProviderEngine                                  *
*  File Name           :  siquery.c                                           *
*  Author              :  Mitritius                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Retrive Service and TS info from SI Database        *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.00  $$Author:   Mitritius  $$Date:   May 08 2012 19:45:02  $ *
*                                                                             *
******************************************************************************/
#include "type.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "apitype.h"
#include "xtv1_037.h"
#include "sqlite3.h"

#include "sidbaccess.h"
#include "siquery.h"
#include "apputil.h"

#if (defined _DEBUG  || defined WIN32)
#define SI_QUERY_DBG(params)
#define SI_QUERY_ERROR_DBG(params)
#else
#define SI_QUERY_DBG(params)
#define SI_QUERY_ERROR_DBG(params)
#endif

#define SI_QUERY_MAX_LENGTH 1024

/********** Static Function Declarations *********************/
static int GetNetworkDetailsClbk(void *info,
                                 int argc,
                                 char **argv,
                                 char **azColName);

static int GetTSandONIDlistClbk(void *info,
                                int argc,
                                char **argv,
                                char **azColName);

static int GetSIServicelistClbk(void *info,
                                int argc,
                                char **argv,
                                char **azColName);

static int GetCountClbk(void *info,
                        int argc,
                        char **argv,
                        char **azColName);

/****************************Golbal functions**********************************/
STATUS SIQUERY_RetriveTransportStream(SI_TS_DETAILS *tsDetails)
{
    STATUS status   = ERROR;
    char *zErrMsg   = 0;
    char query_buffer[SI_QUERY_MAX_LENGTH] = {0};

    SI_QUERY_DBG(("SI_QUERY_retriveTransportStream"));

    sprintf(query_buffer,"Select DISTINCT NetworkID, Network_TS.TransportStreamID, Network_TS.OriginalNetworkID, BouquetID \
        from Network_TS left join Bouquet_TS_Service on Network_TS.OriginalNetworkID=Bouquet_TS_Service.OriginalNetworkID \
        and Network_TS.TransportStreamID=Bouquet_TS_Service.TransportStreamID order by Network_TS_HashKey;");

    status = sqlite3_exec(SIDBACCESS_GetSIDBHandle(), query_buffer, GetTSandONIDlistClbk, tsDetails, &zErrMsg);

    if (status == SQLITE_OK)
    {
        status = OK;
    }
    else
    {
        SI_QUERY_ERROR_DBG(("SQL Error on retrieving the TrasportStream Params ERROR:%s\n",zErrMsg));
    }

    return status;
}

STATUS SIQUERY_RetriveServiceList(SHORT tsID,
                                  SHORT onID,
                                  SHORT servID,
                                  SI_SERVICE_DETAILS *serviceDetails)
{
    STATUS  status = ERROR;
    char *zErrMsg=0;
    char query_buffer[SI_QUERY_MAX_LENGTH];

    if (servID == -1)
    {
        sprintf(query_buffer,"SELECT Service.OriginalNetworkID, Service.TransportStreamID, \
        Service.ServiceID, ServiceType, EITPresentFollowingFlag, EITScheduleFlag, FreeCAMode, ServiceName, ServiceProviderName, \
        LogicalChannelNumber, NetworkID FROM Service Left join Bouquet_TS_Service on Service.OriginalNetworkID=Bouquet_TS_Service.OriginalNetworkID \
        AND Service.TransportStreamID=Bouquet_TS_Service.TransportStreamID  \
        AND Service.ServiceID=Bouquet_TS_Service.ServiceID inner join Network_TS on Service.OriginalNetworkID=Network_TS.OriginalNetworkID \
        AND Service.TransportStreamID=Network_TS.TransportStreamID  \
        WHERE Service.TransportStreamID=%d AND Service.OriginalNetworkID=%d ORDER BY LogicalChannelNumber ASC;", tsID, onID);
    }
    else
    {
        sprintf(query_buffer,"SELECT Service.OriginalNetworkID, Service.TransportStreamID, \
        Service.ServiceID, ServiceType, EITPresentFollowingFlag, EITScheduleFlag, FreeCAMode, ServiceName, ServiceProviderName, \
        LogicalChannelNumber, NetworkID FROM Service Left join Bouquet_TS_Service on Service.OriginalNetworkID=Bouquet_TS_Service.OriginalNetworkID \
        AND Service.TransportStreamID=Bouquet_TS_Service.TransportStreamID  \
        AND Service.ServiceID=Bouquet_TS_Service.ServiceID inner join Network_TS on Service.OriginalNetworkID=Network_TS.OriginalNetworkID  \
        AND Service.TransportStreamID=Network_TS.TransportStreamID  \
        WHERE Service.TransportStreamID=%d AND Service.OriginalNetworkID=%d AND Service.ServiceID=%d;", tsID, onID, servID);
    }

    status = sqlite3_exec(SIDBACCESS_GetSIDBHandle(), query_buffer, GetSIServicelistClbk, serviceDetails, &zErrMsg);

    if (status == SQLITE_OK)
    {
        status = OK;
    }
    else
    {
        SI_QUERY_ERROR_DBG(("SQL Error on retriving the Service Params ERROR:%s ",zErrMsg));
    }
    return status;
}

STATUS SIQUERY_GetTransportStreamCount(USHORT *tsCount)
{

    STATUS status = ERROR;
    char *zErrMsg=0;
    char query_buffer[SI_QUERY_MAX_LENGTH];

    sprintf(query_buffer,"select count(*) from Network_TS;");

    status = sqlite3_exec(SIDBACCESS_GetSIDBHandle(), query_buffer, GetCountClbk, tsCount, &zErrMsg);

    if (status == SQLITE_OK)
    {
        status = OK;
    }
    else
    {
        SI_QUERY_ERROR_DBG(("SQL Error on retrieving the TS count ERROR:%s",zErrMsg));
    }

    SI_QUERY_DBG(("SI_QUERY_GetTransportStreamCount: TransportStream Count = %d ", *tsCount));

    return status;
}

STATUS SIQUERY_GetServiceCount(SHORT tsID,
                                SHORT onID,
                                USHORT *serviceCount)
{
    STATUS status = ERROR;
    char *zErrMsg=0;
    char query_buffer[SI_QUERY_MAX_LENGTH];

    if((tsID == -1) && (onID == -1))
    {
        sprintf(query_buffer,"select count(*) from Service");
    }
    else
    {
        sprintf(query_buffer,"select count(*) from Service where TransportStreamID=%d and OriginalNetworkID=%d;", tsID, onID);
    }

    status = sqlite3_exec(SIDBACCESS_GetSIDBHandle(), query_buffer, GetCountClbk, serviceCount, &zErrMsg);

    if(status == SQLITE_OK)
    {
        status = OK;
    }
    else
    {
        SI_QUERY_ERROR_DBG(("SQL Error on retriving the Service count ERROR:%s",zErrMsg));
    }

    SI_QUERY_DBG(("SI_QUERY_GetServiceCount: Service Count = %d ", *serviceCount));

    return status;
}

int SIQUERY_RetrieveAllNetworkIDs(void *arg,
                                   SIQUERY_ClBk si_query_clbk)
{
    int rc = SQLITE_ERROR;
    USHORT network_id = 0;
    char *sql = NULL;
    sqlite3_stmt *stmt = NULL;
    STATUS status = ERROR;

    sql = "SELECT NetworkID FROM Network";
    sqlite3_prepare_v2(SIDBACCESS_GetSIDBHandle(), sql, strlen(sql), &stmt, NULL);
    rc = sqlite3_step(stmt);
    while(rc == SQLITE_ROW)
    {
        network_id = (USHORT)sqlite3_column_int(stmt, 0);
        SI_QUERY_DBG(("SI_QUERY_RetrieveAllNetworkIDs: network_id = %d ", network_id));
        status = si_query_clbk(arg, (void *)&network_id);
        if (status != OK)
        {
            break;
        }
        rc = sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);

    return (status == OK)? SQLITE_OK : SQLITE_ERROR;
}

int SIQUERY_RetrieveNetworkName(USHORT network_id,
                                 UBYTE *network_name,
                                 USHORT size)
{
    int rc = SQLITE_ERROR;
    UBYTE *name = NULL;
    char *sql = NULL;
    sqlite3_stmt *stmt = NULL;

    if (network_name != NULL)
    {
        sql = "SELECT NetworkName FROM Network WHERE NetworkID=:networkID";
        sqlite3_prepare_v2(SIDBACCESS_GetSIDBHandle(), sql, strlen(sql), &stmt, NULL);
        sqlite3_bind_int(stmt, sqlite3_bind_parameter_index(stmt, ":networkID"), network_id);
        rc = sqlite3_step(stmt);
        if (rc == SQLITE_ROW)
        {
            name = (unsigned char *)sqlite3_column_text(stmt, 0);
            APPUTIL_DvbStrnCpy(network_name, name, size);
            rc = SQLITE_OK;
        }
        else
        {
            rc = SQLITE_ERROR;
        }
        sqlite3_finalize(stmt);
    }

    SI_QUERY_DBG(("SI_QUERY_RetrieveNetworkName: rc = %d ", rc));

    return rc;
}

int SIQUERY_RetrieveProgramServiceByLogicNumber(USHORT network_id,
                                                 USHORT logic_number,
                                                 SI_SERVICE_PARAMS *service_params)
{
    int rc = SQLITE_ERROR;
    char *sql = NULL;
    sqlite3_stmt *stmt = NULL;

    SI_QUERY_DBG(("SI_QUERY_RetrieveProgramServiceByLogicNumber: called for lcn = %d ", logic_number));
    if (service_params != NULL)
    {
        sql = "SELECT Service.FreeCAMode, Service.ServiceName, Service.OriginalNetworkID, Service.TransportStreamID, Service.ServiceID, Service.ServiceType \
                FROM Network_TS inner join Network_TS_Service on Network_TS.Network_TS_HashKey=Network_TS_Service.Network_TS_HashKey \
                inner join Service on Network_TS_Service.ServiceHashKey=Service.ServiceHashKey \
                inner join Bouquet_TS_Service on Service.OriginalNetworkID=Bouquet_TS_Service.OriginalNetworkID \
                AND Service.TransportStreamID=Bouquet_TS_Service.TransportStreamID  \
                AND Service.ServiceID=Bouquet_TS_Service.ServiceID \
                WHERE Network_TS.NetworkID=:networkId AND Bouquet_TS_Service.LogicalChannelNumber=:logicNumber";
        sqlite3_prepare_v2(SIDBACCESS_GetSIDBHandle(), sql, strlen(sql), &stmt, NULL);
        sqlite3_bind_int( stmt,sqlite3_bind_parameter_index(stmt, ":networkId"), network_id);
        sqlite3_bind_int( stmt,sqlite3_bind_parameter_index(stmt, ":logicNumber"), logic_number);
        rc = sqlite3_step(stmt);
        if (rc == SQLITE_ROW)
        {
            service_params->free_ca_mode = (UBYTE)sqlite3_column_int(stmt, 0);
            SI_QUERY_DBG(("SI_QUERY_RetrieveProgramServiceByLogicNumber: service_params->free_ca_mode = %d ",
                service_params->free_ca_mode));

            APPUTIL_DvbStrnCpy(service_params->service_name, sqlite3_column_text(stmt, 1), SI_QUERY_MAX_SERVICE_NAME_LENGTH);

            service_params->original_network_id = (USHORT)sqlite3_column_int(stmt, 2);
            SI_QUERY_DBG(("SI_QUERY_RetrieveProgramServiceByLogicNumber: service_params->original_network_id = %d ",
                service_params->original_network_id));

            service_params->transport_stream_id = (USHORT)sqlite3_column_int(stmt, 3);
            SI_QUERY_DBG(("SI_QUERY_RetrieveProgramServiceByLogicNumber: service_params->transport_stream_id = %d ",
                service_params->transport_stream_id));

            service_params->service_id = (USHORT)sqlite3_column_int(stmt, 4);
            SI_QUERY_DBG(("SI_QUERY_RetrieveProgramServiceByLogicNumber: service_params->service_id = %d ",
                service_params->service_id));

            service_params->service_type = (USHORT)sqlite3_column_int(stmt, 5);
            SI_QUERY_DBG(("SI_QUERY_RetrieveProgramServiceByLogicNumber: service_params->service_type = %d ",
                service_params->service_type));

            rc = SQLITE_OK;
        }
        else
        {
            rc = SQLITE_ERROR;
        }
        sqlite3_finalize(stmt);
    }

    SI_QUERY_DBG(("SI_QUERY_RetrieveProgramServiceByLogicNumber: rc = %d ", rc));

    return rc;
}

int SIQUERY_RetrieveNetworkIdByLocator(USHORT original_network_id,
                                        USHORT transport_stream_id,
                                        USHORT service_id,
                                        USHORT *network_id)
{
    int rc = SQLITE_ERROR;
    char *sql = NULL;
    sqlite3_stmt *stmt = NULL;

    SI_QUERY_DBG(("SI_QUERY_RetrieveNetworkIdByLocator: input %d %d %d",original_network_id, transport_stream_id, service_id ));

    if (network_id != NULL)
    {
        sql = "SELECT NetworkID \
            FROM Network_TS inner join Network_TS_Service on Network_TS.Network_TS_HashKey=Network_TS_Service.Network_TS_HashKey \
            WHERE TransportStreamID=:transportstreamId AND OriginalNetworkID=:originalnetworkId  \
            AND Network_TS_Service.ServiceID=:serviceId";
        rc = sqlite3_prepare_v2(SIDBACCESS_GetSIDBHandle(), sql, strlen(sql), &stmt, NULL);

        rc |= sqlite3_bind_int( stmt,sqlite3_bind_parameter_index(stmt, ":transportstreamId"), transport_stream_id);
        rc |= sqlite3_bind_int( stmt,sqlite3_bind_parameter_index(stmt, ":originalnetworkId"), original_network_id);
        rc |= sqlite3_bind_int( stmt,sqlite3_bind_parameter_index(stmt, ":serviceId"), service_id);
        rc |= sqlite3_step(stmt);
        if (rc == SQLITE_ROW)
        {
            *network_id = (ULONG) sqlite3_column_int(stmt, 0);
            rc = SQLITE_OK;
        }
        else
        {
            rc = SQLITE_ERROR;
        }
        sqlite3_finalize(stmt);
        SI_QUERY_DBG(("SI_QUERY_RetrieveNetworkIdByLocator: network_id = %u", *network_id));
    }
    SI_QUERY_DBG(("SI_QUERY_RetrieveNetworkIdByLocator: End return status = %d", rc));

    return rc;
}

int SIQUERY_RetrieveProgramServiceByLocator(USHORT network_id,
                                             USHORT original_network_id,
                                             USHORT transport_stream_id,
                                             USHORT service_id,
                                             SI_SERVICE_PARAMS *service_params)
{
    int rc = SQLITE_ERROR;
    char sql[SI_QUERY_MAX_LENGTH] = {0};
    sqlite3_stmt *stmt = NULL;

    if (service_params != NULL)
    {
        SI_QUERY_DBG(("SI_QUERY_RetrieveProgramServiceByLocator: called for Service %d %d %d ", original_network_id, transport_stream_id, service_id));

        sprintf(sql, "SELECT LogicalChannelNumber, Service.ServiceName, Service.FreeCAMode, Service.ServiceType \
                     FROM Network_TS inner join Network_TS_Service on Network_TS.Network_TS_HashKey=Network_TS_Service.Network_TS_HashKey \
                     inner join Service on Network_TS_Service.ServiceHashKey=Service.ServiceHashKey \
                     Left join Bouquet_TS_Service on Service.OriginalNetworkID=Bouquet_TS_Service.OriginalNetworkID \
                     AND Service.TransportStreamID=Bouquet_TS_Service.TransportStreamID \
                     AND Service.ServiceID=Bouquet_TS_Service.ServiceID \
                     WHERE Network_TS.NetworkID=%d AND Service.TransportStreamID=%d AND Service.OriginalNetworkID=%d AND Service.ServiceID=%d;",
                     network_id, transport_stream_id, original_network_id, service_id);

        SI_QUERY_DBG(("SI_QUERY_RetrieveProgramServiceByLocator: sql string = %s ", sql));

        rc = sqlite3_prepare_v2(SIDBACCESS_GetSIDBHandle(), sql, strlen(sql), &stmt, NULL);
        SI_QUERY_DBG(("SI_QUERY_RetrieveProgramServiceByLocator: sqlite3_prepare return status = %d ", rc));

        rc |= sqlite3_step(stmt);
        SI_QUERY_DBG(("SI_QUERY_RetrieveProgramServiceByLocator: return status = %d ", rc));

        if (rc == SQLITE_ROW)
        {
            SI_QUERY_DBG(("SI_QUERY_RetrieveProgramServiceByLocator: Matching SQLITE_ROW for given service"));

            service_params->logical_channel_number = (USHORT)sqlite3_column_int(stmt, 0);
            SI_QUERY_DBG(("SI_QUERY_RetrieveProgramServiceByLocator: service_params->logical_channel_number = %d ",
                service_params->logical_channel_number));

            APPUTIL_DvbStrnCpy(service_params->service_name, sqlite3_column_text(stmt, 1), SI_QUERY_MAX_SERVICE_NAME_LENGTH);

            service_params->free_ca_mode = (UBYTE)sqlite3_column_int(stmt, 2);
            SI_QUERY_DBG(("SI_QUERY_RetrieveProgramServiceByLocator: service_params->free_ca_mode = %d ",
                service_params->free_ca_mode));

            service_params->service_type = (USHORT)sqlite3_column_int(stmt, 3);
            SI_QUERY_DBG(("SI_QUERY_RetrieveProgramServiceByLocator: service_params->service_type = %d ",
                service_params->service_type));

            rc = SQLITE_OK;
        }
        else
        {
            rc = SQLITE_ERROR;
        }
        sqlite3_finalize(stmt);
    }
    SI_QUERY_DBG(("SI_QUERY_RetrieveProgramServiceByLocator: Exit Status = %d ", rc));

    return rc;
}

int SIQUERY_RetrieveAllProgramServices(void *arg,
                                        SIQUERY_ClBk si_query_clbk)
{
    int rc = SQLITE_ERROR;
    char *sql = NULL;
    SI_SERVICE_PARAMS service_params = {0};
    sqlite3_stmt *stmt = NULL;
    STATUS status = ERROR;

    sql = "SELECT LogicalChannelNumber, Service.ServiceName, Service.FreeCAMode, \
        Service.OriginalNetworkID, Service.TransportStreamID, Service.ServiceID, Service.ServiceType, Network_TS.NetworkID \
        FROM Network_TS inner join Network_TS_Service on Network_TS.Network_TS_HashKey=Network_TS_Service.Network_TS_HashKey \
        inner join Service on Network_TS_Service.ServiceHashKey=Service.ServiceHashKey \
        Left join Bouquet_TS_Service on Service.OriginalNetworkID=Bouquet_TS_Service.OriginalNetworkID  \
        AND Service.TransportStreamID=Bouquet_TS_Service.TransportStreamID  \
        AND Service.ServiceID=Bouquet_TS_Service.ServiceID ORDER BY LogicalChannelNumber ASC;";

    sqlite3_prepare_v2(SIDBACCESS_GetSIDBHandle(), sql, strlen(sql), &stmt, NULL);
    rc = sqlite3_step(stmt);
    while(rc == SQLITE_ROW)
    {
        service_params.logical_channel_number = (USHORT)sqlite3_column_int(stmt, 0);
        SI_QUERY_DBG(("SI_QUERY_RetrieveAllProgramServices: service_params.logical_channel_number = %d ",
            service_params.logical_channel_number));

        APPUTIL_DvbStrnCpy(service_params.service_name, sqlite3_column_text(stmt, 1), SI_QUERY_MAX_SERVICE_NAME_LENGTH);

        service_params.free_ca_mode = (UBYTE)sqlite3_column_int(stmt, 2);
        SI_QUERY_DBG(("SI_QUERY_RetrieveAllProgramServices: service_params.free_ca_mode = %d ",
            service_params.free_ca_mode));

        service_params.original_network_id = (USHORT)sqlite3_column_int(stmt, 3);
        SI_QUERY_DBG(("SI_QUERY_RetrieveAllProgramServices: service_params.original_network_id = %d ",
            service_params.original_network_id));

        service_params.transport_stream_id = (USHORT)sqlite3_column_int(stmt, 4);
        SI_QUERY_DBG(("SI_QUERY_RetrieveAllProgramServices: service_params.transport_stream_id = %d ",
            service_params.transport_stream_id));

        service_params.service_id = (USHORT)sqlite3_column_int(stmt, 5);
        SI_QUERY_DBG(("SI_QUERY_RetrieveAllProgramServices: service_params.service_id = %d ",
            service_params.service_id));

        service_params.service_type = (USHORT)sqlite3_column_int(stmt, 6);
        SI_QUERY_DBG(("SI_QUERY_RetrieveAllProgramServices: service_params.service_type = %d ",
            service_params.service_type));

        service_params.network_id = (USHORT)sqlite3_column_int(stmt, 7);
        SI_QUERY_DBG(("SI_QUERY_RetrieveAllProgramServices: service_params.network_id = %d ",
            service_params.network_id));

        status = si_query_clbk(arg, (void *)&service_params);
        if (status != OK)
        {
            break;
        }
        rc = sqlite3_step(stmt);
    }
    sqlite3_finalize(stmt);

    SI_QUERY_DBG(("SI_QUERY_RetrieveAllProgramServices: status = %d ", status));

    return (status == OK)? SQLITE_OK : SQLITE_ERROR;
}

int SIQUERY_GetServiceHashKey(USHORT original_network_id,
                               USHORT transport_stream_id,
                               USHORT service_id,
                               ULONG *service_hash_key)
{
    int rc = SQLITE_ERROR;
    char *sql = NULL;
    sqlite3_stmt *stmt = NULL;

    SI_QUERY_DBG(("SI_QUERY_GetServiceHashKey: input %d %d %d",original_network_id, transport_stream_id, service_id ));

    if (service_hash_key != NULL)
    {
        sql = "SELECT ServiceHashKey \
            FROM Network_TS inner join Network_TS_Service on Network_TS.Network_TS_HashKey=Network_TS_Service.Network_TS_HashKey \
            WHERE TransportStreamID=:transportstreamId AND OriginalNetworkID=:originalnetworkId  \
            AND Network_TS_Service.ServiceID=:serviceId";
        rc = sqlite3_prepare_v2(SIDBACCESS_GetSIDBHandle(), sql, strlen(sql), &stmt, NULL);

        rc |= sqlite3_bind_int( stmt,sqlite3_bind_parameter_index(stmt, ":transportstreamId"), transport_stream_id);
        rc |= sqlite3_bind_int( stmt,sqlite3_bind_parameter_index(stmt, ":originalnetworkId"), original_network_id);
        rc |= sqlite3_bind_int( stmt,sqlite3_bind_parameter_index(stmt, ":serviceId"), service_id);
        rc |= sqlite3_step(stmt);
        if (rc == SQLITE_ROW)
        {
            *service_hash_key = (ULONG) sqlite3_column_int(stmt, 0);
            rc = SQLITE_OK;
        }
        else
        {
            rc = SQLITE_ERROR;
        }
        sqlite3_finalize(stmt);
        SI_QUERY_DBG(("SI_QUERY_GetServiceHashKey: Output service_hash_key = %ld", *service_hash_key));
    }
    SI_QUERY_DBG(("SI_QUERY_GetServiceHashKey: End return status = %d", rc));

    return rc;
}

int SIQUERY_GetServiceIndexAndVersionNo(ULONG service_hash_Key,
                                         USHORT sub_table,
                                         USHORT *service_ref_index,
                                         USHORT *version_no)
{
    int rc = SQLITE_ERROR;
    char *sql = NULL;
    sqlite3_stmt *stmt = NULL;

    SI_QUERY_DBG(("SI_QUERY_GetServiceIndexAndVersionNo: called for service_hash_key = %ld", service_hash_Key));
    if ((service_ref_index != NULL) && (version_no != NULL))
    {
        sql = "SELECT ServIndex, StorageBit FROM ServiceIndex WHERE ServiceHashKey=:serviceHashKey AND SubTable=:subtable;";

        rc = sqlite3_prepare_v2(SIDBACCESS_GetSIDBHandle(), sql, strlen(sql), &stmt, NULL);
        rc |= sqlite3_bind_int(stmt,sqlite3_bind_parameter_index(stmt, ":serviceHashKey"), service_hash_Key);
        rc |= sqlite3_bind_int(stmt,sqlite3_bind_parameter_index(stmt, ":subtable"), sub_table);
        rc |= sqlite3_step(stmt);
        if (rc == SQLITE_ROW)
        {
            *service_ref_index = (USHORT)sqlite3_column_int(stmt, 0);
            *version_no = (USHORT)sqlite3_column_int(stmt, 1);
            rc = SQLITE_OK;
        }
        else
        {
            rc = SQLITE_ERROR;
        }
        sqlite3_finalize(stmt);
        SI_QUERY_DBG(("SI_QUERY_GetServiceIndexAndVersionNo: service_ref_index= %d, version_no= %d",
            *service_ref_index, *version_no));
    }

    return rc;
}

STATUS SIQUERY_RetriveNetwork(SI_NETWORK_DETAILS *nwDetails)
{
    STATUS status = ERROR;
    char *zErrMsg=0;
    char query_buffer[SI_QUERY_MAX_LENGTH];

    /*sprintf(query_buffer,"SELECT NetworkId, NetworkName FROM Network LIMIT 1;");
        LIMIT 1 - For demo phase we are considering 1 network*/
    sprintf(query_buffer,"SELECT NetworkID, NetworkName FROM Network;");
    status = sqlite3_exec(SIDBACCESS_GetSIDBHandle(), query_buffer, GetNetworkDetailsClbk, nwDetails, &zErrMsg);
    if(status == SQLITE_OK)
    {
        status = OK;
    }
    else
    {
        SI_QUERY_ERROR_DBG(("SQL Error on retriving the Network Details ERROR:%s",zErrMsg));
    }
    return status;
}

STATUS SIQUERY_RetriveNetworkCount(int *nwCount)
{
    STATUS status = ERROR;
    char *zErrMsg=0;
    char query_buffer[SI_QUERY_MAX_LENGTH];

    sprintf(query_buffer,"SELECT count(*) FROM Network;");
    status = sqlite3_exec(SIDBACCESS_GetSIDBHandle(), query_buffer, GetCountClbk, nwCount, &zErrMsg);
    if(status == SQLITE_OK)
    {
        status = OK;
    }
    else
    {
        SI_QUERY_ERROR_DBG(("SQL Error on retriving the Network Details ERROR:%s",zErrMsg));
    }
    return status;
}

void SIQUERY_GetSerivceHashKeyAndVersionNoFromSubTable(USHORT service_index,
                                                        UBYTE sub_table,
                                                        ULONG *service_hash_key,
                                                        UBYTE *version_no)
{
    ULONG rc = SQLITE_ERROR;
    char *sql;
    sqlite3_stmt *stmt;

    if ((service_hash_key != NULL) && (version_no != NULL))
    {
        sql = "Select ServiceHashKey, StorageBit\
                from ServiceIndex \
                where ServIndex=:serviceIndex and SubTable =:subTable";

        rc = sqlite3_prepare_v2(SIDBACCESS_GetSIDBHandle(), sql, -1, &stmt, NULL);
        rc = sqlite3_bind_int(stmt,sqlite3_bind_parameter_index(stmt, ":serviceIndex"), service_index);
        rc = sqlite3_bind_int(stmt,sqlite3_bind_parameter_index(stmt, ":subTable"), sub_table);
        rc = sqlite3_step(stmt);
        SI_QUERY_DBG(("SI_QUERY_getSerivceHashKeyAndVersionNoFromSubTable: rc = %d", rc));
        if (rc == SQLITE_ROW)
        {
            *service_hash_key = (ULONG)sqlite3_column_int(stmt, 0);
            *version_no = (UBYTE)sqlite3_column_int(stmt, 1);
            rc = SQLITE_OK;
        }
        else
        {
            rc = SQLITE_ERROR;
        }
        sqlite3_finalize(stmt);
    }
}

ULONG SIQUERY_RetrieveIDsFromServiceHashKey(ULONG serviceHashKey,
                                             ULONG *service_id,
                                             ULONG *transport_stream_id,
                                             ULONG *original_network_id)
{
    int rc = SQLITE_ERROR;
    char *sql;
    sqlite3_stmt *stmt;
    if (service_id != NULL && transport_stream_id != NULL && original_network_id != NULL)
    {
        SI_QUERY_DBG(("SI_QUERY_RetrieveIDsFromServiceHashKey: input service_hash_key = %ld", serviceHashKey));

        sql = "select ServiceID, TransportStreamID, OriginalNetworkID \
               from Service where Service.ServiceHashKey=:serviceHashKey";
        sqlite3_prepare_v2(SIDBACCESS_GetSIDBHandle(), sql, strlen(sql), &stmt, NULL);
        sqlite3_bind_int( stmt,sqlite3_bind_parameter_index(stmt, ":serviceHashKey"), serviceHashKey);
        rc = sqlite3_step(stmt);
        if (rc == SQLITE_ROW)
        {
            *service_id = sqlite3_column_int(stmt, 0);
            *transport_stream_id = sqlite3_column_int(stmt, 1);
            *original_network_id = sqlite3_column_int(stmt, 2);
            rc = SQLITE_OK;
        }
        sqlite3_finalize(stmt);
        SI_QUERY_DBG(("SI_QUERY_RetrieveIDsFromServiceHashKey: Output %d %d %d",*original_network_id,
            *transport_stream_id, *service_id ));
    }
    return rc;
}

/*******************************************************************************
 *
 *  Function Name : GetNetworkDetailsClbk
 *  Description   : Get network details
 *
 *  Parameters    : IN: SI_NETWORK_DETAILS *pArg
 *                      int argc
 *                      char **argv
 *                      char **azColName
 *  Changes       :
 *  Returns       : OK On success. NOT_OK on Failure.
 *
 ******************************************************************************/
static int GetNetworkDetailsClbk(void *info,
                                 int argc,
                                 char **argv,
                                 char **azColName)
{
    int arg_Index = 0;
    int nwIndex = 0;
    SI_NETWORK_DETAILS *pArg = info;

    if(pArg->nwCount != 0)
    {
        nwIndex = pArg->nwCount;
    }
    for(arg_Index=0; arg_Index < argc; arg_Index++)
    {
        if(argv[arg_Index] != NULL)
        {
            if(strcmp(azColName[arg_Index],"NetworkID") == 0)
            {
                pArg->networks[nwIndex].nwId = atoi(argv[arg_Index]);
            }
            else if(strcmp(azColName[arg_Index],"NetworkName") == 0)
            {
                APPUTIL_DvbStrnCpy((UBYTE *)pArg->networks[nwIndex].nwName, (UBYTE *)argv[arg_Index], SI_QUERY_MAX_NETWORK_NAME_LENGTH);
            }
        }
    }
    nwIndex++;
    pArg->nwCount = nwIndex;
    return 0;
}

/*******************************************************************************
 *
 *  Function Name : GetTSandONIDlistClbk
 *  Description   : Get TS and ONID List
 *
 *  Parameters    : IN: SI_TS_DETAILS *pArg
 *                      int argc
 *                      char **argv
 *                      char **azColName
 *  Changes       :
 *  Returns       : OK On success. NOT_OK on Failure.
 *
 ******************************************************************************/
static int GetTSandONIDlistClbk(void *info,
                                int argc,
                                char **argv,
                                char **azColName)
{
    int arg_Index;
    int tsIndex = 0;
    int bouquetIndex = 0;
    int networkID = 0;
    int tsID = 0;
    int onsID = 0;
    SI_TS_DETAILS *pArg = info;

    if (pArg->tsCount != 0)
    {
        tsIndex = pArg->tsCount;
        bouquetIndex = pArg->tsParams[tsIndex-1].bouquetCount;
    }

    for(arg_Index=0; arg_Index < argc; arg_Index++)
    {/*Need to take care of the cases when Bouquet Id value is equal to NULL*/
        if(argv[arg_Index] != NULL)
        {
            if (strcmp(azColName[arg_Index],"NetworkID") == 0)
            {
                networkID = atoi(argv[arg_Index]);
            }
            else if(strcmp(azColName[arg_Index],"TransportStreamID") == 0)
            {
                tsID = atoi(argv[arg_Index]);
            }
            else if(strcmp(azColName[arg_Index],"OriginalNetworkID") == 0)
            {
                onsID = atoi(argv[arg_Index]);
            }
            else if(strcmp(azColName[arg_Index],"BouquetID") == 0)
            {
                if((tsIndex==0) || ((tsIndex > 0) && ((networkID != pArg->tsParams[tsIndex-1].networkID) ||
                        (tsID != pArg->tsParams[tsIndex-1].transport_stream_id) ||
                        (onsID != pArg->tsParams[tsIndex-1].original_network_id))))
                {
                    pArg->tsParams[tsIndex].networkID = networkID;
                    pArg->tsParams[tsIndex].transport_stream_id = tsID;
                    pArg->tsParams[tsIndex].original_network_id = onsID;
                    tsIndex++;
                    bouquetIndex = 0;
                }
                pArg->tsParams[tsIndex-1].bouquetID[bouquetIndex] = atoi(argv[arg_Index]);
                SI_QUERY_DBG(("NetworkID = %d TransportStreamID= %d OriginalNetworkID = %d, BouquetID=%d",
                    networkID, tsID, onsID, pArg->tsParams[tsIndex-1].bouquetID[bouquetIndex]));

                bouquetIndex++;
                pArg->tsParams[tsIndex-1].bouquetCount = bouquetIndex;

            }
        }
        else
        {
            if (strcmp(azColName[arg_Index],"BouquetID") == 0)
            {
                if((tsIndex==0) || ((tsIndex > 0) && ((networkID != pArg->tsParams[tsIndex-1].networkID) ||
                        (tsID != pArg->tsParams[tsIndex-1].transport_stream_id) ||
                        (onsID != pArg->tsParams[tsIndex-1].original_network_id))))
                {
                    pArg->tsParams[tsIndex].networkID = networkID;
                    pArg->tsParams[tsIndex].transport_stream_id = tsID;
                    pArg->tsParams[tsIndex].original_network_id = onsID;
                    tsIndex++;
                    bouquetIndex = 0;
                }
                pArg->tsParams[tsIndex-1].bouquetID[bouquetIndex] = 0;
                SI_QUERY_DBG(("NetworkID = %d TransportStreamID= %d OriginalNetworkID = %d, BouquetID=%d",
                    networkID, tsID, onsID, pArg->tsParams[tsIndex-1].bouquetID[bouquetIndex]));

                bouquetIndex++;
                pArg->tsParams[tsIndex-1].bouquetCount = bouquetIndex;
            }
        }
    }
    pArg->tsCount = tsIndex;

    return 0;
}

/*******************************************************************************
 *
 *  Function Name : GetSIServicelistClbk
 *  Description   : Get Total number of Service List
 *
 *  Parameters    : IN: SI_SERVICE_DETAILS *pArg
 *                      int argc
 *                      char **argv
 *                      char **azColName
 *  Changes       :
 *  Returns       : OK On success. NOT_OK on Failure.
 *
 ******************************************************************************/
static int GetSIServicelistClbk(void *info,
                                int argc,
                                char **argv,
                                char **azColName)
{
    int arg_Index;
    int serviceIndex=0;
    SI_SERVICE_DETAILS *pArg = info;

    if (pArg->serviceCount != 0)
    {
        serviceIndex = pArg->serviceCount;
    }

    for(arg_Index=0; arg_Index < argc; arg_Index++)
    {
        if(argv[arg_Index] != NULL)
        {
            if(strcmp(azColName[arg_Index],"OriginalNetworkID") == 0)
            {
                pArg->serviceParams[serviceIndex].original_network_id = atoi(argv[arg_Index]);
            }
            else if(strcmp(azColName[arg_Index],"TransportStreamID") == 0)
            {
                pArg->serviceParams[serviceIndex].transport_stream_id = atoi(argv[arg_Index]);
            }
            else if(strcmp(azColName[arg_Index],"ServiceID") == 0)
            {
                pArg->serviceParams[serviceIndex].service_id = atoi(argv[arg_Index]);
            }
            else if(strcmp(azColName[arg_Index],"NetworkID") == 0)
            {
                pArg->serviceParams[serviceIndex].network_id = atoi(argv[arg_Index]);
            }
            else if(strcmp(azColName[arg_Index],"LogicalChannelNumber") == 0)
            {
                pArg->serviceParams[serviceIndex].logical_channel_number = atoi(argv[arg_Index]);
            }
            /*else if(strcmp(azColName[arg_Index],"PCR_PID") == 0)
            {
                pArg->serviceParams[serviceIndex].pcr_pid = atoi(argv[arg_Index]);
            }*/
            else if(strcmp(azColName[arg_Index],"ServiceType") == 0)
            {
                pArg->serviceParams[serviceIndex].service_type = atoi(argv[arg_Index]);
            }
            else if(strcmp(azColName[arg_Index],"EITPresentFollowingFlag") == 0)
            {
                pArg->serviceParams[serviceIndex].eit_present_following_flag = (unsigned char)atoi(argv[arg_Index]);
            }
            else if(strcmp(azColName[arg_Index],"EITScheduleFlag") == 0)
            {
                pArg->serviceParams[serviceIndex].eit_schedule_flag = (unsigned char)atoi(argv[arg_Index]);
            }
            else if(strcmp(azColName[arg_Index],"FreeCAMode") == 0)
            {
                pArg->serviceParams[serviceIndex].free_ca_mode = (unsigned char) atoi(argv[arg_Index]);
            }
            else if(strcmp(azColName[arg_Index],"ServiceName") == 0)
            {
                APPUTIL_DvbStrnCpy(pArg->serviceParams[serviceIndex].service_name, (UBYTE *)argv[arg_Index], SI_QUERY_MAX_SERVICE_NAME_LENGTH);
            }
            else if(strcmp(azColName[arg_Index],"ServiceProviderName") == 0)
            {
                APPUTIL_DvbStrnCpy(pArg->serviceParams[serviceIndex].service_provider_name,(UBYTE *)argv[arg_Index], SI_QUERY_MAX_SERVICE_PROVIDER_NAME_LENGTH);
            }
        }
        else
        {
            if (strcmp(azColName[arg_Index],"LogicalChannelNumber") == 0)
            {
                pArg->serviceParams[serviceIndex].logical_channel_number = 0;
                SI_QUERY_DBG(("LogicalChannelNumber = %d",pArg->serviceParams[serviceIndex].logical_channel_number));
            }
        }
    }
    serviceIndex++;
    pArg->serviceCount = serviceIndex;
    return 0;
}

/*******************************************************************************
 *
 *  Function Name : GetCountClbk
 *  Description   : Get Total number of Rows on Query
 *
 *  Parameters    : IN: int *pArg
 *                      int argc
 *                      char **argv
 *                      char **azColName
 *  Changes       :
 *  Returns       : OK On success. NOT_OK on Failure.
 *
 ******************************************************************************/
static int GetCountClbk(void *info, int argc, char **argv, char **azColName)
{
    int *pArg = info;
    if (argv[0] != NULL)
    {
        *pArg = atoi(argv[0]);
    }
    else
    {
        *pArg = 0;
    }
    return 0;
}

