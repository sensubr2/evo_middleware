

#include "stdafx.h"

//#define BOOST_TEST_MAIN "Test put_your_town_string_here"
#include <boost\test\unit_test.hpp>

#include <bmock/bmock.hpp>
using namespace bmock;
using namespace std;

#include "aggregator_system_module_helper.h"
#include "aggregator_upnp_device_browselist.h"
#include "aggregator_upnp_browsesession_helper.h"
#include "aggregator_util.h"

struct browseSessionTester{
    UPNP_DEVICE_BROWSE_ENTITY browsable_item;
    char udn[256];
    uint8_t obj_id[32];
    MAG_STATUS ret_status;

    browseSessionTester()
    {
        memset(&browsable_item, 0 , sizeof(browsable_item));
        CreateBrowseList(&browsable_item.browse_list);		
        strncpy((char *)obj_id, "OBJID", sizeof(obj_id));
        Util_CreateDefaultSystemString(obj_id, strlen((char *)obj_id), &browsable_item.object_id);
        strncpy(udn,"AGGR",sizeof(udn));
        browsable_item.device_id = 1;
        browsable_item.device_udn = (MAG_UBYTE *)udn;
    }

    ~browseSessionTester()
    {
        freeBrowseItem(&browsable_item);
    }
};

BMOCK_TEST(browseSessionTester, test_init_browse_helper)
{
    MAG_STATUS ret_status;
    PARAMBAG_PARAMETER_BAG param_bag = 0;
    NAV_OPERATION_HANDLE session_handle;

    session_handle = GetBrowseSessionHandle();

    BMOCK_CREATE_MOCK("enum _nav_api_status NAVIGATOR_API_BrowseCreateSession(unsigned long *,unsigned long,enum _nav_api_status (*)(unsigned long,void *,enum _nav_browse_notify_type,enum _nav_api_type,int,unsigned long))");
    BMOCK_EXPECT_RETURN(NAV_STATUS_OK, NAVIGATOR_API_BrowseCreateSession(&session_handle, param_bag, BrowseCallBackFun));

    BMOCK_REPLAY;
    ret_status = Mag_InitBrowseHelper();
    BOOST_CHECK_EQUAL(ret_status,MAG_STATUS_OK);
    BMOCK_VERIFY;
}

BMOCK_TEST(browseSessionTester, test_browse_pass_device_success)
{
    NAV_OPERATION_HANDLE browse_session_handle;
    PARAMBAG_PARAMETER_BAG param_bag;
    NAV_BROWSE_REQUEST *browse_request;
    NAV_USER_COOKIE user_ctx;
    
    browsable_item.requested_count = 10;
    browsable_item.start_index = 0;
    browsable_item.total_count = 20;

    ret_status = Mag_BrowseUPNPDevice(&browsable_item, &browsable_item);
    //BOOST_CHECK_EQUAL(ret_status, MAG_STATUS_OK);
}
