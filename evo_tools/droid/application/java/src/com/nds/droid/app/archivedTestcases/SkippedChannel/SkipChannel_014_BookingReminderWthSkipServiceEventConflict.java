/*****************************************************************************
 *  Copyright (c) 2009  : CISCO Video Technologies Pvt. Ltd.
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
 *  File Name               :  SkipChannel_014_BookingReminderWthSkipServiceEventConflict.java
 *  Author                  :  Asif Kamal
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.SkippedChannel;

import com.nds.core.ObjectNotCreatedException;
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
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;

/*
 *book an event  for  reminder and add the same service to the skip list, 
 *then book any other service event for reminder with conflict and check for conflict 
 *
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *book event for reminder
 *remove all skip services
 *add same service to skip list that is previously booked for reminder
 *create skip list
 *book event of any other service for reminder that create conflict with previous event
 *pass the testcase if conflict is happening while booking second event.
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class SkipChannel_014_BookingReminderWthSkipServiceEventConflict extends TestCase implements XTVEventListener{

	private String testCaseName = "SkipChannel_014_BookingReminderWthSkipServiceEventConflict";
	ServiceListHelper serviceListHelper = null;
	EPGServiceList dvbServiceList = null;
	DVBService dvbService = null;
	DVBEventFilter dvbEventFilter = null;
	DVBEventList dvbEventList = null;
	DVBEvent dvbEvent = null;
	DVBEvent eventForConflict = null;
	DVBService serviceForSkipMatch = null;
	DVBService serviceForConflict = null;
	DVBEventList eventListForConflict = null;
    EPGServiceList epgSkippedServiceList = null;
	private boolean bookedForReminder = false;
	private boolean result = false;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
		.debug(testCaseName + "  init() : Start ");
		boolean status = false;
		try {
			serviceListHelper = new ServiceListHelper();
			dvbServiceList =  serviceListHelper
								.getDigitalTvServiceList();
			TestLog
			.info("dvbServiceList size is : "+dvbServiceList.size());
			if(dvbServiceList != null) {
				dvbService = (DVBService) dvbServiceList
								.get(SkippedChannelSuite.ZERO_INDEX_MASK);
				TestLog
				.info("dvbService channel no. is : "+dvbService.getServiceChannelNumber());
				dvbEventFilter = (DVBEventFilter) DVBEventFilter
									.getDVBEventFilter();
				dvbEventFilter
					.setEventFilterMaxEvent(DVBEventFilter.EVT_DEFAULT_MAX_EVENTS);
				if(dvbService != null) {
					dvbEventList = (DVBEventList) dvbService
									.getServiceEventList(dvbEventFilter);
					if ((dvbEventList != null) 
							&& (dvbEventList.size() >= SkippedChannelSuite.TWO_VALUE_MASK)) {
						TestLog
							.info("dvbEventList list size is  : "+ dvbEventList.size());
						dvbEvent = (DVBEvent) dvbEventList
									.elementAt(SkippedChannelSuite.ONE_INDEX_MASK);
						if(dvbEvent != null) {
							XTVManager.getInstance()
								.registerXTVListener(XTVManager.XTV_NOTIFY_BOOKED_MASK, this);
							TestLog
							.info("registerXTVListener done ");
							ReminderOperartion
								.deleteAllReminders();
							TestLog
							.info("deleteAllReminders done ");
							ReminderOperartion
								.addXTVBooking(dvbEvent, BookingType.REMIND);
							TestLog
							.info("Event is booked for REMIND");
							ReminderOperartion.commit();
							status = true;
							stall(SkippedChannelSuite.STALL_WAIT_TIME);
						} else {
							/*FAIL THE TEST CASE */
							TestLog
							.info("dvbEvent is null");
						}
					}else {
						/*FAIL THE TEST CASE */
						TestLog
						.info("dvbEventList is null or less than two");
					}
				}else {
					/*FAIL THE TEST CASE */
					TestLog
					.info("dvbService is null");
				}
			}else {
				/*FAIL THE TEST CASE */
				TestLog
				.info("dvbServiceList is null");
			}
		}catch (IllegalArgumentException e) {
			TestLog
			.info("inside init() : IllegalArgumentException");
		} catch (InvalidParameterException e) {
			TestLog
			.info("inside init() : InvalidParameterException");
		} catch (InvalidServiceException e) {
			TestLog
			.info("inside init() : InvalidServiceException");			
		} catch (InvalidEventFilterException e) {
			TestLog
			.info("inside init() : InvalidEventFilterException");
		} catch (BookingException e) {
			TestLog
			.info("inside init() : BookingException");
		} catch (ConflictException e) {
			TestLog
			.info("inside init() : ConflictException");
		} catch (ObjectNotCreatedException e) {
			TestLog
			.info("inside init() : ObjectNotCreatedException");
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
			boolean conflictEventFound = false;
			boolean eventForConflictStatus = false;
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
	            	/*FAIL THE TEST CASE */
	                TestLog
	                .debug("NULL service. Testcase failed");  
	            } 
	            if (serviceAdded) {
	                TestLog
	                .debug("Channel number added to skip list : "
	                		+ dvbService.getServiceChannelNumber());
	        
	                epgSkippedServiceList = serviceListHelper
												.getSkippedServiceList();
	                if((epgSkippedServiceList != null) 
	                			&& (epgSkippedServiceList.size() > SkippedChannelSuite.ZERO_VALUE_MASK)) {
	                	TestLog
	                	.debug("after adding skipped  list is : "+epgSkippedServiceList.size());
	                	serviceForSkipMatch = (DVBService) epgSkippedServiceList
	                							.get(SkippedChannelSuite.ZERO_INDEX_MASK);
	                	
		               	if((serviceForSkipMatch != null) && 
		               				(dvbService.getServiceChannelNumber() == serviceForSkipMatch.getServiceChannelNumber())) {
		               		for(int i = 1; i < dvbServiceList.size(); i++)
		               		{
		               			serviceForConflict = (DVBService) dvbServiceList.
		               												get(i);
		               			if(serviceForConflict != null) {
			               			eventListForConflict = (DVBEventList) serviceForConflict
			               									.getServiceEventList(dvbEventFilter);
			               			if ((eventListForConflict != null) 
			               					&& (eventListForConflict.size() >= SkippedChannelSuite.TWO_VALUE_MASK)) {
			               				TestLog
			               				.debug("Event list size is  : "+ eventListForConflict.size());
			               				for(int j =1; j < eventListForConflict.size(); j++) 
			               				{
			               					eventForConflict = (DVBEvent) eventListForConflict.elementAt(j);
			               					if(eventForConflict != null) {
			               						if(dvbEvent.getEventStartTime() == eventForConflict.getEventStartTime()) {
			               							TestLog
			               							.info("conflictEventFound is found ************************");
				               						conflictEventFound = true;
				               						ReminderOperartion
				               							.addXTVBooking(eventForConflict, BookingType.REMIND);	
				               						ReminderOperartion
				               							.commit();
				               						break;
				               					}
			               					} else {
			               						/*FAIL THE TEST CASE */
			               						TestLog
					               				.debug("eventForConflict is null so test case failed");
			               						eventForConflictStatus = true;
					               				break;
			               					}
			               				}
			               				if(eventForConflictStatus) {
			               					/*FAIL THE TEST CASE */
			               					TestLog
			               					.info("eventForConflict is null so taking control out of second loop");
			               					break;
			               				}
			               			} else {
			               				/*FAIL THE TEST CASE */
			               				TestLog
			               				.debug("eventListForConflict is null so test case failed");
			               				break;
			               			}
		               			} else {
		               				/*FAIL THE TEST CASE */
		               				TestLog
			                		.debug("serviceForConflict is null so test case failed");
		               				break;
		               			}
		               			if(conflictEventFound) {
		               				TestLog
		               				.info("eventForConflict is found");
		               				break;
		               			}
		               		}
		               	} else {
		               		/*FAIL THE TEST CASE */
		               		TestLog
		               		.info("serviceForSkipMatch not matched with normal dvbservice");
		               	}
		             }
	            } else {
	            	TestLog
                	.debug("Service not added to skipped list");  
	            }  
        } catch (InvalidParameterException e) {
            TestLog
            .debug("InvalidParameterException in init");
        } catch (ObjectNotCreatedException e) {
            TestLog
           	.debug("ObjectNotCreatedException in init");
        } catch (PersistentStoreException e) {
            TestLog
           	.debug("PersistentStoreException in init");
        } catch (InvalidServiceException e) {
        	 TestLog
         	.debug("InvalidServiceException in init");
		} catch (InvalidEventFilterException e) {
			 TestLog
         	.debug("InvalidEventFilterException in init");
		} catch (BookingException e) {
			TestLog
        	.debug("BookingException in execute");
		} catch (ConflictException e) {
			TestLog
        	.debug("ConflictException in execute");
			result = true;
		}
	}
	TestLog
	.debug(testCaseName + "  execute() : end ");
}

	public void unInit() {
		TestLog
		.debug(testCaseName + "  unInit() : start ");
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
			serviceListHelper
				.removeAllSkippedServices();
		} catch (InvalidParameterException e) {
			TestLog
			.info("InvalidParameterException in uninit");
		} catch (BookingException e) {
			TestLog
			.info("BookingException in uninit");
		} catch (ObjectNotCreatedException e) {
			TestLog
			.info("ObjectNotCreatedException in uninit");
		} catch (PersistentStoreException e) {
			TestLog
			.info("PersistentStoreException in uninit");
		}
		serviceListHelper = null;
		dvbService = null;
		dvbEventFilter = null;
		dvbEventList = null;
		dvbEvent = null;
		eventForConflict = null;
		eventListForConflict = null;
		serviceForConflict = null;
		serviceForSkipMatch = null;
		TestLog
		.debug(testCaseName + "  unInit() : end ");	
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {
		TestLog
		.debug("inside xtvEventNotification ");
		if(type == XTVEventNotificationType.BOOKED ) {
			TestLog
			.debug("Event booked for reminder. ");
			bookedForReminder = true;
			stall(SkippedChannelSuite.ZERO_WAIT_TIME);
		}
		TestLog
		.debug("Leaving  xtvEventNotification ");
	}
}
