#include "stdafx.h"
#include <bmock/bmock.hpp>

#include "aggregator_system_module_helper.h"
#include "aggregator_device_mgr.h"
#include "aggregator_upnp_device_mgr.h"

using namespace bmock;
using namespace std;


MAG_STATUS DummyStartAggregation(struct aggr_mgr_device *device)
{
    MOCK(1,(IGN(device)));
    return MAG_STATUS_OK;
}

MAG_STATUS DummyFreeDeviceData(void *device_data)
{
    MOCK(1,(IGN(device_data)));
    return MAG_STATUS_OK;
}

struct deviceListTester
{
    SYSTEMUTIL_DLIST_List_t device_list;
    AGGR_DEV_MGR_DEVICE new_device;
    UPNP_DEVICE upnp_device;
    MAG_STATUS ret_status;
    deviceListTester(){
        Mag_InitSystemModules();
    }

    MAG_STATUS InitialiseDevList()
    {
        ret_status  = Mag_InitDeviceList();
        return ret_status;
    }

    MAG_STATUS TeminateDeviceList()
    {
        ret_status = Mag_TermDeviceList();
        return ret_status;
    }
    

    void InitDevMethods()
    {
        new_device.methods.start_aggregate = DummyStartAggregation;
        new_device.methods.free_device_data = DummyFreeDeviceData;
    }
};

int32_t NodeDataMatchKeyFunc_t(const void *data, const void *key)
{
    if(data == key)
        return 1;
    else
        return 0;
}
BMOCK_TEST(deviceListTester, test_device_list_init)
{
    SYSTEM_STATUS ret_val = SYSTEMUTIL_STATUS_OK; 
    SYSTEMUTIL_DLIST_List_t *dev_list;
    
    BMOCK_CREATE_MOCK("unsigned int SYSTEMUTIL_DLIST_Create(struct _SYSTEMUTIL_DLIST_LIST_TAG_ **,struct SYSTEMUTIL_CTX_ContextTag *,unsigned int)");
    

    dev_list = GetDevList();	
    BMOCK_EXPECT_RETURN(ret_val,SYSTEMUTIL_DLIST_Create(dev_list,GetAggregatorHelperContext(),
                                (SYSTEMUTIL_DLIST_Count_t)GetMaxDevicesSupported()));

    

    BMOCK_REPLAY;
    
    ret_status = InitialiseDevList();
    BOOST_CHECK_EQUAL(ret_status, MAG_STATUS_OK);

    BMOCK_VERIFY;
}


BMOCK_TEST(deviceListTester, test_device_list_append_device)
{
    SYSTEM_STATUS ret_val = SYSTEMUTIL_STATUS_OK; 	    
    MAG_ULONG count = 0;	
    MAG_ULONG actual_count = 0;	

    ret_status  = InitialiseDevList();
    BOOST_CHECK_EQUAL(ret_status, MAG_STATUS_OK);
    
    InitDevMethods();

    ret_status = appendDeviceToQueue(&new_device);
    BOOST_CHECK_EQUAL(ret_status, MAG_STATUS_OK);
    count++;
  
    ret_status = appendDeviceToQueue(&new_device);
    BOOST_CHECK_EQUAL(ret_status, MAG_STATUS_OK);
    count++;
   
    ret_status = appendDeviceToQueue(&new_device);
    BOOST_CHECK_EQUAL(ret_status, MAG_STATUS_OK);
    count++;

    actual_count = GetDeviceListCount();
    BOOST_CHECK_EQUAL(count,actual_count);
}

BMOCK_TEST(deviceListTester, test_device_list_prepend_device)
{
    SYSTEM_STATUS ret_val = SYSTEMUTIL_STATUS_OK; 	    
    MAG_ULONG count = 0;	
    MAG_ULONG actual_count = 0;	

    ret_status  = InitialiseDevList();
    BOOST_CHECK_EQUAL(ret_status, MAG_STATUS_OK);
    
    InitDevMethods();

    ret_status = prependDeviceToQueue(&new_device);
    BOOST_CHECK_EQUAL(ret_status, MAG_STATUS_OK);
    count++;
  
    ret_status = prependDeviceToQueue(&new_device);
    BOOST_CHECK_EQUAL(ret_status, MAG_STATUS_OK);
    count++;
   
    ret_status = prependDeviceToQueue(&new_device);
    BOOST_CHECK_EQUAL(ret_status, MAG_STATUS_OK);
    count++;

    actual_count = GetDeviceListCount();
    BOOST_CHECK_EQUAL(count,actual_count);
}

BMOCK_TEST(deviceListTester, test_device_list_remove_device)
{
    SYSTEM_STATUS ret_val = SYSTEMUTIL_STATUS_OK;     
    MAG_ULONG count = 0;
    MAG_ULONG actual_count = 0;
        
    ret_status  = InitialiseDevList();
    BOOST_CHECK_EQUAL(ret_status, MAG_STATUS_OK);

    InitDevMethods();

    ret_status = appendDeviceToQueue(&new_device);
    BOOST_CHECK_EQUAL(ret_status, MAG_STATUS_OK);
    count++;
  
    ret_status = prependDeviceToQueue(&new_device);
    BOOST_CHECK_EQUAL(ret_status, MAG_STATUS_OK);
    count++;
    
    actual_count = GetDeviceListCount();
    BOOST_CHECK_EQUAL(count,actual_count);

    ret_status = removeDeviceFromQueue(new_device.device_data, NodeDataMatchKeyFunc_t);
    BOOST_CHECK_EQUAL(ret_status, MAG_STATUS_OK);
    count--;

    ret_status = removeDeviceFromQueue(new_device.device_data, NodeDataMatchKeyFunc_t);
    BOOST_CHECK_EQUAL(ret_status, MAG_STATUS_OK);
    count--;

    actual_count = GetDeviceListCount();
    BOOST_CHECK_EQUAL(count,actual_count);

}



BMOCK_TEST(deviceListTester, test_device_list_retreive_front)
{
    SYSTEM_STATUS ret_val = SYSTEMUTIL_STATUS_OK;     
    AGGR_DEV_MGR_DEVICE *device_in_front;	
    UPNP_DEVICE *retreved_dev_data;

    ret_status  = InitialiseDevList();
    BOOST_CHECK_EQUAL(ret_status, MAG_STATUS_OK);

    InitDevMethods();

    upnp_device.device_id = 1;
    strncpy((char *)upnp_device.udn_string, "AGGR", sizeof(upnp_device.udn_string));
    new_device.device_data = (&upnp_device);

    ret_status = appendDeviceToQueue(&new_device);
    BOOST_CHECK_EQUAL(ret_status, MAG_STATUS_OK);
      
    device_in_front = retreiveDeviceInFront();	
    
    retreved_dev_data = (UPNP_DEVICE*)device_in_front->device_data;
    BOOST_CHECK_EQUAL(retreved_dev_data->device_id, upnp_device.device_id);
    BOOST_CHECK_EQUAL(strcmp((char *)retreved_dev_data->udn_string, "AGGR"), 0);
}

BMOCK_TEST(deviceListTester, test_start_aggregate)
{
    SYSTEM_STATUS ret_val = SYSTEMUTIL_STATUS_OK;     
    MAG_STATUS status = MAG_STATUS_OK;

    BMOCK_CREATE_MOCK("unsigned int DummyStartAggregation(struct aggr_mgr_device *)");	

    BMOCK_EXPECT_RETURN(status, DummyStartAggregation(&new_device));

    BMOCK_REPLAY;
        
    ret_status  = InitialiseDevList();
    BOOST_CHECK_EQUAL(ret_status, MAG_STATUS_OK);

    InitDevMethods();

    ret_status = appendDeviceToQueue(&new_device);
    BOOST_CHECK_EQUAL(ret_status, MAG_STATUS_OK);
    
    HandleStartAggregateEvent(0,NULL);

    BMOCK_VERIFY;
}

BMOCK_TEST(deviceListTester, test_process_next_device)
{
    SYSTEM_STATUS ret_val = SYSTEMUTIL_STATUS_OK;     
    MAG_STATUS status = MAG_STATUS_OK;
        
    BMOCK_CREATE_MOCK("unsigned int DummyStartAggregation(struct aggr_mgr_device *)");
    BMOCK_EXPECT_RETURN(status, DummyStartAggregation(&new_device));

    BMOCK_REPLAY;

    ret_status  = InitialiseDevList();
    BOOST_CHECK_EQUAL(ret_status, MAG_STATUS_OK);

    InitDevMethods();

    ret_status = appendDeviceToQueue(&new_device);
    BOOST_CHECK_EQUAL(ret_status, MAG_STATUS_OK);
    
    ProcessNextDevice();

    BMOCK_VERIFY;
}

BMOCK_TEST(deviceListTester, test_destroy_device_list)
{
    SYSTEM_STATUS ret_val = SYSTEMUTIL_STATUS_OK; 	    
    MAG_ULONG count = 0;	
    MAG_ULONG actual_count = 0;	

    ret_status  = InitialiseDevList();
    BOOST_CHECK_EQUAL(ret_status, MAG_STATUS_OK);
    
    InitDevMethods();

    ret_status = appendDeviceToQueue(&new_device);
    BOOST_CHECK_EQUAL(ret_status, MAG_STATUS_OK);

    ret_status = TeminateDeviceList();
    BOOST_CHECK_EQUAL(ret_status, MAG_STATUS_OK);
}