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
import com.nds.epg.user.User;
import com.nds.epg.user.UserList;
import com.nds.epg.user.UserManager;

/* 
 *  TestCase29: Retrieve the favourite service list using the
 *  filter LIST_TYPE_FAVOURITE for non super user.
 *  Remove all services from list.
 *  Pass scenario: API removeAll() should remove all services.
 */
public class TestCase29 extends TestCase {

    public boolean init(String sequenceId, TestCaseParam param) {
	TestLog.debug("Inside FavouriteServiceList TestCase29: init()");
	return true;
    }

    public void execute() {
	int userIndex = 0;
	int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE;
	int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
	boolean status = false;
	UserManager userManager = UserManager.getInstance();
	User user1 = null;
	User user2 = null;
	UserList list = null;
	FavouriteServiceList favServiceList = null;
	FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter
		.getFavouriteServiceListFilter();
	DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter
		.getDVBServiceFilter();
	DVBService service1 = null;
	DVBService service2 = null;
	ServiceList serviceList = null;

	TestLog.debug("Inside FavouriteServiceList TestCase29: execute()");

	try {
	    list = userManager.getUserList();
	    user1 = (User) list.elementAt(userIndex);

	    if (list.size() > 1) {
		user2 = (User) list.elementAt(userIndex + 1);
	    }

	    serviceFilter.setDVBServiceTypeMask(serviceMask);
	    serviceList = SIManager.getInstance().getServiceList(serviceFilter);

	    if (serviceList.size() >= 2) {
		service1 = (DVBService) serviceList.next();
		service2 = (DVBService) serviceList.next();

		/*
		 * Add some services to user list
		 */
		favServiceFilter.setFilterType(favouriteListType);
		if (user1 != null) {
		    TestLog
			    .debug("Adding few services to user1 favourite list");
		    favServiceList = (FavouriteServiceList) user1
			    .getFavouriteServiceList(favServiceFilter);
		    favServiceList.SetFavouriteService(service1);
		    favServiceList.SetFavouriteService(service2);
					user1.setFavouriteServiceList(favServiceList);
		    user1.commit();
		}

		if (user2 != null) {
		    TestLog.debug("Adding a services to user2 favourite list");
		    favServiceList = (FavouriteServiceList) user2
			    .getFavouriteServiceList(favServiceFilter);
		    favServiceList.SetFavouriteService(service1);
					user2.setFavouriteServiceList(favServiceList);
		    user2.commit();
		}
		/* remove all services from list */
		if (user1 != null) {
		    favServiceList = (FavouriteServiceList) user1
			    .getFavouriteServiceList(favServiceFilter);

		    TestLog.debug("Removing all favourite services for user1");

		    if (favServiceList.size() > 0) {
			favServiceList.removeAll();
						user1.setFavouriteServiceList(favServiceList);
			user1.commit();
		    }
		}

		favServiceList = (FavouriteServiceList) user1
			.getFavouriteServiceList(favServiceFilter);

		/*
		 * If favourite service list size is zero for user1 mark test
		 * cases as pass. If multiuser is supported, make sure that the
		 * other user favourite service is not getting deleted.
		 */
		if (favServiceList.size() == 0) {
		    TestLog.debug("User1 doesn't have any favourite services");
		    if (user2 != null) {
			if (userManager.isFavouriteChannel(user2.getID(),
				service1)) {
			    status = true;
			}
		    } else {
			status = true;
		    }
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
	TestLog.debug("Inside FavouriteServiceList TestCase29: unInit()");
    }
}
