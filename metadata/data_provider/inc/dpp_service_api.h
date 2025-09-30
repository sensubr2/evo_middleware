/*****************************************************************************
*  Copyright (c) 2015       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :EMD
*  Task/Module Name    :Data Provider Packer Event
*  File Name           :dpp_service_api.h
*  Author              : Mazahir Andaleeb
*  Originated          : 04-Aug-2015
*
*  Description         :This module is resposible for exposing service db APIs to be used by other middleware components.
*
******************************************************************************/
#ifndef __INC_PACKER_SERVICE_API__
#define __INC_PACKER_SERVICE_API__

/* Macros */
#define MAX_SQL_QUERY_SIZE 1024

#define DPP_GET_LCN_FROM_DVB_TRIPLET_STATEMENT "select s_LCN from service WHERE s_ServiceTriplet IN ( %s ) "
#define DPP_GET_LCN_FROM_SERVICE_ID_STATEMENT "select s_LCN from service WHERE s_ServiceID IN (%s ) "
#define DPP_GET_SERVICE_ID_FROM_LCN_STATEMENT "select s_ServiceID from service WHERE s_LCN IN (%u ) "
#define DPP_GET_DVB_TRIPLET_FROM_LCN_STATEMENT "select s_ServiceTriplet from service WHERE s_LCN IN (%u ) "
#define DPP_GET_LCN_FROM_SERVICE_KEY_STATEMENT "select s_LCN from service WHERE s_ServiceKey IN (%s ) "

SYSTEM_STATUS DPPService_API_GetLCNListFromServiceTripletStringList(_in_ UBYTE **dvb_service_list,
                                                                    _in_ USHORT service_list_count,
                                                                    _out_ USHORT * lcn_list);

SYSTEM_STATUS DPPService_API_GetLCNByServiceID(_in_ char* service_id,
                                               _out_ USHORT *pseudo_ch);

SYSTEM_STATUS DPPService_API_GetServiceIDByLCN(_in_ USHORT pseudo_ch,
                                               _out_ char* service_id);

SYSTEM_STATUS DPPService_API_GetDVBRefBySerivceKey( ULONG service_key,
                                                    DVB_EVENT_REF *event_ref);

SYSTEM_STATUS DPPService_API_GetServiceKeyByLCN(_in_ USHORT pseudo_ch,
                                                _out_ char *service_key);

SYSTEM_STATUS DPPService_API_GetServiceKeyByDVBRef(_in_ DVB_EVENT_REF *event_ref,
                                                   _out_ char *service_key);

SYSTEM_STATUS DPPService_API_GetLCNByServiceKey(_in_ char* service_id,
                                               _out_ USHORT *pseudo_ch);
/**
 * returns the number of LCN's in SERVICE table in 'db_service.db'.
 * Since 's_LCN' column is indexed, the runtime should be fast even for large
 * number of services.
 *
 * A word of caution :
 * If Number of services for a given project is more than
 *
 * db/service/inc/service_cfg.h::'DEFAULT_COMMIT_TRANSACTION_THRESHOLD_FOR_SERVICE'
 * OR
 * 'DBS_GENERAL' config 'COMMIT_TRANSACTION_THRESHOLD_FOR_SERVICE' in 'NDS/config/db_service.cfg'
 *
 * The caller has to rely on 'EVENT_DBS_BAT_UPDATED' data provider client notification to ensure
 * count is indeed the final count.
 */
SYSTEM_STATUS DPPService_API_GetLCNCount(_out_ int32_t* count);

SYSTEM_STATUS DPPService_API_GetDVBRefByLCN(USHORT pseudo_ch,
                                               DVB_EVENT_REF *event_ref);

#endif /* _INC_PACKER_SERVICE_API_ */
