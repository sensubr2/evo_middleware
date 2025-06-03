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
 *  File Name               :  SkipChannel_004_AddServiceInSkipListAndBookEventForReminderOrAutoTune.java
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
 *add a service in the "skip services list" and book a future event of the same service for reminder/auto-tune-reminder.
 *
 *Steps
 *:::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *remove all skipped services
 *add service to skip list
 *create skip list
 *book the skipped service for reminder/auto-tune 
 *receive the notification for reminder booting
 *pass the testcase if service is booked successfully for reminder
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *
 */

public class SkipChannel_004_AddServiceInSkipListAndBookEventForReminderOrAutoTune extends TestCase
	implements XTVEventListener {
	
	private String testCaseName = "SkipChannel_004_AddServiceInSkipListAndBookEventForReminderOrAutoTune";
	ServiceListHelper serviceListHelper = null;
	TestCaseParam tcp = null;
	EPGServiceList serviceList = null;
	DVBService service = null;
	DVBService serviceForMatch = null;
    EPGServiceList epgSkippedServiceList = null;
    DVBEventFilter dvbEventFilter = null;
	DVBEventList dvbEventList = null;
	DVBEvent dvbEvent = null;
	private int reminderAutoTune = 0;
	private boolean result = false;
    
    public boolean init(String sequenceId, TestCaseParam param) {
    	TestLog
		.debug(testCaseName + "  init() : Start ");
		 tcp = param;
		 boolean status = true;
		 try {
			 reminderAutoTune = ParameterExtractor
								.getIntParamValue(tcp, "reminderAuto");
			 TestLog
			 .debug("reminderAutoTune value : "+reminderAutoTune);
			 serviceListHelper = new ServiceListHelper();
			 serviceListHelper
				.removeAllSkippedServices();
	     	} catch (InvalidParameterException e) {
	     		TestLog
	         	.debug("InvalidParameterException in init");
	     		status = false;
	     	} catch (ObjectNotCreatedException e) {
	     		TestLog
	         	.debug("ObjectNotCreatedException in init");
	     		status = false;
	     	} catch (PersistentStoreException e) {
	     		TestLog
	         	.debug("PersistentStoreException in init");
	     		status = false;   
	     	} 
	     	TestLog
	     	.debug(testCaseName + "  init() : end ");
	     	return status;
	}
    
	public void execute() {
		TestLog
		.debug(testCaseName + "  execute() : Start ");
		boolean serviceAdded = false;
		try {
			serviceList =  serviceListHelper
							.getServiceListWithAllServices();
			TestLog
			.debug("Service list size : " + serviceList.size());
			if ((serviceList != null)
					&& (serviceList.size() > SkippedChannelSuite.ZERO_VALUE_MASK)) {
				service = (DVBService) serviceList
								.get(SkippedChannelSuite.ZERO_INDEX_MASK);
				} else {
					/*FAIL THE TEST CASE */
					TestLog.debug("Service lit is empty. Testcase failed");
				}
	            if (service != null) {
	                serviceListHelper
	                	.addServiceToSkippedList(service);
	                serviceAdded = true;
	            } else {
	            	TestLog
	               	.debug("NULL service. Testcase failed");  
	            } 
	            if (serviceAdded) {
	                TestLog
	                .debug("Current Channel number added to skipped list : "
	                		+ service.getServiceChannelNumber());
	                /*
	                 *creating the epgServiceList again after adding the skipped channel
	                 */
	                epgSkippedServiceList = serviceListHelper
	                						.getSkippedServiceList();
	                if((epgSkippedServiceList!= null)
	                		&& (epgSkippedServiceList.size() > SkippedChannelSuite.ZERO_VALUE_MASK)) {
	                	TestLog
	                	.debug("after adding skipped  list is : "+epgSkippedServiceList.size());
	                	/*
	                	 *getting the skipped service which is currently added to the skipped list
	                	 */
	                	serviceForMatch = (DVBService) epgSkippedServiceList
	                							.get(SkippedChannelSuite.ZERO_INDEX_MASK);
	                	/*
	                	 *checking the skipped service with the same dvb service which is currently added to the skip list 
	                	 */
	                	if(service.getServiceChannelNumber() == serviceForMatch.getServiceChannelNumber()) {
	                		dvbEventFilter = (DVBEventFilter) DVBEventFilter
												.getDVBEventFilter();
							dvbEventFilter
									.setEventFilterMaxEvent(DVBEventFilter.EVT_DEFAULT_MAX_EVENTS);
							dvbEventList = (DVBEventList) service
											.getServiceEventList(dvbEventFilter);
							if ((dvbEventList != null) 
									&& (dvbEventList.size() >= SkippedChannelSuite.TWO_VALUE_MASK)) {
								TestLog
								.debug("Event list size is  : "+ dvbEventList.size());
								dvbEvent = (DVBEvent) dvbEventList
												.elementAt(SkippedChannelSuite.ONE_INDEX_MASK);
							if(dvbEvent != null) {
								XTVManager.getInstance()
									.registerXTVListener(XTVManager.XTV_NOTIFY_BOOKED_MASK, this);
								TestLog
				               	.debug("registerXTVListener"); 
								ReminderOperartion
									.deleteAllReminders();
								TestLog
				               	.debug("deleting all existing reminders"); 
								switch (reminderAutoTune) {
								case SkippedChannelSuite.REMINDER_MASK:
									 TestLog
					                	.debug("event is booked for reminder"); 
									ReminderOperartion
										.addXTVBooking(dvbEvent, BookingType.REMIND);
									break;
								case SkippedChannelSuite.AUTO_TUNE_MASK:
									TestLog
				                	.debug("event is booked for auto-tune reminder"); 
									ReminderOperartion
										.addXTVBooking(dvbEvent, BookingType.AUTO_TUNE_REMIND);
									break;
								}
								ReminderOperartion
									.commit();
								stall(SkippedChannelSuite.STALL_WAIT_TIME);
								} else {
									/*FAIL THE TEST CASE */
									TestLog
									.info("dvbEvent is null");
								}
							} else {
								/*FAIL THE TEST CASE */
								TestLog
								.info("dvbEventList is null");
							}
	                	} else {
	                		/*FAIL THE TEST CASE */
	                		TestLog
	                		.info("serviceForMatch is not marching with normal service");
	                	}
	                } else {
	                	/*FAIL THE TEST CASE */
	                	TestLog
	                	.info("epgSkippedServiceList is null or less than one");
	                }
	            }  else {
	            	/*FAIL THE TEST CASE */
	                TestLog
	                .debug("Service not added to skipped list");   
	            }
		} catch (InvalidParameterException e) {
			TestLog
			.debug("Invalid parameter exception in execute");    
	    } catch (PersistentStoreException e) {
	    	TestLog
	      	.debug("PersistentStoreException in execute");
	    } catch (IllegalArgumentException e) {
	    	TestLog
	      	.debug("IllegalArgumentException in execute");
	    } catch (ObjectNotCreatedException e) {
	    	TestLog
	    	.debug("ObjectNotCreatedException in execute");
	    } catch (BookingException e) {
	    	TestLog
	      	.debug("BookingException in execute");	
	    } catch (ConflictException e) {
	    	TestLog
	      	.debug("ConflictException in execute");
	    } catch (InvalidServiceException e) {
	    	TestLog
	    	.debug("InvalidServiceException in execute");
		} catch (InvalidEventFilterException e) {
			TestLog
	       	.debug("InvalidEventFilterException in execute");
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
		if(serviceList != null) {
			serviceList.destroy();
			serviceList = null;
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
			} catch (PersistentStoreException e) {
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
			serviceListHelper = null;
			service = null;
			dvbEventFilter = null;
			dvbEventList = null;
			dvbEvent = null;
			serviceForMatch = null;
			tcp = null;
			TestLog
			.debug(testCaseName + "  unInit() : end ");	
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {
		TestLog
		.debug("Inside xtvEventNotification()");
		if(type == XTVEventNotificationType.BOOKED ) {
			TestLog
			.debug("Event booked for reminder. ");
			result = true;
			stall(SkippedChannelSuite.ZERO_WAIT_TIME);
		}
		TestLog
		.debug("Leaving  xtvEventNotification()");
	}
}
