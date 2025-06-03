/*****************************************************************************
 *  Copyright (c) 2009  :  CISCO Video Technologies Pvt. Ltd. 
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  EPG Engine DROID
 *  Task/Module Name   		:  SkippedChannel
 *  File Name               :  SkipChannel_007_BookEventForReminderOrAutoTuneAddSameInSkipList
 *  Author                  :  Asif Kamal
 *
 *****************************************************************************
 */


package com.nds.droid.app.testcases.SkippedChannel;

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
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.ReminderListener;
import com.nds.epg.xtvsi.ReminderNotificationType;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;

/*
 *book an event for reminder/auto-tune-reminder, then add the same service in the "skip services list", check for notifcation.
 *
 * Steps
 * :::::::::::::::::::::::::::::::::::::::::::::::
 * book event for reminder/auto-tune
 * receive booked notification
 * remove all skip services
 * add same service to skip list
 * create skip list
 * receive reminder notification
 * pass the testcase if reminder notification comes
 * ::::::::::::::::::::::::::::::::::::::::::::::::
 */

public class SkipChannel_007_BookEventForReminderOrAutoTuneAddSameInSkipList extends TestCase
	implements XTVEventListener, ReminderListener {

	private String testCaseName = "SkipChannel_007_BookEventForReminderOrAutoTuneAddSameInSkipList";
	ServiceListHelper serviceListHelper = null;
	TestCaseParam tcp = null;
	EPGServiceList dvbServiceList = null;
	DVBService dvbService = null;
	DVBEventFilter dvbEventFilter = null;
	DVBEventList dvbEventList = null;
	DVBEvent dvbEvent = null;
	DVBService serviceForSkipMatch = null;
    EPGServiceList epgSkippedServiceList = null;
	private boolean bookedForReminder = false;
	private boolean result = false;
	private int reminderAutoTune = 0;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
		.debug(testCaseName + "  init() : Start ");
		tcp = param;
		int index =0;
		boolean status = false;
		try {
			reminderAutoTune = ParameterExtractor
								.getIntParamValue(tcp, "reminderAuto");
			TestLog
			.info("reminderAutoTune value is : "+reminderAutoTune);
			serviceListHelper = new ServiceListHelper();
			dvbServiceList =  serviceListHelper
								.getServiceListWithAllServices();
			if((dvbServiceList != null)
					&& (dvbServiceList.size() > SkippedChannelSuite.ZERO_VALUE_MASK)) {
				TestLog
				.info("dvbServiceList size is : "+dvbServiceList.size());
				index = dvbServiceList
						.findService(ParameterExtractor.getIntParamValue(tcp, "serviceChannel"));
				TestLog
				.info("index value is : "+index);
				dvbService = (DVBService) dvbServiceList
							.get(index);
				TestLog
				.info("dvbService channel no  : "+dvbService.getServiceChannelNumber());
				dvbEventFilter = (DVBEventFilter) DVBEventFilter
									.getDVBEventFilter();
				dvbEventFilter
					.setEventFilterMaxEvent(DVBEventFilter.EVT_DEFAULT_MAX_EVENTS);
				if(dvbService != null) {
					dvbEventList = (DVBEventList) dvbService
									.getServiceEventList(dvbEventFilter);
					TestLog
					.debug("Event list size is  : "+ dvbEventList.size());
					
					if ((dvbEventList != null) 
							&& (dvbEventList.size() >= SkippedChannelSuite.TWO_VALUE_MASK)) {
						TestLog
						.debug("Event list size is  : "+ dvbEventList.size());
						
						/*
						 * getting future event for booking
						 */
						dvbEvent = (DVBEvent) dvbEventList
							.elementAt(SkippedChannelSuite.ONE_INDEX_MASK);
						if(dvbEvent != null) {
							XTVManager.getInstance()
							.registerXTVListener(XTVManager.XTV_NOTIFY_BOOKED_MASK, this);
							ReminderOperartion
							.registerReminderListener(this);
							ReminderOperartion
							.deleteAllReminders();
							switch (reminderAutoTune) {
							case SkippedChannelSuite.REMINDER_MASK:
								ReminderOperartion
								.addXTVBooking(dvbEvent, BookingType.REMIND);
								TestLog
								.info("dvbEvent is booked for REMIND");
								break;	
							case SkippedChannelSuite.AUTO_TUNE_MASK:
								ReminderOperartion
								.addXTVBooking(dvbEvent, BookingType.AUTO_TUNE_REMIND);
								TestLog
								.info("dvbEvent is booked for AUTO_TUNE_REMIND");
								break;	
							}	
							ReminderOperartion
							.commit();
							TestLog
							.info("dvbEvent is committed succesfully");
							status = true;
							stall(SkippedChannelSuite.STALL_WAIT_TIME);
						} else {
							/*FAIL THE TEST CASE */
							TestLog
							.info("dvbEvent is null");
						}
					} else {
						/*FAIL THE TEST CASE */
						TestLog
						.info("dvbEventList is null or less than two");
					}
			} else {
				/*FAIL THE TEST CASE */
				TestLog
				.info("dvbService is null");
			}
		} else {
			/*FAIL THE TEST CASE */
			TestLog
			.info("dvbServiceList is null or zero");
		}
		} catch (IllegalArgumentException e) {
			TestLog
			.info("IllegalArgumentException in init");
		} catch (InvalidParameterException e) {
			TestLog
			.info("InvalidParameterException");
		} catch (InvalidServiceException e) {
			TestLog
			.info("InvalidServiceException");			
		} catch (InvalidEventFilterException e) {
			TestLog
			.info("InvalidEventFilterException");
		} catch (ObjectNotCreatedException e) {
			TestLog
			.info("ObjectNotCreatedException");
		} catch (BookingException e) {
			TestLog
			.info("BookingException");
		} catch (ConflictException e) {
			TestLog
			.info("ConflictException");
		}
		TestLog
		.debug(testCaseName + "  init() : end ");
		return status;
	}
	
	public void execute() {
		TestLog
		.debug(testCaseName + "  execute() : Start ");
		if(bookedForReminder) {
			boolean serviceAdded = false;
			try {
				serviceListHelper
					.removeAllSkippedServices();	
				
				/*
		         *going to add service to the skipped list 
		         */
				if (dvbService != null) {
					serviceListHelper
		            	.addServiceToSkippedList(dvbService);
					serviceAdded = true;
		           	} else {
		                TestLog
		                .debug("NULL service. Testcase failed");  
		            } 
				if (serviceAdded) {
					TestLog
					.debug("Channel number added to skip list : "
							+ dvbService.getServiceChannelNumber());
					
					/*
					 *  create epgSkippedServiceList after adding service
					 */
					epgSkippedServiceList = serviceListHelper
		           							.getSkippedServiceList();
					if((epgSkippedServiceList != null) 
							&& (epgSkippedServiceList.size() > SkippedChannelSuite.ZERO_VALUE_MASK)) {
						TestLog
		                .debug("after adding skipped  list is : "+epgSkippedServiceList.size());
		                	
						/*
						 * serviceForSkipMatch matching with normal service
						 */
						serviceForSkipMatch = (DVBService) epgSkippedServiceList
		               							.get(SkippedChannelSuite.ZERO_INDEX_MASK); 	
						if((serviceForSkipMatch != null) && 
								(dvbService.getServiceChannelNumber() == serviceForSkipMatch.getServiceChannelNumber())) {
							int waitTimeForNotification = ((SkippedChannelSuite.THOUSAND_VALUE_MASK * dvbEvent.getEventStartTime()) 
															- (SkippedChannelSuite.THOUSAND_VALUE_MASK * EPGTime.getUTCCurrentTime()));
							TestLog
							.info("dvbEvent start time : "+dvbEvent.getEventStartTime());
							TestLog
		               		.info("current time : "+EPGTime.getUTCCurrentTime());
			           		TestLog
			           		.info("wait time for reminder notification : "+waitTimeForNotification);
			           		
			           		/*
			           		 *waiting for receiving reminder notification 
			           		 */
			           		stall(waitTimeForNotification);
						}else {	
							/*FAIL THE TEST CASE */
			               	TestLog
		                	.debug("serviceForSkipMatch null or not matching with normal service");
			            }
					} else {
						/*FAIL THE TEST CASE */
			           	 TestLog
			           	 .debug("epgSkippedServiceList is null or zero");
					}
				} else {
					/*FAIL THE TEST CASE */
					TestLog
					.debug("Service not added to skipped list");
				} 
			}catch (InvalidParameterException e) {
				TestLog
				.debug("InvalidParameterException in execute");
		   	} catch (ObjectNotCreatedException e) {
		   		TestLog
	    		.debug("ObjectNotCreatedException in execute");	
		    } catch (PersistentStoreException e) {
		    	TestLog
	    		.debug("PersistentStoreException in execute");
		    } 
		}
		TestLog
		.debug(testCaseName + "  execute() : end ");
	}

	public void unInit() {
		TestLog
		.debug(testCaseName + "  unInit() : Start ");
		if(result) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		if(dvbServiceList != null) {
			dvbServiceList.destroy();
			dvbServiceList = null;
		}	
		if(epgSkippedServiceList != null) {
			epgSkippedServiceList.destroy();
			epgSkippedServiceList = null;
		}
		try {
			XTVManager.getInstance()
    			.deRegisterXTVListener(XTVManager.XTV_NOTIFY_BOOKED_MASK, this);
			ReminderOperartion
				.deleteAllReminders();
			ReminderOperartion
				.deRegisterReminderListener(this);
			serviceListHelper
        		.removeAllSkippedServices();
		}catch (PersistentStoreException e) {
			TestLog
			.debug("PersistentStoreException in uninit");
		} catch (InvalidParameterException e) {
			TestLog
			.debug("InvalidParameterException in uninit");
		} catch (BookingException e) {
			TestLog
			.debug("BookingException in uninit");
		} catch (ObjectNotCreatedException e) {
			TestLog
			.debug("ObjectNotCreatedException in uninit");
		}
		dvbService = null;
		dvbEventFilter = null;
		dvbEventList = null;
		dvbEvent = null;
		serviceForSkipMatch = null;
		serviceListHelper = null;
		TestLog
		.debug(testCaseName + "  unInit() : end ");	
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {
		TestLog
		.debug("inside xtvEventNotification ");
		if(type == XTVEventNotificationType.BOOKED ) {
			TestLog
			.debug("xtvEventNotification: Event booked for reminder. ");
			bookedForReminder = true;
			stall(SkippedChannelSuite.ZERO_WAIT_TIME);
		}
		TestLog
		.debug("Leaving  xtvEventNotification ");
	}

	public void reminderNotification(EventLocator eventLocator,
			int notificationType) {
		TestLog
		.debug("inside reminderNotification ");
		TestLog
		.info("notificationType : "+notificationType);
		switch (notificationType) {
		case ReminderNotificationType.REMINDER:
			TestLog
			.debug("got reminderNotification ");
			if(reminderAutoTune == SkippedChannelSuite.REMINDER_MASK) {
			result = true;			
			stall(SkippedChannelSuite.ZERO_WAIT_TIME);
			} else if(reminderAutoTune == SkippedChannelSuite.AUTO_TUNE_MASK) {
				int waitTimeForNotification = ((SkippedChannelSuite.THOUSAND_VALUE_MASK * dvbEvent.getEventStartTime()) 
												- (SkippedChannelSuite.THOUSAND_VALUE_MASK * EPGTime.getUTCCurrentTime()));
				TestLog
				.info("waiting for receiving auto tune notification");
				stall(waitTimeForNotification);
			}
			break;
		case ReminderNotificationType.TUNE:
			TestLog
			.debug("got autoTuneReminderNotification ");
			result = true;
			break;
		}
		TestLog
		.debug("Leaving reminderNotification ");
	}
}
