package com.nds.droid.app.testcases.favouriteService;

import java.util.NoSuchElementException;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.user.FavouriteServiceList;
import com.nds.epg.user.FavouriteServiceListFilter;
import com.nds.epg.user.InvalidFilterException;
import com.nds.epg.user.SuperUser;
import com.nds.epg.user.UserManager;

/* 
 *  TestCase30: Retrieve the favourite service list using the
 *  filter LIST_TYPE_FAVOURITE for super user.
 *  Remove all services from list.
 *  Pass scenario: API removeAll() should remove all services.
 */
public class TestCase30 extends TestCase {

    public boolean init(String sequenceId, TestCaseParam param) {
	TestLog.debug("Inside FavouriteServiceList TestCase30: init()");
	return true;
    }

    public void execute() {
	int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE;
	int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
	boolean status = false;
	DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter
		.getDVBServiceFilter();

	UserManager userManager = UserManager.getInstance();
	SuperUser user = null;
	FavouriteServiceList favServiceList = null;
	FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter
		.getFavouriteServiceListFilter();
	DVBService service = null;
	DVBService service2 = null;
	ServiceList serviceList = null;

	TestLog.debug("Inside FavouriteServiceList TestCase30: execute()");

	try {
	    user = userManager.getSuperUser();

	    serviceFilter.setDVBServiceTypeMask(serviceMask);
	    serviceList = SIManager.getInstance().getServiceList(serviceFilter);
	    if (serviceList.size() >= 2) {
		service = (DVBService) serviceList.next();
		service2 = (DVBService) serviceList.next();

		/*
		 * Add some services to user list
		 */
		if (user != null) {
		    favServiceFilter.setFilterType(favouriteListType);
		    favServiceList = (FavouriteServiceList) user
			    .getAllFavouriteServiceList(favServiceFilter);
		    favServiceList.SetFavouriteService(service);
		    favServiceList.SetFavouriteService(service2);
					user.setFavouriteServiceList(favServiceList);
		    user.commit();
		}
		/* remove all services from list */
		favServiceList = (FavouriteServiceList) user
			.getAllFavouriteServiceList(favServiceFilter);

		if (favServiceList.size() > 0) {
		    favServiceList.removeAll();
					user.setFavouriteServiceList(favServiceList);
		    user.commit();
		}

		favServiceList = (FavouriteServiceList) user
			.getAllFavouriteServiceList(favServiceFilter);

		/*
		 * If favourite service list size is zero mark test cases as
		 * pass
		 */
		if (favServiceList.size() == 0) {
		    status = true;
		}
	    } else {
		TestLog.info("Insufficent services");
		status = true;
	    }
	} catch (PersistentStoreException e) {
	    TestLog.debug("ERR: PersistentStoreException occured");
	    e.printStackTrace();
	} catch (InvalidParameterException e) {
	    TestLog.debug("ERR: InvalidParameterException occured");
	    e.printStackTrace();
	} catch (IndexOutOfBoundsException e) {
	    TestLog.debug("ERR: IndexOutOfBoundsException occured");
	    e.printStackTrace();
	} catch (NoSuchElementException e) {
	    TestLog.debug("ERR: NoSuchElementException occured");
	} catch (InvalidFilterException e) {
	    TestLog.info("InvalidFilterException occured");
	    e.printStackTrace();
	} catch (InvalidServiceFilterException e) {
	    TestLog.debug("ERR: InvalidServiceFilterException occured");
	    e.printStackTrace();
	} catch (InvalidServiceException e) {
	    TestLog.debug("ERR: InvalidServiceException occured");
	    e.printStackTrace();
	}

	if (status == true) {
	    setResult(PASS);
	} else {
	    setResult(FAIL);
	}
    }

    public void unInit() {
	TestLog.debug("Inside FavouriteServiceList TestCase30: unInit()");
    }
}
