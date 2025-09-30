#include "stdafx.h"
#include <bmock/bmock.hpp>

#include "magtype.h"
#include "aggregator_system_module_helper.h"
#include "aggregator_device_mgr.h"
#include "aggregator_upnp_device_mgr.h"
#include "aggregator_task.h"
#include "mag_common.h"

using namespace bmock;
using namespace std;

extern "C" void OSInit(void);

struct upnp_device_tester
{
	MAG_STATUS ret_status;

	upnp_device_tester()
	{
		Mag_InitSystemModules();
		OSInit();
	}

	MAG_STATUS Initialise()
	{
		ret_status = Mag_InitUpnpDeviceMgr();
		return ret_status;
	}

	MAG_STATUS InitialiseDevList()
	{
		ret_status = Mag_InitDeviceList();
		return ret_status;
	}

	MAG_STATUS TaskInit()
	{
		ret_status  = Mag_Task_Init();
		return ret_status;
	}
};


BMOCK_TEST(upnp_device_tester, test_upnp_devce_mgr_init)
{
	MAG_STATUS status;
	NAV_API_STATUS nav_status = NAV_STATUS_OK;

	BMOCK_CREATE_MOCK("enum _nav_api_status NAVIGATOR_API_DeviceDiscoverySetObserver(enum _nav_api_status (*)(unsigned long,enum _nav_device_monitored,enum _nav_disc_session_status),unsigned long)");

	BMOCK_EXPECT_RETURN(nav_status, NAVIGATOR_API_DeviceDiscoverySetObserver(NAV_agg_mgr_Observer_CB, PARAMBAG_INVALID_HANDLE));

	BMOCK_REPLAY;

	status = Initialise();
	BOOST_CHECK_EQUAL(status, MAG_STATUS_OK);

	BMOCK_VERIFY;
}

BMOCK_TEST(upnp_device_tester, test_upnp_device_new_device_added)
{
	NAV_ULONG device_id;
	MAG_STATUS status = MAG_STATUS_ERR;	
	
	status = Initialise();
	BOOST_CHECK_EQUAL(status,MAG_STATUS_OK);

	status = InitialiseDevList();
	BOOST_CHECK_EQUAL(status,MAG_STATUS_OK);

	status = TaskInit();
	BOOST_CHECK_EQUAL(status,MAG_STATUS_OK);

	device_id = 1;
	status = HandleNewDevice(device_id);
	BOOST_CHECK_EQUAL(status,MAG_STATUS_OK);

}

BMOCK_TEST(upnp_device_tester, test_upnp_device_remove_device)
{
	NAV_ULONG device_id;
	MAG_STATUS status;	
	
	status = Initialise();
	BOOST_CHECK_EQUAL(status,MAG_STATUS_OK);

	status = InitialiseDevList();
	BOOST_CHECK_EQUAL(status,MAG_STATUS_OK);

	status = TaskInit();
	BOOST_CHECK_EQUAL(status,MAG_STATUS_OK);

	device_id = 1;
	status = HandleNewDevice(device_id);
	BOOST_CHECK_EQUAL(status,MAG_STATUS_OK);

	status = RemoveUpnpDeviceFromQueue(device_id);
	BOOST_CHECK_EQUAL(status,MAG_STATUS_OK);
}