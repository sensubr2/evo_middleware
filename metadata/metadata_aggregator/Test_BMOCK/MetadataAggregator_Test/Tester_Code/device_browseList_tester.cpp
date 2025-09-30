#include "stdafx.h"


#include <boost/test/auto_unit_test.hpp>

#include <bmock/bmock.hpp>
using namespace bmock;
using namespace std;

#include "aggregator_system_module_helper.h"
#include "aggregator_upnp_device_browselist.h"

extern "C" MAG_STATUS Util_CreateDefaultSystemString(uint8_t *str, uint32_t str_len,
                                             SYSTEMSTRING_Handle *handle);
struct deviceBrowseListTester
{
    UPNP_DEVICE_BROWSE_ENTITY item_to_add;
    SYSTEMUTIL_DLIST_List_t browse_list;
    MAG_STATUS ret_status;
    deviceBrowseListTester(){
        Mag_InitSystemModules();
        initBrowseItem(&item_to_add);
    }

    void InvokecreateBrowseList(void)
    {
        ret_status = CreateBrowseList(&browse_list);
    }
};


BMOCK_TEST(deviceBrowseListTester,testDelistCreation)
{    
    SYSTEM_STATUS ret_val = SYSTEMUTIL_STATUS_OK; 
    
    BMOCK_CREATE_MOCK("unsigned int SYSTEMUTIL_DLIST_Create(struct _SYSTEMUTIL_DLIST_LIST_TAG_ **,struct SYSTEMUTIL_CTX_ContextTag *,unsigned int)");
    BMOCK_EXPECT_RETURN(ret_val,SYSTEMUTIL_DLIST_Create(&browse_list,GetAggregatorHelperContext(),(SYSTEMUTIL_DLIST_Count_t)GetMaxDirectoryDepthOfDevice()));

    BMOCK_REPLAY;      
    InvokecreateBrowseList();
    BOOST_CHECK_EQUAL(ret_status,MAG_STATUS_OK);
    BMOCK_VERIFY;
}

struct deviceBrowseListAdder
{
    UPNP_DEVICE_BROWSE_ENTITY item_to_add;
    SYSTEMUTIL_DLIST_List_t browse_list;
    MAG_STATUS ret_status;
    uint8_t obj_id[32];
    deviceBrowseListAdder(){
        Mag_InitSystemModules();
        initBrowseItem(&item_to_add);
        InvokecreateBrowseList();
        item_to_add.device_id = 1;
        strncpy((char *)obj_id, "OBJID", sizeof(obj_id));
        Util_CreateDefaultSystemString(obj_id, strlen((char *)obj_id), &item_to_add.object_id);
    }
    ~deviceBrowseListAdder(){
        freeBrowseItem(&item_to_add);
    }

    void InvokecreateBrowseList(void)
    {
        ret_status = CreateBrowseList(&browse_list);
    }
};

SYSTEM_STATUS SYSTEMUTIL_DLIST_NodeCreate(SYSTEMUTIL_DLIST_ListNode_t *node,
                                          SYSTEMUTIL_CTX_Context  ctx,
                                          void *data);

BMOCK_TEST(deviceBrowseListAdder,testAdditionToBegining)
{    
    SYSTEM_STATUS ret_val = SYSTEMUTIL_STATUS_OK; 
    int count_inserted = 0;
    MAG_ULONG items_in_browse_list = 0;
    SYSTEMUTIL_DLIST_ListNode_t node;

    ret_status = AddFrontUpnpBrowsableItemToDlist(&browse_list,&item_to_add);
    BOOST_CHECK_EQUAL(ret_status,MAG_STATUS_OK);
    item_to_add.device_id++;
    count_inserted++;

    ret_status = AddFrontUpnpBrowsableItemToDlist(&browse_list,&item_to_add);
    BOOST_CHECK_EQUAL(ret_status,MAG_STATUS_OK);
    item_to_add.device_id++;
    count_inserted++;


    ret_status = AddFrontUpnpBrowsableItemToDlist(&browse_list,&item_to_add);
    BOOST_CHECK_EQUAL(ret_status,MAG_STATUS_OK);
    item_to_add.device_id++;
    count_inserted++;

    ret_status = AddFrontUpnpBrowsableItemToDlist(&browse_list,&item_to_add);
    BOOST_CHECK_EQUAL(ret_status,MAG_STATUS_OK);
    item_to_add.device_id++;
    count_inserted++;

    ret_status = AggregatorMGRGetCountInList(&browse_list,&items_in_browse_list);
    BOOST_CHECK_EQUAL(ret_status,MAG_STATUS_OK);
    BOOST_CHECK_EQUAL(count_inserted,items_in_browse_list);

}

BMOCK_TEST(deviceBrowseListAdder,testAdditionToEnd)
{
    
    SYSTEM_STATUS ret_val = SYSTEMUTIL_STATUS_OK; 
    int count_inserted = 0;
    MAG_ULONG items_in_browse_list = 0;   
    SYSTEMUTIL_DLIST_ListNode_t node;

    ret_status = AddToBackUpnpBrowsableItemToDlist(&browse_list,&item_to_add);
    BOOST_CHECK_EQUAL(ret_status,MAG_STATUS_OK);
    item_to_add.device_id++;
    count_inserted++;

    ret_status = AddToBackUpnpBrowsableItemToDlist(&browse_list,&item_to_add);
    BOOST_CHECK_EQUAL(ret_status,MAG_STATUS_OK);
    item_to_add.device_id++;
    count_inserted++;


    ret_status = AddToBackUpnpBrowsableItemToDlist(&browse_list,&item_to_add);
    BOOST_CHECK_EQUAL(ret_status,MAG_STATUS_OK);
    item_to_add.device_id++;
    count_inserted++;

    ret_status = AddToBackUpnpBrowsableItemToDlist(&browse_list,&item_to_add);
    BOOST_CHECK_EQUAL(ret_status,MAG_STATUS_OK);
    item_to_add.device_id++;
    count_inserted++;
    
    ret_status = AggregatorMGRGetCountInList(&browse_list,&items_in_browse_list);
    BOOST_CHECK_EQUAL(ret_status,MAG_STATUS_OK);
    BOOST_CHECK_EQUAL(count_inserted,items_in_browse_list);

}

BMOCK_TEST(deviceBrowseListAdder,testAddRemoveFirstItem)
{
    SYSTEM_STATUS ret_val = SYSTEMUTIL_STATUS_OK;     
    MAG_ULONG items_in_browse_list = 0;   
    SYSTEMUTIL_DLIST_ListNode_t node;

    ret_status = AddFrontUpnpBrowsableItemToDlist(&browse_list,&item_to_add);
    BOOST_CHECK_EQUAL(ret_status,MAG_STATUS_OK);        

    ret_status = RemoveFirstItemFromBrowseList(browse_list);
    BOOST_CHECK_EQUAL(ret_status,MAG_STATUS_OK);

    ret_status = AggregatorMGRGetCountInList(&browse_list,&items_in_browse_list);
    BOOST_CHECK_EQUAL(ret_status,MAG_STATUS_OK);
    BOOST_CHECK_EQUAL(0,items_in_browse_list);

    /* Insert to End and try remove */
    ret_status = AddToBackUpnpBrowsableItemToDlist(&browse_list,&item_to_add);
    BOOST_CHECK_EQUAL(ret_status,MAG_STATUS_OK);        

    ret_status = RemoveFirstItemFromBrowseList(browse_list);
    BOOST_CHECK_EQUAL(ret_status,MAG_STATUS_OK);

    ret_status = AggregatorMGRGetCountInList(&browse_list,&items_in_browse_list);
    BOOST_CHECK_EQUAL(ret_status,MAG_STATUS_OK);
    BOOST_CHECK_EQUAL(0,items_in_browse_list);
}

BMOCK_TEST(deviceBrowseListAdder,testAddRemoveMultiple)
{
    SYSTEM_STATUS ret_val = SYSTEMUTIL_STATUS_OK;     
    MAG_ULONG items_in_browse_list = 0;   
    SYSTEMUTIL_DLIST_ListNode_t node;
    int count_inserted = 0;

    ret_status = AddFrontUpnpBrowsableItemToDlist(&browse_list,&item_to_add);
    BOOST_CHECK_EQUAL(ret_status,MAG_STATUS_OK);        
    count_inserted++;

    ret_status = AddFrontUpnpBrowsableItemToDlist(&browse_list,&item_to_add);
    BOOST_CHECK_EQUAL(ret_status,MAG_STATUS_OK);        
    count_inserted++;

    ret_status = RemoveFirstItemFromBrowseList(browse_list);
    BOOST_CHECK_EQUAL(ret_status,MAG_STATUS_OK);
    count_inserted--;

    ret_status = RemoveFirstItemFromBrowseList(browse_list);
    BOOST_CHECK_EQUAL(ret_status,MAG_STATUS_OK);
    count_inserted--;

    ret_status = AggregatorMGRGetCountInList(&browse_list,&items_in_browse_list);
    BOOST_CHECK_EQUAL(ret_status,MAG_STATUS_OK);
    BOOST_CHECK_EQUAL(count_inserted,items_in_browse_list);

    /* Insert to End and try remove */
    ret_status = AddToBackUpnpBrowsableItemToDlist(&browse_list,&item_to_add);
    BOOST_CHECK_EQUAL(ret_status,MAG_STATUS_OK);        
    count_inserted++;

    ret_status = AddToBackUpnpBrowsableItemToDlist(&browse_list,&item_to_add);
    BOOST_CHECK_EQUAL(ret_status,MAG_STATUS_OK);   
    count_inserted++;

    ret_status = RemoveFirstItemFromBrowseList(browse_list);
    BOOST_CHECK_EQUAL(ret_status,MAG_STATUS_OK);
    count_inserted--;

    ret_status = RemoveFirstItemFromBrowseList(browse_list);
    BOOST_CHECK_EQUAL(ret_status,MAG_STATUS_OK);
    count_inserted--;

    ret_status = AggregatorMGRGetCountInList(&browse_list,&items_in_browse_list);
    BOOST_CHECK_EQUAL(ret_status,MAG_STATUS_OK);
    BOOST_CHECK_EQUAL(count_inserted,items_in_browse_list);
}