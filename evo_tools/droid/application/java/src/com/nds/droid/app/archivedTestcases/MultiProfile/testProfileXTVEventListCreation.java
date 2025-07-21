package com.nds.droid.app.testcases.MultiProfile;

import java.util.NoSuchElementException;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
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
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;
import com.nds.epg.xtvsi.rcm.ConflictException;

//Testcase for creating XTV event list
public class testProfileXTVEventListCreation extends TestCase {

	private ServiceListHelper	serHelperobj 		= null;
	private EPGServiceList		BATServiceList	 	= null;
	private EPGServiceList		profileServiceList	= null;
	private XTVEventList		xtvEventList		= null;
	private DVBEventFilter		dvbEventFilter1		= null;
	private XTVManager 			XtvMgrObj			= null;
	private DVBService 			service1			= null;
	private DVBService			service2			= null;
	private DVBEventList 		eventList			= null;
	private UserList 			userList			= null;
	private TestCaseParam 		testCaseParam		= null;
	private int 				serviceIndex		= 0;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("Inside init of testProfileXTVEventListCreation");
		this.testCaseParam = param;
		
		try {
			XtvMgrObj = XTVManager.getInstance();
		} catch (Exception e) {
			TestLog.info("Object not created " + e);
		}
		serHelperobj = new ServiceListHelper();
		
		return true;
	}

	public void execute() {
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
		TestLog.info("Total number of BAT services " +BATServiceList.size());
		if (BATServiceList.size() <= 0) {
			setResult(FAIL);
		}
		// get particular services from BAT Service List
		serviceIndex = ParameterExtractor.getIntParamValue(testCaseParam, "SERV1_INDEX");
		service1 = (DVBService) BATServiceList.get(serviceIndex);
		TestLog.info("service1 serviceIndex "+serviceIndex);

		serviceIndex = ParameterExtractor.getIntParamValue(testCaseParam, "SERV2_INDEX");
		service2 = (DVBService) BATServiceList.get(serviceIndex);
		TestLog.info("service2 serviceIndex "+serviceIndex);
		
		try {
			TestLog.info("service1 name "+service1.getServiceName());
			TestLog.info("service2 name "+service2.getServiceName());
		} catch (InvalidServiceException e) {
			TestLog.info("InvalidParameterException "+e);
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

		try {
			DVBEvent event = (DVBEvent) ReminderOperartion.getFutureEventForBooking(eventList);			
			try {
				ReminderOperartion.addXTVBooking(event, BookingType.REMIND);
			} catch (BookingException e) {
				TestLog.info("BookingException "+e);
				setResult(FAIL);
			} catch (ConflictException e) {
				TestLog.info("ConflictException "+e);
				setResult(FAIL);
			}
			try {
				ReminderOperartion.commit();
			} catch (BookingException e) {
				TestLog.info("BookingException "+e);
				setResult(FAIL);
			}
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException "+e);
			setResult(FAIL);
		}

		/* for service 2 - create event list and booking event*/
		try {
			eventList = (DVBEventList) service2.getServiceEventList(dvbEventFilter1);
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

		try {
			DVBEvent event = (DVBEvent) ReminderOperartion.getFutureEventForBooking(eventList);
			try {
				ReminderOperartion.addXTVBooking(event, BookingType.REMIND);
			} catch (BookingException e) {
				TestLog.info("BookingException "+e);
				setResult(FAIL);
			} catch (ConflictException e) {
				TestLog.info("ConflictException "+e);
				setResult(FAIL);
			}
			try {
				ReminderOperartion.commit();
			} catch (BookingException e) {
				TestLog.info("BookingException "+e);
				setResult(FAIL);
			}
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException "+e);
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
			TestLog.info("after getUserList userList.size "+userList.size());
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

		/* creating XTV event list */
		XTVEventFilter xtvFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
		xtvFilter.setXTVFilterType(XTVFilterType.REMIND);
		
		try {
			xtvEventList = (XTVEventList) XtvMgrObj.getXTVEventList(xtvFilter,XTVSortType.NONE);
			TestLog.info("xtvEventList.size  "+xtvEventList.size());
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException "+e);
			setResult(FAIL);			
		} catch (BookingException e) {
			TestLog.info("BookingException "+e);
			setResult(FAIL);			
		}
		if(xtvEventList.size() <= 0){
			setResult(FAIL);
		}
		/*getting fresh profile service list*/
		try {
			profileServiceList = serHelperobj.getProfileServiceList(DVBService.USER_ID_2);
		} catch (ObjectNotCreatedException e) {
			TestLog.info("ObjectNotCreatedException "+e);
			setResult(FAIL);
		}
		
		/* checking whether xtv event's channel number is same as profile channel */
		for(int i = 0; i < xtvEventList.size(); i++){
			XTVEvent event = (XTVEvent)xtvEventList.elementAt(i);
			int channelNo = event.getEventChannelNumber();
			int channelIndex = profileServiceList.findService(channelNo);
			TestLog.info("XTV EventChannelNumber = "+channelNo+" profileServiceList [channelIndex] "+channelIndex);
			if(channelIndex >= 0){
				TestLog.info("find service");
				setResult(PASS);
				break;
			}else{
				setResult(FAIL);
			}
		}		
		profileServiceList.destroy();
	}
	
	public void unInit() {
		TestLog.info("Inside unInit of testProfileXTVEventListCreation");
		try {
			serHelperobj.removeAllProfileServices();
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
		for(int i = 0; i < xtvEventList.size(); i++){
			XTVEvent event = (XTVEvent)xtvEventList.elementAt(i);
			try {
				XtvMgrObj.cancelXTVEvent(event.getEventLocator(), CancelOption.DELETE);
			} catch (InvalidParameterException e) {
				TestLog.info("InvalidParameterException "+e);				
				setResult(FAIL);
			} catch (BookingException e) {
				TestLog.info("BookingException "+e);				
				setResult(FAIL);
			}
		}		
	}
}
