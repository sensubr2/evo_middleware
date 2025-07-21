package com.nds.droid.app.testcases.favouriteService;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.FavouriteServicesRemover;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.user.FavouriteServiceList;
import com.nds.epg.user.FavouriteServiceListFilter;
import com.nds.epg.user.InvalidFilterException;
import com.nds.epg.user.SuperUser;
import com.nds.epg.user.User;
import com.nds.epg.user.UserList;
import com.nds.epg.user.UserManager;

/* 
 *  TestCase27: Retrieve the favourite service list using the
 *  filter LIST_TYPE_ALL for super user.
 *  Remove a service from list.
 *  Pass scenario: API remove(slotNum) it should remove all  occurrences of
 *  the service from the list.
 */
public class TestCase27 extends TestCase {

    public boolean init(String sequenceId, TestCaseParam param) {
	boolean status = false;
	FavouriteServicesRemover removefevServices = new FavouriteServicesRemover();

	TestLog.debug("Inside FavouriteServiceList TestCase27: init()");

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

	int userIndex = 1;
	int slotNum = 0;
	int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
	int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_ALL;
	UserManager userManager = UserManager.getInstance();
	SuperUser superUser = null;
	User user = null;
	UserList list = null;
	FavouriteServiceList favServiceList = null;
	FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter
		.getFavouriteServiceListFilter();
	DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter
		.getDVBServiceFilter();
	DVBService service;
	boolean status = false;

	TestLog.debug("Inside FavouriteServiceList TestCase27: execute()");

	try {
	    serviceFilter.setDVBServiceTypeMask(serviceMask);
	    service = (DVBService) SIManager.getInstance().getService(
		    serviceFilter);

	    superUser = userManager.getSuperUser();
	    list = userManager.getUserList();

	    if (list.size() > 1) {
		user = (User) list.elementAt(userIndex);
	    }

	    /*
	     * Set favServiceFilter as LIST_TYPE_FAVOURITE and create favourite
	     * service list with a single service for user.
	     */

	    if (user != null) {
		favServiceFilter
			.setFilterType(FavouriteServiceListFilter.LIST_TYPE_FAVOURITE);
		favServiceList = (FavouriteServiceList) user
			.getFavouriteServiceList(favServiceFilter);
		TestLog.debug("Adding a service as favourite to the user2");
		favServiceList.SetFavouriteService(service);
				user.setFavouriteServiceList(favServiceList);
		user.commit();
	    }

	    /*
	     * Set favServiceFilter as LIST_TYPE_ALL. Remove a service using
	     * remove(Service service) as a super user
	     */
	    if (superUser != null) {
		/* Set the filter value */
		favServiceFilter.setFilterType(favouriteListType);
		favServiceList = (FavouriteServiceList) superUser
			.getAllFavouriteServiceList(favServiceFilter);

		if (favServiceList.size() > 0) {
		    TestLog.debug("Removing the service at slot num: "
			    + slotNum);
		    favServiceList.remove(slotNum);
					superUser.setFavouriteServiceList(favServiceList);
		    superUser.commit();
		}
	    }

	    /*
	     * If the service is removed from the non super user list then mark
	     * the test case as pass
	     */
	    if (!userManager.isFavouriteChannel(superUser.getID(), service)) {
		TestLog.debug("Service is not a favourite service for super user");
		if (user != null) {
		    if (!userManager.isFavouriteChannel(user.getID(), service)) {
			status = true;
		    }
		} else {
		    status = true;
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
	    TestLog.info("InvalidFilterException occured");
	}

	if (status == true) {
	    setResult(PASS);
	} else {
	    setResult(FAIL);
	}
    }

    public void unInit() {
	TestLog.debug("Inside FavouriteServiceList TestCase27: unInit()");
    }
}
