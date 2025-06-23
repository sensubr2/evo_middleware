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
*  Task/Module Name    :
*  File Name           :
*  Author              :  Vamsi Kalyan
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Test Task
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.00  $$Author:   mitritiusj  $$Date:   May 9 2012 18:49:02  $ *
*                                                                             *
******************************************************************************/

#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <nds/xstd.h>
#include "type.h"
#include "hditype.h"
#include "apitype.h"
#include "xtv1_037.h"
#include "device.h"

#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apievent.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"
#include "apitype.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "api_eve.h"
#include "api_ffs.h"
#include "appevent.h"
#include "apimodem.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"

#include "cfg.h"
#include "memcfg.h"
#include "appbase.h"
#include "dvbsim.h"
#include "transportstream.h"
#include "networksearch.h"



#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)        /* Stub */
#else
    #define EPGE_DBG(params)
#endif

void *test_task(void *arg)
{
    sleep(6);
    test_sync_api();

    sleep(2);
    test_listener();

    while (1)
    {
        sleep(1000);
    };
}

void test_sync_api(void)
{
    STATUS status  = ERROR;
    BOOLEAN enable	 =1;
    USHORT tuner_id = 1;
    SERVICE_REF  srv_ref = {101, 202, 303};
    DELIVERY_DESC del_desc = {0};
    ULONG front_end_types;
    USHORT num_of_front_end;

    EPGE_DBG(("\n==============test_sync_api:ENTRY============\n"));

    status  = ENGAPITransportStreamEnableSignalQualityExMonitoring(tuner_id, enable);

    EPGE_DBG(("\nstatus[%d]\n", status));

    status  = ENGAPITransportStreamGetDeliveryDescriptorFromServiceRef(&srv_ref, &del_desc);

    EPGE_DBG(("\nstatus[%d]\n", status));

    status  = ENGAPITransportStreamGetFrontEndTypes(&front_end_types, &num_of_front_end);

    EPGE_DBG(("\nstatus[%d]\n", status));

    EPGE_DBG(("\n==============test_sync_api:EXIT============\n"));

}
/************************************************************************/
/* Called when network serach status needs to be notified to Java */
void NotifyJava_NetworkSearch(_in_ ULONG status,_in_ ULONG network_type,
    _in_ LOCATOR *jObjServiceLocator,_in_ USHORT num_of_ts,_in_ USHORT cur_ts)

{
	EPGE_DBG(("\nNotifyJava_NetworkSearch: status[%d],network_type[%d],num_of_ts[%d],cur_ts[%d] ",
	    status,network_type,num_of_ts,cur_ts));
}

void test_listener(void)
{
	NETWORK_SEARCH_PARAM search_param;
	NETWORK_INFO network_info;
	UBYTE start_index = 0;
	BOOLEAN flush = FALSE;
	USHORT ts_index=0;
	USHORT ts_source_idx=0;
	USHORT total_tunning_list = 1;


	ENGAPINetworkSearchRegisterSearchHandler(NotifyJava_NetworkSearch);

	sleep(2);
	EPGE_DBG(("\n test_listener 1\n"));
	search_param.delivery_descriptor_list = (DELIVERY_DESC *) malloc(sizeof(DELIVERY_DESC) * total_tunning_list);
	if(search_param.delivery_descriptor_list == NULL)
	{
		EPGE_DBG(("\nNATCHANNELSCAN_natRetriveSIService: Unable to allocat Memory error..."));
	}
	else
	{
		for (ts_index = 0; ts_index < total_tunning_list; ts_index++)
		{
	    	search_param.delivery_descriptor_list[ts_index].network.cable.frequency = 0x03310000;
			search_param.delivery_descriptor_list[ts_index].network.cable.symbol_rate = 0x068750;
	    	search_param.delivery_descriptor_list[ts_index].network.cable.modulation = 0x03;
			search_param.delivery_descriptor_list[ts_index].network.cable.FEC_inner = 15;
	    	search_param.delivery_descriptor_list[ts_index].network.cable.FEC_outer = 2;
		}
		sleep(2);
        EPGE_DBG(("\n test_listener 2\n"));

		search_param.delivery_desc_num = ts_index;

		search_param.ts_sources[ts_source_idx] = TS_SOURCE_APPLICATION;
	    ts_source_idx++;

	    /*Fill the reamaining unused TS sources in the array as invalid*/
	    while (ts_source_idx < TS_SOURCE_MAX)
	    {
	        search_param.ts_sources[ts_source_idx] = TS_SOURCE_INVALID;
	        ts_source_idx++;
	    }
		search_param.network_info_type = NETWORK_TYPE_CABLE;
		network_info.network_info_type = search_param.network_info_type;
		search_param.search_type = NETWORK_SEARCH_TYPE_OTHER;
		search_param.scan_mode = NETWORK_SEARCH_SCAN_MODE_ALL;
		search_param.search_source = NETWORK_SEARCH_SOURCE_APP;
		search_param.start_ts_index = 0;
		search_param.scan_type = NETWORK_SEARCH_SCAN_TYPE_AUTO;

		ENGAPINetworkSearchStartSearch(&search_param, &network_info, start_index, flush);

		if(search_param.delivery_descriptor_list)
		{
			free(search_param.delivery_descriptor_list);
			search_param.delivery_descriptor_list = NULL;
		}

	}
    EPGE_DBG(("\n======================test_listener: EXIT===========================\n"));
}

