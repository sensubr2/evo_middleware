package com.nds.droid.app.testcases.favouriteService;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.FavouriteServicesRemover;
import com.nds.droid.app.helper.ParameterExtractor;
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
 *  Note: Run this test cases only if the project supports more then one favourite user!!!!!.
 * 
 *  TestCase6: Retrieve the favourite service list using the
 *  filter LIST_TYPE_FAVOURITE for non super user. Add a service as
 *  favourite when the favourite list is full.
 *  
 *  Pass Scenario: Should get IndexOutOfBoundsException.
 */
public class TestCase6 extends TestCase {

    private TestCaseParam tcp = null;

    public boolean init(String sequenceId, TestCaseParam param) {
	boolean status = false;
	FavouriteServicesRemover removefevServices = new FavouriteServicesRemover();
	TestLog.debug("Inside FavouriteServiceList TestCase6: init()");
	tcp = param;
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

	int maxFavouriteServices = 0; // Maximum favourite services supported
					// for the project
	int totalServiceConfigured; // Total services configured on HeadEnd
	int counter = 0;
	int listSize;
	int emptySlots;
	int userIndex = 0;
	int serviceMask = DVBServiceFilter.SVC_TYPE_ALL_MASK;
	int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE;
	ServiceSelector serviceSelector = new ServiceSelector();
	DVBService service;
	DVBServiceList serviceList = null;
	FavouriteServiceList favServiceList = null;
	FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter
		.getFavouriteServiceListFilter();
	UserManager userManager = UserManager.getInstance();
	User user = null;
	UserList list = null;
	boolean status = true;
	TestLog.debug("Inside FavouriteServiceList TestCase6: execute()");

	maxFavouriteServices = ParameterExtractor.getIntParamValue(tcp,
		"EPGE_NV_MAX_FAV_SERVICES");
	totalServiceConfigured = ParameterExtractor.getIntParamValue(tcp,
		"TOTAL_HEADEND_SERVICES");

	/*
	 * Run the test case only if available services are more then maximum
	 * favourite services.
	 */
	if (totalServiceConfigured > maxFavouriteServices) {
	    try {
		serviceList = (DVBServiceList) serviceSelector
			.createServiceList(serviceMask);

		/* Set the filter value LIST_TYPE_ALL */
		favServiceFilter.setFilterType(favouriteListType);

		list = userManager.getUserList();
		user = (User) list.elementAt(userIndex); // super user

		if (user != null) {

		    favServiceList = (FavouriteServiceList) user
			    .getFavouriteServiceList(favServiceFilter);
		    listSize = favServiceList.size();

		    /* calculate free slots in favourite list */
		    emptySlots = (maxFavouriteServices - listSize);
		    /*
		     * Add maximum number of favourite services possible.
		     */
		    for (counter = 0; (emptySlots > 0)
			    && (counter < totalServiceConfigured); counter++) {
			service = (DVBService) serviceList.elementAt(counter);
			if (!userManager.isFavouriteChannel(user.getID(),
				service)) {
			    favServiceList.SetFavouriteService(service);
			    emptySlots--;
			}
		    }
		    user.commit();
		}

	    } catch (PersistentStoreException e) {
		TestLog.debug("ERR: PersistentStoreException occured");
		status = false;
		e.printStackTrace();
	    } catch (InvalidParameterException e) {
		TestLog.debug("ERR: InvalidParameterException occured");
		status = false;
		e.printStackTrace();
	    } catch (InvalidServiceFilterException e) {
		TestLog.debug("ERR: InvalidServiceFilterException occured");
		status = false;
		e.printStackTrace();
	    } catch (InvalidServiceException e) {
		TestLog.debug("ERR: InvalidServiceException occured");
		status = false;
		e.printStackTrace();
	    } catch (IndexOutOfBoundsException e) {
		TestLog.debug("ERR: IndexOutOfBoundsException occured");
		status = false;
		e.printStackTrace();
	    } catch (NoSuchElementException e) {
		TestLog.debug("ERR: NoSuchElementException occured");
		status = false;
		e.printStackTrace();
	    } catch (InvalidFilterException e) {
		TestLog.info("ERR: InvalidFilterException occured");
		status = false;
		e.printStackTrace();
	    }

	    /*
	     * At this point favourite service list is full. Now add a service
	     * as favourite.
	     */
	    if (status) {
		status = false;
		try {
		    list = userManager.getUserList();
		    user = (User) list.elementAt(userIndex);
		    service = (DVBService) serviceList
			    .elementAt(totalServiceConfigured - 1);
		    favServiceFilter.setFilterType(favouriteListType);
		    favServiceList = (FavouriteServiceList) user
			    .getFavouriteServiceList(favServiceFilter);
		    if (favServiceList.size() == maxFavouriteServices) {
			favServiceList.SetFavouriteService(service);
		    } else {
			TestLog.debug("Still empty slots avaialble");
		    }
		} catch (InvalidServiceException e) {
		    TestLog.debug("ERR: InvalidServiceException occured");
		    e.printStackTrace();
		} catch (InvalidFilterException e) {
		    TestLog.debug("ERR: InvalidServiceFilterException occured");
		    e.printStackTrace();
		} catch (IndexOutOfBoundsException e) {
		    TestLog.info("IndexOutOfBoundsException occured");
		    status = true;
		} catch (PersistentStoreException e) {
		    TestLog.info("PersistentStoreException occured");
		    e.printStackTrace();
		} catch (InvalidParameterException e) {
		    TestLog.info("InvalidParameterException occured");
		    e.printStackTrace();
		}
	    }
	} else {
	    TestLog.info("This test case not executed, "
		    + "number of favourites services"
		    + " slots are more then services available on HeadEnd");
	}

	if (status == true) {
	    setResult(PASS);
	} else {
	    setResult(FAIL);
	}
    }

    public void unInit() {
	TestLog.debug("Inside FavouriteServiceList TestCase6: unInit()");
	tcp = null;
    }

}
