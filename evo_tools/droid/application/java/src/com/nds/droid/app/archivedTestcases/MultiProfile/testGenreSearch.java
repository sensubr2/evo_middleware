package com.nds.droid.app.testcases.MultiProfile;

import java.util.NoSuchElementException;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.search.SearchException;
import com.nds.epg.search.SearchFilter;
import com.nds.epg.search.SearchList;
import com.nds.epg.search.SearchListener;
import com.nds.epg.search.SearchManager;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.user.User;
import com.nds.epg.user.UserList;
import com.nds.epg.user.UserManager;

//Testcase for Genere search
public class testGenreSearch extends TestCase implements SearchListener {

	private ServiceListHelper	serHelperobj 		= null;
	private EPGServiceList		BATServiceList	 	= null;
	private EPGServiceList		profileServiceList	= null;
	private DVBService 			service1			= null;
	private DVBService			service2			= null;
	private SearchList		    GenereEventlist		= null;	
	private UserList			userList			= null;
	private TestCaseParam 		testCaseParam		= null;
	private DVBEventFilter		dvbEventFilter1		= null;
	private DVBEventList 		eventList			= null;
	

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("Inside init of testGenreSearch");
		serHelperobj = new ServiceListHelper();
		this.testCaseParam = param;
		
		return true;
	}

	public void execute() {
		TestLog.info("Inside execute of testGenreSearch");
		// Creating BAT Service List
		try {
			BATServiceList = serHelperobj.getServiceListWithAllServices();
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException "+e);			
			setResult(FAIL);
		} catch (ObjectNotCreatedException e) {
			TestLog.info("ObjectNotCreatedException "+e);			
			setResult(FAIL);
		}

		if (BATServiceList.size() > 0) {
			// get particular services from BAT Service List
			int service1_index = ParameterExtractor.getIntParamValue(testCaseParam, "SERVICE1_INDEX");
			service1 = (DVBService) BATServiceList.get(service1_index);
			TestLog.info("service1_index " + service1_index);
			
			int service2_index = ParameterExtractor.getIntParamValue(testCaseParam, "SERVICE2_INDEX");
			service2 = (DVBService) BATServiceList.get(service2_index);
			TestLog.info("service2_index " + service2_index);

			try {
				TestLog.info("Service1 -> " + service1.getServiceName());
				TestLog.info("Service2 -> " + service2.getServiceName());
			} catch (InvalidServiceException e1) {
				TestLog.info("InvalidServiceException "+e1);
				setResult(FAIL);
			}
			
			dvbEventFilter1 = (DVBEventFilter) DVBEventFilter.getDVBEventFilter();
			/* for service 1 - create event list and booking event*/
			try {
				eventList = (DVBEventList) service1.getServiceEventList(dvbEventFilter1);
			} catch (InvalidServiceException e) {
				TestLog.info("InvalidServiceException "+e);			
				setResult(FAIL);
			} catch (InvalidEventFilterException e) {
				TestLog.info("InvalidEventFilterException "+e);			
				setResult(FAIL);
			}
			TestLog.info("eventList.size() "+eventList.size());
			if (eventList.size() <= 0) {
				setResult(FAIL);
			}
			
			/* setting profile service and active user. */
			try {
				profileServiceList = serHelperobj.getProfileServiceList(DVBService.USER_ID_2);
			} catch (ObjectNotCreatedException e) {
				TestLog.info("ObjectNotCreatedException "+e);	
				setResult(FAIL);
			}
			if (profileServiceList.add(service1) == false) {
				TestLog.info("Problem in adding service into profileServiceList");
				setResult(FAIL);
			}
			TestLog.info("Total number of Profile services " +profileServiceList.size());
			
			if (profileServiceList.size() <= 0) {
				setResult(FAIL);
			}

			try {
				// commit a profile service list
				PersistentStoreManager.getInstance().commit(EPGServiceList.LIST_CATEGORY_PROFILE_SERVICES);
			} catch (PersistentStoreException e) {
				TestLog.info("PersistentStoreException "+e);	
				setResult(FAIL);
			} catch (InvalidParameterException e) {
				TestLog.info("InvalidParameterException "+e);	
				setResult(FAIL);
			}
			profileServiceList.destroy();
	
			try {
				userList = UserManager.getInstance().getUserList();
			} catch (PersistentStoreException e) {
				TestLog.info("PersistentStoreException "+e);	
				setResult(FAIL);
			}

			if (userList.size() >= 2) {
				try {
					UserManager.getInstance().setActiveUser((User) userList.elementAt(1));
				} catch (NoSuchElementException e) {
					TestLog.info("NoSuchElementException "+e);	
					setResult(FAIL);
				} catch (InvalidParameterException e) {
					TestLog.info("InvalidParameterException "+e);	
					setResult(FAIL);
				} catch (PersistentStoreException e) {
					TestLog.info("PersistentStoreException "+e);	
					setResult(FAIL);
				}
			} else {
				setResult(FAIL);
			}
			try {
				//register Search listener and wait for sometimes to get notification to get genre event list
				SearchManager.getInstance().registerSearchListener(this);
				TestLog.info("after registerSearchListener");
			} catch (InvalidParameterException e) {
				TestLog.info("InvalidParameterException "+e);	
			}
			try {
				// start search 
				SearchFilter searchFilter = SearchFilter.getSearchFilter(SearchFilter.SEARCH_TYPE_GENRE);
				TestLog.info("after getSearchFilter");
				try {
					SearchManager.getInstance().startSearch(searchFilter);
					TestLog.info("after startSearch");					
					/*Notification time 10 seconds */
					stall(10000);
				} catch (SearchException e) {
					TestLog.info("SearchException "+e);	
					setResult(FAIL);
				}
			} catch (InvalidParameterException e) {
				TestLog.info("InvalidParameterException "+e);	
				setResult(FAIL);
			}
		}
	}

	public void searchStatus(byte status) {
		TestLog.info("<searchStatus>status "+status);
		/*getting fresh profile service list*/
		try {
			profileServiceList = serHelperobj.getProfileServiceList(DVBService.USER_ID_2);
		} catch (ObjectNotCreatedException e) {
			TestLog.info("ObjectNotCreatedException "+e);	
			setResult(FAIL);
		}		
		if (status == SearchListener.SEARCH_STATUS_SUCCESS) {
			TestLog.info("status == SearchListener.SEARCH_STATUS_SUCCESS");
			try {
				GenereEventlist = (SearchList) SearchManager.getInstance().getEventList();
				TestLog.info("after getEventList::GenereEventlist size: "+ GenereEventlist.size());				
				if(GenereEventlist.size() <= 0){
					setResult(FAIL);
				}
				
				/* checking whether GenereEventlist event's channel number is same as profile channel */
				for (int i = 0; i < GenereEventlist.size(); i++) {
					DVBEvent event = (DVBEvent) GenereEventlist.elementAt(i);
					try {
						int index = profileServiceList.findService(event.getSerivce());
						TestLog.info("Service Index "+index);
						if (index == -1) {
							TestLog.info("index < 0 "+index);							
							setResult(FAIL);
							break;
						} else {
							TestLog.info("find service "+index);
							setResult(PASS);
						}
					} catch (InvalidServiceException e) {
						TestLog.info("InvalidServiceException "+e);	
						setResult(FAIL);
						break;
					}
				}
			} catch (SearchException e) {
				TestLog.info("SearchException "+e);	
				setResult(FAIL);
			}
			profileServiceList.destroy();
			try {
				SearchManager.getInstance().stopSearch();
			} catch (SearchException e) {
				TestLog.info("SearchException "+e);	
				setResult(FAIL);
			}
		} else {
			TestLog.info("Not getting notification of searchStatus "+status);
			setResult(FAIL);
		}
	}

	public void unInit() {
		try {
			serHelperobj.removeAllProfileServices();
			try {
				profileServiceList.destroy();
				profileServiceList = serHelperobj.getProfileServiceList(DVBService.USER_ID_2);
				TestLog.info("after removeAllProfileServices : profileServiceList. size:"+ profileServiceList.size());
			} catch (ObjectNotCreatedException e) {
				TestLog.info("ObjectNotCreatedException "+e);	
				setResult(FAIL);
			}
			profileServiceList.destroy();
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException "+e);	
			setResult(FAIL);
		} catch (ObjectNotCreatedException e) {
			TestLog.info("ObjectNotCreatedException "+e);	
			setResult(FAIL);
		} catch (PersistentStoreException e) {
			TestLog.info("PersistentStoreException "+e);	
			setResult(FAIL);
		}
		try {
			SearchManager.getInstance().deRegisterSearchListener(this);
			TestLog.info("after deRegisterSearchListener");
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException "+e);	
			setResult(FAIL);
		}		
		if (userList.size() >= 2) {
			try {
				UserManager.getInstance().setActiveUser((User) userList.elementAt(0));			
			} catch (NoSuchElementException e) {
				TestLog.info("NoSuchElementException "+e);	
				setResult(FAIL);
			} catch (InvalidParameterException e) {
				TestLog.info("InvalidParameterException "+e);	
				setResult(FAIL);
			} catch (PersistentStoreException e) {
				TestLog.info("PersistentStoreException "+e);	
				setResult(FAIL);
			}
		} else {
			setResult(FAIL);
		}
	}
}
