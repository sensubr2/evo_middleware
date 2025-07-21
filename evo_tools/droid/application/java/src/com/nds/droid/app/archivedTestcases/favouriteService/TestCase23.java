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
 *  TestCase23: Retrieve the favourite service list using the
 *  filter LIST_TYPE_FAVOURITE for super user.
 *  Remove a service from list.
 *  Pass scenario: API remove(service) should remove the service.
 */
public class TestCase23 extends TestCase {

	boolean status = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean retValue = false;
		FavouriteServicesRemover removefevServices = new FavouriteServicesRemover();

		TestLog.debug("Inside FavouriteServiceList TestCase23: init()");

		try {
			retValue = removefevServices.removeAllFavouriteServices();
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

		return retValue;
	}

	public void execute() {

		int userIndex = 1;
		int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
		int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE;
		UserManager userManager = UserManager.getInstance();
		SuperUser superUser = null;
		User user = null;
		UserList userList = null;
		FavouriteServiceList favServiceList = null;
		FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter
				.getFavouriteServiceListFilter();
		DVBService service;
		DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter
				.getDVBServiceFilter();

		TestLog.debug("Inside FavouriteServiceList TestCase23: execute()");

		try {
			serviceFilter.setDVBServiceTypeMask(serviceMask);
			service = (DVBService) SIManager.getInstance().getService(
					serviceFilter);

			superUser = userManager.getSuperUser();
			userList = userManager.getUserList();
			if ((userList.size() > 1) && (userList != null)) {
				user = (User) userList.elementAt(userIndex);/*
															 * get the user at
															 * index 1
															 */
			}

			/*
			 * Set favServiceFilter as LIST_TYPE_FAVOURITE and create favourite
			 * service list with a single service.
			 */
			if (superUser != null) {
				favServiceFilter.setFilterType(favouriteListType);
				favServiceList = (FavouriteServiceList) superUser
						.getAllFavouriteServiceList(favServiceFilter);
				TestLog.debug("Add a service as favourite to Superuser");
				favServiceList.SetFavouriteService(service);
				superUser.setFavouriteServiceList(favServiceList);
				superUser.commit();
			}

			if (user != null) {
				favServiceList = (FavouriteServiceList) user
						.getFavouriteServiceList(favServiceFilter);
				TestLog.debug("Add a service as favourite to non super user");
				favServiceList.SetFavouriteService(service);
				user.setFavouriteServiceList(favServiceList);
				user.commit();
			}

			/*
			 * Set favServiceFilter as LIST_TYPE_FAVOURITE. Remove a service
			 * using remove(Service service)
			 */
			if (superUser != null) {
				/* Set the filter value */
				favServiceList = (FavouriteServiceList) superUser
						.getFavouriteServiceList(favServiceFilter); /*
																	 * get
																	 * favourite
																	 * list of
																	 * only
																	 * super
																	 * user
																	 */

				TestLog.debug("Favourite list size:" + favServiceList.size());
				if (favServiceList.size() > 0) {
					favServiceList.remove(service);
					superUser.setFavouriteServiceList(favServiceList);
					superUser.commit();
				}
			}

			if (!userManager.isFavouriteChannel(superUser.getID(), service)) {
				TestLog
						.debug("Service is not a favourite service for superuser");
				if (user != null) {
					if (userManager.isFavouriteChannel(user.getID(), service)) {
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
	}

	public void unInit() {
		TestLog.debug("Inside FavouriteServiceList TestCase23: unInit()");

		FavouriteServicesRemover removefevServices = new FavouriteServicesRemover();

		TestLog.debug("Inside FavouriteServiceList TestCase23: uninit()");

		if (status == true) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

		try {
			removefevServices.removeAllFavouriteServices();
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
	}
}
