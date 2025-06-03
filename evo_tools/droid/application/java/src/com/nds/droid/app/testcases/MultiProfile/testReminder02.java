package com.nds.droid.app.testcases.MultiProfile;

import java.util.NoSuchElementException;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.system.DisplayControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.user.User;
import com.nds.epg.user.UserList;
import com.nds.epg.user.UserManager;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.ReminderListener;
import com.nds.epg.xtvsi.ReminderNotificationType;
import com.nds.epg.xtvsi.rcm.ConflictException;

//Test case for Reminder 
public class testReminder02 extends TestCase implements ReminderListener {

	private ServiceListHelper	serHelperobj 		 = null;
	private EPGServiceList		BATServiceList	 	 = null;
	private EPGServiceList		profileServiceList	 = null;
	private DVBEventList		eventList			 = null;
	private DVBEventFilter 		dvbEventFilter1		 = null;
	private UserList 			userList 			 = null;
	private DVBService 			service1			 = null;
	private DVBService 			service2			 = null;
	private TestCaseParam		testCaseParam		 = null;	
	private boolean 			notificationRecieved = false;
	private DisplayControl 		dispControl			 = null;
	private DVBEvent 			event				 = null;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("Inside init of testReminder02");
		this.testCaseParam = param;
		serHelperobj = new ServiceListHelper();
		try {
			dispControl = SystemManager.getInstance().getDisplayControl();
		} catch (PersistentStoreException e) {
			TestLog.info("PersistentStoreException "+e);
			setResult(FAIL);
		}
		
		return true;
	}

	public void execute() {
		TestLog.info("Inside execute of testReminder02");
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
		TestLog.info("Total number of services " + BATServiceList.size());
		if (BATServiceList.size() <= 0) {
			setResult(FAIL);
		}
		// get particular service from BAT Service List
		int serviceIndex = ParameterExtractor.getIntParamValue(testCaseParam, "SERVICE1_INDEX");
		service1 	 	 = (DVBService) BATServiceList.get(serviceIndex);
		TestLog.info("service1 serviceIndex " + serviceIndex);
		
		serviceIndex = ParameterExtractor.getIntParamValue(testCaseParam, "SERVICE2_INDEX");
		service2 	 = (DVBService) BATServiceList.get(serviceIndex);
		TestLog.info("service2 serviceIndex " + serviceIndex);
		
		try {
			TestLog.info("Service1 Name " + service1.getServiceName());
			TestLog.info("Service2 Name " + service2.getServiceName());
		} catch (InvalidServiceException e1) {
			TestLog.info("Service1 || Service2 InvalidServiceException");
			setResult(FAIL);
		}
		// created event list on the service
		dvbEventFilter1 = (DVBEventFilter) DVBEventFilter.getDVBEventFilter();
		try {
			eventList = (DVBEventList) service1.getServiceEventList(dvbEventFilter1);
			TestLog.info("Total number of events " + eventList.size());
			if (eventList.size() <= 0) {
				setResult(FAIL);
			}
			
			try {
				event = (DVBEvent)ReminderOperartion.getFutureEventForBooking(eventList);
				try {
					// booking event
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
				
				TestLog.info("getEventReminderNotificationTime "+ dispControl.getEventReminderNotificationTime());				
				try{
					// setEventReminderNotificationTime = 25 minutes
					dispControl.setEventReminderNotificationTime(1500);
					try {
						SystemManager.getInstance().setDisplayControl(dispControl);
					} catch (PersistentStoreException e) {
						TestLog.info("PersistentStoreException "+e);
						setResult(FAIL);
					}
				}catch(InvalidParameterException e){
					TestLog.info("InvalidParameterException "+e);
					setResult(FAIL);
				}
				// register reminder listener and wait for sometimes to get reminder notification
				ReminderOperartion.registerReminderListener(this);
				
			} catch (InvalidParameterException e) {
				TestLog.info("InvalidParameterException "+e);
				setResult(FAIL);
			}			
		} catch (InvalidServiceException e) {
			TestLog.info("InvalidServiceException "+e);
			setResult(FAIL);
		} catch (InvalidEventFilterException e) {
			TestLog.info("InvalidEventFilterException "+e);
			setResult(FAIL);
		}
		
		try {
			//get profile service list for grown up
			profileServiceList = serHelperobj.getProfileServiceList(DVBService.USER_ID_2);
		} catch (ObjectNotCreatedException e) {
			TestLog.info("ObjectNotCreatedException "+e);
			setResult(FAIL);
		}
		//add a service into profile list
		if (profileServiceList.add(service2) == false) {
			TestLog.info("Problem in adding service into profileServiceList");			
			setResult(FAIL);
		}

		TestLog.info("Total number of Profile services " +profileServiceList.size());
		
		if (profileServiceList.size() <= 0) {
			setResult(FAIL);
		}

		try {
			//commit the profile service list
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
				//set grown up profile as active user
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
		
		int reminderNotificationTime = dispControl.getEventReminderNotificationTime();
		

		int waitTime = ReminderOperartion.getWaitTime(event);
		TestLog.info("getEventReminderNotificationTime "+ reminderNotificationTime);		
		TestLog.info("Wait Time "+waitTime);
		
		if(waitTime > reminderNotificationTime) {
			waitTime = (waitTime - reminderNotificationTime) * 1000;
		} else{
			waitTime = 60*1000;  // waitTime is 1 minutes
		}
		TestLog.info("Reminder waitTime "+waitTime);
		stall(waitTime+2000);
		
	}

	public void unInit() {
		TestLog.info("Inside unInit of testReminder02");

		if (!notificationRecieved) {
			TestLog.info("No reminder notification Received");
			setResult(PASS);
		}
		try {
			ReminderOperartion.deRegisterReminderListener(this);
			try {
				ReminderOperartion.deleteAllReminders();
			} catch (BookingException e) {
				TestLog.info("BookingException "+e);
				setResult(FAIL);
			}
		} catch (InvalidParameterException e) {
			setResult(FAIL);
		}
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
	}

	public void reminderNotification(EventLocator eventLocator,int notificationType) {
		TestLog.info("<reminderNotification> Received notification type "+ notificationType);
		notificationRecieved = true;		
	}
}
