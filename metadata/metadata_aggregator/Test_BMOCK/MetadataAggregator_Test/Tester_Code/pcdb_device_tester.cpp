#include "stdafx.h"
#include <bmock/bmock.hpp>


#include "pcdbif.h"
#include "aggregator_pcdb_device.h"
#include "aggregator_system_module_helper.h"

extern "C" void OSInit(void);
extern "C" MAG_STATUS StartPCDBAggregation(struct aggr_mgr_device *device);

using namespace bmock;
using namespace std;

struct pcdb_device_tester{

	MAG_STATUS ret_status;
	pcdb_device_tester()
	{
		ret_status = MAG_STATUS_ERR;	
		OSInit();
		Mag_InitSystemModules();
		Mag_InitDeviceList();
	}

	MAG_STATUS InitialiseDevice()
	{
		ret_status = Mag_InitAggrPCDBDevice();
		return ret_status;
	}
};

BMOCK_TEST(pcdb_device_tester, test_init_pcdb_device_db_ready)
{
	MAG_STATUS status;
	PCDB_CLIENT pClient;
	PCDB_CLIENT_HANDLE pClient_handle;
	XSTATUS return_status = XSTATUS_OK;
	XBOOL db_status = XTRUE;

	BMOCK_CREATE_MOCK("unsigned short PCDB_IsDBReady(enum xbool *)");
	BMOCK_CREATE_MOCK("unsigned short PCDB_RegisterClient(struct _PCDB_CLIENT *,unsigned long *)");	
	
	BMOCK_EXPECT_RETURN(return_status,PCDB_IsDBReady(&db_status));
	BMOCK_EXPECT_RETURN(return_status,PCDB_RegisterClient(&pClient,&pClient_handle));

	BMOCK_REPLAY;
	status = InitialiseDevice();
	BOOST_CHECK_EQUAL(status, MAG_STATUS_OK);
	BMOCK_VERIFY;
}

BMOCK_TEST(pcdb_device_tester, test_init_pcdb_device_db_not_ready)
{
	MAG_STATUS status;
	XSTATUS return_status = XSTATUS_OK;
	XBOOL db_status = XFALSE;

	BMOCK_CREATE_MOCK("unsigned short PCDB_IsDBReady(enum xbool *)");		
	BMOCK_EXPECT_RETURN(return_status,PCDB_IsDBReady(&db_status));
	
	BMOCK_REPLAY;
	status = InitialiseDevice();
	BOOST_CHECK_EQUAL(status, MAG_STATUS_OK);
	BMOCK_VERIFY;
}

struct pcdb_aggregate_tester{

	MAG_STATUS ret_status;
	pcdb_aggregate_tester()
	{
		ret_status = MAG_STATUS_ERR;	
		OSInit();
		Mag_InitSystemModules();
		Mag_InitDeviceList();		
	}

	MAG_STATUS InitialiseDevice()
	{
		ret_status = Mag_InitAggrPCDBDevice();
		return ret_status;
	}
};
BMOCK_TEST(pcdb_device_tester, test_start_aggregation)
{
	MAG_STATUS status;
	struct aggr_mgr_device *device = NULL;
	XBOOL db_status = XTRUE;
	XSTATUS return_status = XSTATUS_OK;
	AGGR_PCDB_DEVICE *pcdb_device;
	PCDB_SESSION_HANDLE session_handle = 1000;
	PCDB_SEARCH_PARAM search_param;

	status = InitialiseDevice();
	BOOST_CHECK_EQUAL(status, MAG_STATUS_OK);

	pcdb_device =  GetPCDBDeviceData();

	////BMOCK_CREATE_MOCK("unsigned short PCDB_CreateSession(const unsigned long,unsigned long *)");
	////BMOCK_CREATE_MOCK("unsigned short PCDB_StartSearch(const unsigned long,struct PCDB_SEARCH_PARAMETER_ *,unsigned long)");
	////BMOCK_EXPECT(return_status,PCDB_CreateSession(pcdb_device->client_handle,&session_handle));
	////BMOCK_EXPECT(return_status,PCDB_StartSearch(session_handle,&search_param,NULL));

	//BMOCK_REPLAY;

	device = retreiveDeviceInFront();	

	status = StartPCDBAggregation(device);
	BOOST_CHECK_EQUAL(status, MAG_STATUS_OK);

	//BMOCK_VERIFY;
}