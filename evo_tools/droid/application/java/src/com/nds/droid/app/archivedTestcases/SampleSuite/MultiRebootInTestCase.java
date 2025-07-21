/* ***************************************************************************
 *  Created on August 8, 2013
 *  Copyright (c) 2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  SampleSuite
 *  File Name           :  MultiRebootInTestCase.java
 *  Author              :  Gururaj Kheni
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.SampleSuite;

import java.util.NoSuchElementException;

import com.nds.droid.framework.testapp.TestCaseEx;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.SortType;
import com.nds.epg.droid.RunTimeConfig;
import com.nds.epg.videoguard.Purchase;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;

/**
* This is just a sample test case to 
* demostrate how a multiple reboots can be handled in
* a single test case.
*/

public class MultiRebootInTestCase extends TestCaseEx {
	
	ContentCollectionProperty ccProperty;
	ContentCollection ccFolder;
	ContentCollectionBrowser ccBrowser;
	ContentCollectionFilter ccFilter;
	ContentIterator cIterator;
	SortCriteria sortCriteria;
	Event event;
	boolean status;
	BookingOptions bookingOptions;
	ServiceList serList;
	Service service;
	DVBEventList eventList;
	EventLocator eventLocator;
	RecordHelper recordHelper;
	ServiceSelector serviceSelector;
	ServiceLocator serviceLoc;
	int indexOfService = 31;		//any valid service
	final int WAIT_TIME_FOR_1MIN = 60 * 1000;
	private String tcName = "MultiRebootInTestCase";

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(tcName + "init() start");

		serviceSelector = new ServiceSelector();
		recordHelper = new RecordHelper();
		serList = serviceSelector.getServiceList();
		if(serList != null && (!serList.isEmpty())) {
			try {
				service = (Service) serList.elementAt(indexOfService);
				serviceLoc = service.getServiceLocator();
			} catch (NoSuchElementException e) {
				TestLog.debug("NoSuchElementException");
			} 
			
			ccBrowser = ContentCollectionBrowser.getInstance();
			ccFilter = ContentCollectionFilter.getContentCollectionFilter();

			/* Register all required listeners */
			try {
				XTVManager.getInstance().registerXTVListener(XTVManager.XTV_NOTIFY_ALL_MASK, this);
			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException");
			}
			status = true;
		} else {
			TestLog.debug("service list is not valid... exiting");
			status = true;
		}
		/* This call actually sets reboot flag, which will be checked in
		 * test case controller in order to do reboot
		 */
		setReboot();
		return status;
	}

	public void execute() {
		TestLog.debug(tcName + "execute() start");

		DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter.getDVBEventFilter();
		try {
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException in setEventFilterStartTime() : "
							+ e.getMessage());
		}

		try {
			eventList = (DVBEventList) service.getServiceEventList(eventFilter);
		} catch (InvalidServiceException e) {
			TestLog.debug("InvalidServiceException in getServiceEventList() : "
					+ e.getMessage());
		} catch (InvalidEventFilterException e) {
			TestLog.debug("InvalidEventFilterException in getServiceEventList() : "
							+ e.getMessage());
		}

		TestLog.debug("Size of Event List is = " + eventList.size());

		if ((eventList != null) && (eventList.size() > 0)) {
			try {
				event = recordHelper.getCurrentEvent(eventList);
				//event = (Event) eventList.elementAt(1);
			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException in getCurrentEvent() : "
								+ e.getMessage());
			} catch (InvalidServiceException e) {
				TestLog.debug("InvalidServiceException in getCurrentEvent() : "
						+ e.getMessage());
			} catch (InvalidEventFilterException e) {
				TestLog.debug("InvalidEventFilterException in getCurrentEvent() : "
								+ e.getMessage());
			}
			catch (NoSuchElementException  e) {
				TestLog.debug("InvalidEventFilterException in getCurrentEvent() : "
						+ e.getMessage());
			}
		}
		/* Get the list of ContentCollections */
		ccFilter.setFilter(ContentCollectionFilterType.FILTER_NONE);
		sortCriteria = ccFilter.getSortCriteria();
		sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_CREATION_DATE);
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_DESCENDING);
		ccFilter.setSortCriteria(sortCriteria);
		
		cIterator = ccBrowser.getContentIterator(ccFilter);
		
		while(cIterator.hasNext()) {
			ccFolder = (ContentCollection) cIterator.next();
			ccProperty = ccFolder.getCollectionProperty();
			TestLog.debug("Folder Name: " + ccProperty.getProperty(ContentCollectionPropertyType.NAME));
			break;
		}


		TestLog.debug("checking content in folder : " + ccFolder.isEmpty());

		bookingOptions = BookingOptions.getBookingOptions(BookingType.MANUAL_RECORD);
		bookingOptions.setManualRecordFrequency(ManualRecordFrequency.ONCE);
		bookingOptions.setBookingType(BookingType.MANUAL_RECORD);
		bookingOptions.setManualRecordStartTime(EPGTime.getUTCCurrentTime());
		bookingOptions.setManualRecordDuration(WAIT_TIME_FOR_1MIN);
		bookingOptions.setFolder((Folder)ccFolder);
		try {
			eventLocator = XTVManager.getInstance().addManualBooking(serviceLoc,
					bookingOptions);
			//if reboot is required here
			setReboot();
			stall(WAIT_TIME_FOR_1MIN);
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException in addEventBooking() : "
					+ e.getMessageId());
		} catch (BookingException e) {
			TestLog.debug("BookingException in addEventBooking() : "
					+ e.getMessageId());
		}

		if (eventLocator != null) {
			int node = ccFolder.getChildCount();
			if (node == 1) {
				TestLog.debug("Folder is not empty, event is added, validate in listener");
			} else {
				TestLog.debug("Folder is still empty");
			}
		}
	}

     public void resume(String sequenceId, TestCaseParam param) {
		/* After reboot this method will be triggered first
		 * if any initialization or listener registrations
		 * required needs to be done here
		 */
		TestLog.fwLog("tcName: " + tcName + "Resume");
		serviceSelector = new ServiceSelector();
		recordHelper = new RecordHelper();
		serList = serviceSelector.getServiceList();
		if(serList != null && (!serList.isEmpty())) {
			try {
				service = (Service) serList.elementAt(indexOfService);
				serviceLoc = service.getServiceLocator();
			} catch (NoSuchElementException e) {
				TestLog.debug("NoSuchElementException");
			} 
			
			ccBrowser = ContentCollectionBrowser.getInstance();
			ccFilter = ContentCollectionFilter.getContentCollectionFilter();

			/* Register all required listeners */
			try {
				XTVManager.getInstance().registerXTVListener(XTVManager.XTV_NOTIFY_ALL_MASK, this);
			} catch (InvalidParameterException e) {
				TestLog.debug("InvalidParameterException");
			}
			status = true;
		} else {
			TestLog.debug("service list is not valid... exiting");
			status = true;
		}
	}
	public void xtvEventNotification(EventLocator eventLocator, int type, int eventPropertyType) {		
		TestLog.debug(" [AddEventToFolderWhileBooking][XTVEventNotification] Received notification type " + type);
		if(XTVEventNotificationType.BOOKED == type) {
			TestLog.debug("Event is booked");
			if(ccFolder.isEmpty()) {
				TestLog.debug("Folder is empty, auto tagging is not done");
				
			} else {
				try {
					status = ccFolder.contains(eventLocator);
					TestLog.debug("Folder is not empty, auto tagging is done");
					status = true;
				} catch (InvalidLocatorException e) {
					TestLog.debug("InvalidLocatorException");
					e.printStackTrace();
				}

			}
			stall(0);
		}
	}
	public void unInit() {
		TestLog.debug(tcName + "unInit() start");

		event = null;
		bookingOptions = null;
		serList = null;
		service = null;
		eventList = null;
		eventLocator = null;
		recordHelper = null;
		serviceSelector = null;

		if (status) {
			TestLog.debug(tcName + "PASS");
			setResult(PASS);
		} else {
			TestLog.debug(tcName + "FAIL");
			setResult(FAIL);
		}
	}

}



