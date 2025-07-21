package com.nds.droid.app.testcases.favouriteService;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.FavouriteServicesRemover;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.DVBServiceList;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.user.FavouriteServiceList;
import com.nds.epg.user.FavouriteServiceListFilter;
import com.nds.epg.user.InvalidFilterException;
import com.nds.epg.user.User;
import com.nds.epg.user.UserList;
import com.nds.epg.user.UserManager;

/* 
 *  TestCase13: Retrieve the favourite service list using the
 *  filter LIST_TYPE_FAVOURITE for non super user.reorder the auto favourite list.
 *  Pass scenario: Reordered service list.
 */
public class TestCase13 extends TestCase {
    
    public boolean init(String sequenceId, TestCaseParam param) {
	boolean status = false;
	FavouriteServicesRemover removefevServices = new FavouriteServicesRemover();
	TestLog.debug("Inside FavouriteServiceList TestCase13: init()");
	try {
	    status = removefevServices.removeAllFavouriteServices();
	} catch (IllegalStateException e) {
	    TestLog.debug("ERR: IllegalStateException occured");
	    e.printStackTrace();
	} catch (NoSuchElementException e) {
	    TestLog.debug("ERR: NoSuchElementException occured");
	    e.printStackTrace();
	} catch (PersistentStoreException e) {
	    TestLog.debug("ERR: PersistentStoreException occured");
	    e.printStackTrace();
	} catch (InvalidParameterException e) {
	    TestLog.debug("ERR: InvalidParameterException occured");
	    e.printStackTrace();
	} catch (InvalidFilterException e) {
	    TestLog.debug("ERR: InvalidFilterException occured");
	    e.printStackTrace();
	}

	return status;
    }

    public void execute() {
	int listSize = -1;
	int slotNum = 1;
	int slot_0_channel = 0;
	int slot_1_channel = 0;
	int slot_2_channel = 0;
	int userIndex = 0;
	int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
	int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE;
	UserManager userManager = UserManager.getInstance();
	User user = null;
	UserList list = null;
	FavouriteServiceList favServiceList = null;
	FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
	ServiceSelector serviceSelector = new ServiceSelector();
	DVBService service1 = null;
	DVBService service2 = null;
	DVBService service3 = null;
	DVBService service = null;
	DVBServiceList serviceList = null;

	boolean status = false;
	TestLog.debug("Inside FavouriteServiceList TestCase13: execute()");

	try {
	    serviceList = (DVBServiceList) serviceSelector
		.createServiceList(serviceMask);

	    if (serviceList.size() > 2) {
		TestLog.debug("Get service objects");
		service1 = (DVBService) serviceList.elementAt(0);
		service2 = (DVBService) serviceList.elementAt(1);
		service3 = (DVBService) serviceList.elementAt(2);
	    }

	    /* Set the filter value LIST_TYPE_FAVOURITE */
	    favServiceFilter.setFilterType(favouriteListType);

	    /* Get non user from the user list. */
	    list = userManager.getUserList();
	    user = (User) list.elementAt(userIndex);
	    
	    if (user != null) {

		favServiceList = (FavouriteServiceList) user
			.getFavouriteServiceList(favServiceFilter);
		
		/* Create a favourite service list with three services*/ 
		if (service1 != null && service2 != null && service3 != null ) {
		    TestLog.debug("Setting three favourite services");
		    favServiceList.SetFavouriteService(service1);
		    favServiceList.SetFavouriteService(service2);
		    favServiceList.SetFavouriteService(service3);
					user.setFavouriteServiceList(favServiceList);
		    user.commit();
		}

		/* The service list with */
		favServiceList = (FavouriteServiceList) user
		    .getFavouriteServiceList(favServiceFilter);
		
		service = (DVBService) favServiceList.elementAt(0);
		slot_0_channel = service.getServiceChannelNumber();
		service = (DVBService) favServiceList.elementAt(1);
		slot_1_channel = service.getServiceChannelNumber();
		service = (DVBService) favServiceList.elementAt(2);
		slot_2_channel = service.getServiceChannelNumber();
		
		listSize = favServiceList.size();
		/* Reorder favourite service entry. Move the service at slot number zero
		 * to slot number one */
		if (listSize == 3) {
		    favServiceList.SetFavouriteService(service1, slotNum);
					user.setFavouriteServiceList(favServiceList);
		    user.commit();
		}

		favServiceList = (FavouriteServiceList) user
			.getFavouriteServiceList(favServiceFilter);

		/*
		 * Check that service at slot number 0 and slot number 1 are swapped
		 */
		if (favServiceList.size() == listSize) {
		    service = (DVBService) favServiceList.elementAt(0);
		    if(slot_1_channel == service.getServiceChannelNumber()){
			service = (DVBService) favServiceList.elementAt(1);
			if(slot_0_channel == service.getServiceChannelNumber()){
			    service = (DVBService) favServiceList.elementAt(2);
			    if(slot_2_channel == service.getServiceChannelNumber()){
				status = true;
			    }
			}
		    }
		
		}
	    }
	} catch (PersistentStoreException e) {
	    TestLog.debug("ERR: PersistentStoreException occured");
	    e.printStackTrace();
	} catch (InvalidParameterException e) {
	    TestLog.debug("ERR: InvalidParameterException occured");
	    e.printStackTrace();
	} catch (InvalidServiceFilterException e) {
	    TestLog.debug("ERR: InvalidServiceFilterException occured");
	    e.printStackTrace();
	} catch (InvalidServiceException e) {
	    TestLog.debug("ERR: InvalidServiceException occured");
	    e.printStackTrace();
	} catch (IndexOutOfBoundsException e) {
	    TestLog.debug("ERR: IndexOutOfBoundsException occured");
	    e.printStackTrace();
	} catch (NoSuchElementException e) {
	    TestLog.debug("ERR: NoSuchElementException occured");
	    e.printStackTrace();
	} catch (InvalidFilterException e) {
	    TestLog.info("ERR: InvalidFilterException occured");
	}

	if (status == true) {
	    setResult(PASS);
	} else {
	    setResult(FAIL);
	}
    }

    public void unInit() {
	TestLog.debug("Inside FavouriteServiceList TestCase13: unInit()");
    }

}
