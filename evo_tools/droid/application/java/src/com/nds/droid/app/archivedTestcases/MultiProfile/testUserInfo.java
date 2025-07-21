package com.nds.droid.app.testcases.MultiProfile;

import java.util.NoSuchElementException;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.user.FavouriteServiceList;
import com.nds.epg.user.FavouriteServiceListFilter;
import com.nds.epg.user.InvalidFilterException;
import com.nds.epg.user.User;
import com.nds.epg.user.UserList;
import com.nds.epg.user.UserManager;

public class testUserInfo extends TestCase {

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = true;
		TestLog.info("Inside testUserInfo: init()");
		return status;
	}

	public void execute() {
		boolean status = true;
		TestLog.info("Inside testUserInfo: execute()");

		ServiceListHelper servListHelper = new ServiceListHelper();
		EPGServiceList profileServListUser2 = null;

		try {
			profileServListUser2 = servListHelper.getProfileServiceList(DVBService.USER_ID_2);
		} catch (IllegalArgumentException e1) {
			TestLog.info("ERR: getProfileServiceList - IllegalArgumentException");
			e1.printStackTrace();
		} catch (ObjectNotCreatedException e1) {
			TestLog.info("ERR: getProfileServiceList - ObjectNotCreatedException");
			e1.printStackTrace();
		}

		/* Get the full service list */
		EPGServiceList fullServList = null;
		try {
			fullServList = servListHelper.getServiceListWithAllServices();
		} catch (InvalidParameterException e) {
			TestLog.info("ERR: getServiceListWithAllServices InvalidParameterException");
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {
			TestLog.info("ERR: getServiceListWithAllServices ObjectNotCreatedException");
			e.printStackTrace();
		}

		Service service;
		int userInfo = -1;

		service = (Service)fullServList.get(3);
		userInfo = service.getUserInfo();

		UserList list = null;
		UserManager userManager = UserManager.getInstance();
		User user1 = null;
		FavouriteServiceList favServiceList = null;
		FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter
		.getFavouriteServiceListFilter();
		
		if(userInfo != 0x80) {
			status = false;
			TestLog.info("ERR: userInfo for service is "+ userInfo);
		} else {
			/* Add service to profile service list */
			status   = profileServListUser2.add((Object)service);
			TestLog.info("Status after add service is "+ status);
			if(status == true) {
				try {
					PersistentStoreManager.getInstance().
						commit(EPGServiceList.LIST_CATEGORY_PROFILE_SERVICES);
				} catch (PersistentStoreException e) {
					TestLog.info("ERR: commit PersistentStoreException");
					e.printStackTrace();
					status = false;
				} catch (InvalidParameterException e) {
					TestLog.info("ERR: commit InvalidParameterException");
					e.printStackTrace();
					status = false;
				}
				service = (Service) fullServList.get(3);
				userInfo = service.getUserInfo();
				if(userInfo != 0x280) {
					status = false;
					TestLog.info("ERR: userInfo after add is "+ userInfo);
				} else {
					try {
						list = userManager.getUserList();
					} catch (PersistentStoreException e1) {
						TestLog.info("ERR: getUserList PersistentStoreException");
						e1.printStackTrace();
					}
					user1 = (User) list.elementAt(0);
					try {
						favServiceFilter.setFilterType(FavouriteServiceListFilter.LIST_TYPE_FAVOURITE);
					} catch (InvalidParameterException e1) {
						// TODO Auto-generated catch block
						e1.printStackTrace();
					}
					try {
						favServiceList = (FavouriteServiceList) user1
						.getFavouriteServiceList(favServiceFilter);
					} catch (PersistentStoreException e1) {
						// TODO Auto-generated catch block
						e1.printStackTrace();
					} catch (InvalidParameterException e1) {
						// TODO Auto-generated catch block
						e1.printStackTrace();
					}
				    try {
				    	/* Set service as favorite service */
						favServiceList.SetFavouriteService(service);
					} catch (IndexOutOfBoundsException e1) {
						// TODO Auto-generated catch block
						e1.printStackTrace();
					} catch (InvalidServiceException e1) {
						// TODO Auto-generated catch block
						e1.printStackTrace();
					} catch (InvalidFilterException e1) {
						// TODO Auto-generated catch block
						e1.printStackTrace();
					}
					try {
						user1.setFavouriteServiceList(favServiceList);
					} catch (InvalidParameterException e1) {
						// TODO Auto-generated catch block
						e1.printStackTrace();
					} catch (InvalidFilterException e1) {
						// TODO Auto-generated catch block
						e1.printStackTrace();
					}
				    try {
						user1.commit();
					} catch (InvalidParameterException e1) {
						// TODO Auto-generated catch block
						e1.printStackTrace();
					} catch (PersistentStoreException e1) {
						// TODO Auto-generated catch block
						e1.printStackTrace();
					}
					service = (Service) fullServList.get(3);
					userInfo = service.getUserInfo();
					if(userInfo != 0x282) {
						status = false;
						TestLog.info("ERR: userInfo after adding fav is "+ userInfo);
					}
					
					EPGServiceList blockedServiceList = null;
					try {
						/* Add service to blocked list */
						blockedServiceList = servListHelper.getBlockedServiceList();
					} catch (InvalidParameterException e1) {
						// TODO Auto-generated catch block
						e1.printStackTrace();
					} catch (ObjectNotCreatedException e1) {
						// TODO Auto-generated catch block
						e1.printStackTrace();
					}
					
					blockedServiceList.add((Object)service);
					service = (Service) fullServList.get(3);
					try {
						PersistentStoreManager.getInstance().
						commit(EPGServiceList.LIST_CATEGORY_BLOCK);
					} catch (PersistentStoreException e1) {
						// TODO Auto-generated catch block
						e1.printStackTrace();
					} catch (InvalidParameterException e1) {
						// TODO Auto-generated catch block
						e1.printStackTrace();
					}
					userInfo = service.getUserInfo();
					if(userInfo != 0x283) {
						status = false;
						TestLog.info("ERR: userInfo after adding block is "+ userInfo);
					}
					
					/* Remove service from profile service list */
					status = profileServListUser2.remove((Object)service);
					if(status == true) {
						try {
							PersistentStoreManager.getInstance().
								commit(EPGServiceList.LIST_CATEGORY_PROFILE_SERVICES);
						} catch (PersistentStoreException e) {
							TestLog.info("ERR: commit PersistentStoreException");
							e.printStackTrace();
							status = false;
						} catch (InvalidParameterException e) {
							TestLog.info("ERR: commit InvalidParameterException");
							e.printStackTrace();
							status = false;
						}
						service = (Service) fullServList.get(3);
						userInfo = service.getUserInfo();
						if(userInfo != 0x83) {
							status = false;
							TestLog.info("ERR: userInfo after remove is "+ userInfo);
						} else {
							/* Remove service from blcked list */
							blockedServiceList.remove((Object)service);
							try {
								PersistentStoreManager.getInstance().
								commit(EPGServiceList.LIST_CATEGORY_BLOCK);
							} catch (PersistentStoreException e) {
								// TODO Auto-generated catch block
								e.printStackTrace();
							} catch (InvalidParameterException e) {
								// TODO Auto-generated catch block
								e.printStackTrace();
							}
							service = (Service) fullServList.get(3);
							userInfo = service.getUserInfo();
							if(userInfo != 0x82) {
								status = false;
								TestLog.info("ERR: userInfo after removing block is "+ userInfo);
							}
							try {
								/* Remove service from fav list */
								favServiceList.remove(service);
							} catch (NoSuchElementException e) {
								// TODO Auto-generated catch block
								e.printStackTrace();
							} catch (InvalidFilterException e) {
								// TODO Auto-generated catch block
								e.printStackTrace();
							}
						    try {
								user1.commit();
							} catch (InvalidParameterException e1) {
								// TODO Auto-generated catch block
								e1.printStackTrace();
							} catch (PersistentStoreException e1) {
								// TODO Auto-generated catch block
								e1.printStackTrace();
							}							
							service = (Service) fullServList.get(3);
							userInfo = service.getUserInfo();
							if(userInfo != 0x80) {
								status = false;
								TestLog.info("ERR: userInfo after removing fav is "+ userInfo);
							}
						}
					} else {
						TestLog.info("ERR: Remove failed ");
					}
				}
			} else {
				TestLog.info("ERR: Add failed ");
			}
		}

		if(status == true) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

		profileServListUser2.destroy();
		fullServList.destroy();
	}

	public void unInit() {
		TestLog.info("Inside testIsServicePresentInProfileServiceList: unInit()");
		ServiceListHelper servListHelper = new ServiceListHelper();
		try {
			servListHelper.removeAllProfileServices();
		} catch (InvalidParameterException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		} catch (PersistentStoreException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
	}

}
