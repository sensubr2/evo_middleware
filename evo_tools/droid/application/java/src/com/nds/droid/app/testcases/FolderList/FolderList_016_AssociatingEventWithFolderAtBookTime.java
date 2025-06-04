/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name		:  FolderList Part1
 *  File Name           	:  FolderList_016_AssociatingEventWithFolderAtBookTime.java
 *  Description				:  Associating an event with folder at the time of booking
 *  Author              	:  Gururajk
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.FolderList;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.content.management.ContentCollectionBrowser;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionFilter;
import com.nds.epg.content.management.ContentCollectionFilterType;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;
import com.nds.epg.content.management.ContentCollectionSortType;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.content.management.Folder;
import com.nds.epg.content.management.SortCriteria;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.ManualRecordFrequency;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVManager;

/* TestCase Description - 
 * [Steps]-
 * 1. get an event for booking
 * 2. get one folder from the list
 * 3. Set booking options for bookingType MANUAL_RECORD
 * 4. Set folder in the booking Options 
 * 3. book an event for record and then check if folder has that event 
 */
public class FolderList_016_AssociatingEventWithFolderAtBookTime extends
		TestCase implements XTVEventListener {
	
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
	int indexOfService = 31; 		//any valid service
	final int WAIT_TIME_FOR_1MIN = 60 * 1000;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_016_AssociatingEventWithFolderAtBookTime init() start");

		serviceSelector = new ServiceSelector();
		recordHelper = new RecordHelper();
		serList = serviceSelector.getServiceList();
		if(serList != null && (!serList.isEmpty())) {
			try {
				service = (Service) serList.elementAt(indexOfService);
				serviceLoc = service.getServiceLocator();
			} catch (NoSuchElementException e) {
				FolderListSuite.printErrorMessage(e);
			} 
			
			ccBrowser = ContentCollectionBrowser.getInstance();
			ccFilter = ContentCollectionFilter.getContentCollectionFilter();

			/* Register all required listeners */
			try {
				XTVManager.getInstance().registerXTVListener(XTVManager.XTV_NOTIFY_ALL_MASK, this);
			} catch (InvalidParameterException e) {
				FolderListSuite.printErrorMessage(e);
			}
			status = true;
		} else {
			TestLog.info("service list is not valid... exiting");
			status = true;
		}
		return status;
	}

	public void execute() {
		TestLog.info("FolderList_016_AssociatingEventWithFolderAtBookTime execute() start");

		DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter.getDVBEventFilter();
		try {
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException in setEventFilterStartTime() : "
							+ e.getMessage());
		}

		try {
			eventList = (DVBEventList) service.getServiceEventList(eventFilter);
		} catch (Exception e) {
			FolderListSuite.printErrorMessage(e);
		}

		TestLog.info("Size of Event List is = " + eventList.size());

		if ((eventList != null) && (eventList.size() > 0)) {
			try {
				event = recordHelper.getCurrentEvent(eventList);
				//event = (Event) eventList.elementAt(1);
			} catch (Exception e) {
				FolderListSuite.printErrorMessage(e);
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
			TestLog.info("Folder Name: " + ccProperty.getProperty(ContentCollectionPropertyType.NAME));
			break;
		}


		TestLog.info("checking content in folder : " + ccFolder.isEmpty());

		bookingOptions = BookingOptions.getBookingOptions(BookingType.MANUAL_RECORD);
		bookingOptions.setManualRecordFrequency(ManualRecordFrequency.ONCE);
		bookingOptions.setBookingType(BookingType.MANUAL_RECORD);
		bookingOptions.setManualRecordStartTime(EPGTime.getUTCCurrentTime());
		bookingOptions.setManualRecordDuration(WAIT_TIME_FOR_1MIN);
		bookingOptions.setFolder((Folder)ccFolder);
		try {
			eventLocator = XTVManager.getInstance().addManualBooking(serviceLoc,
					bookingOptions);
			stall(WAIT_TIME_FOR_1MIN);
		} catch (Exception e) {
				FolderListSuite.printErrorMessage(e);
		}

		if (eventLocator != null) {
			int node = ccFolder.getChildCount();
			if (node == 1) {
				TestLog.info("Folder is not empty, event is added, validate in listener");
			} else {
				TestLog.info("Folder is still empty");
			}
		}
	}

	public void xtvEventNotification(EventLocator eventLocator, int type, int eventPropertyType) {		
		TestLog.info(" [AddEventToFolderWhileBooking][XTVEventNotification] Received notification type " + type);
		if(XTVEventNotificationType.BOOKED == type) {
			TestLog.info("Event is booked");
			if(ccFolder.isEmpty()) {
				TestLog.info("Folder is empty, auto tagging is not done");
				
			} else {
				try {
					status = ccFolder.contains(eventLocator);
					TestLog.info("Folder is not empty, auto tagging is done");
					status = true;
				} catch (InvalidLocatorException e) {
					TestLog.info("InvalidLocatorException");
					e.printStackTrace();
				}

			}
			stall(0);
		}
	}
	public void unInit() {
		TestLog.info("FolderList_016_AssociatingEventWithFolderAtBookTime unInit() start");

		event = null;
		bookingOptions = null;
		serList = null;
		service = null;
		eventList = null;
		eventLocator = null;
		recordHelper = null;
		serviceSelector = null;

		if (status) {
			TestLog.info("FolderList_016_AssociatingEventWithFolderAtBookTime PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_016_AssociatingEventWithFolderAtBookTime FAIL");
			setResult(FAIL);
		}
	}

}
