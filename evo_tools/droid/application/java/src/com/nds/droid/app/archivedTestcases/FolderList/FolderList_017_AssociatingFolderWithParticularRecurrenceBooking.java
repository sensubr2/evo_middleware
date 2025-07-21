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
 *  File Name           	:  FolderList_017_AssociatingFolderWithParticularRecurrenceBooking.java
 *  Description				:  Associating an event with particular recurrence booking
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
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.DiskEvent;
import com.nds.epg.xtvsi.DiskStoreType;
import com.nds.epg.xtvsi.ManualRecordFrequency;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVManager;

/* TestCase Description - 
 * [Steps]-
 * 1. create service list
 * 2. get service for booking
 * 3. get an empty folder from the list
 * 4. try book event with recurrence booking option and folder
 * 5. validate if folder has an event. 
 */
public class FolderList_017_AssociatingFolderWithParticularRecurrenceBooking extends TestCase 
				implements XTVEventListener {

	ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
    ContentCollectionBrowser ccBrowser;
    ContentCollectionFilter ccFilter;
    ContentIterator cIterator;
    SortCriteria sortCriteria;
	boolean status;
	BookingOptions bookingOptions;
	ServiceList serList;
	Service service;
	ServiceLocator serviceLocator;
	RecordHelper recordHelper;
	int indexOfService = 35; 		//any valid service
	final int WAIT_TIME_FOR_1MIN = 60 * 1000;
	final int MANUAL_RECORD_DURATION_OF_5_MINS = 5* 60 * 1000;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_017_AssociatingFolderWithParticularRecurrenceBooking init() start");

		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();
		ServiceSelector serviceSelector = new ServiceSelector();
		serList = serviceSelector.getServiceList();
		
		if(serList != null && (!serList.isEmpty())) {
			try {
				service = (Service) serList.elementAt(indexOfService);
				serviceLocator = service.getServiceLocator();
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
		TestLog.info("FolderList_017_AssociatingFolderWithParticularRecurrenceBooking execute() start");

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
			if(ccFolder.isEmpty())
				break;
		}

		TestLog.info("checking content in folder : " + ccFolder.isEmpty());

		bookingOptions = BookingOptions.getBookingOptions();
		bookingOptions.setBookingType(BookingType.MANUAL_RECORD);
		bookingOptions.setDiskStoringType(DiskStoreType.RESIDENT);
		bookingOptions.setManualRecordFrequency(ManualRecordFrequency.DAILY);
		bookingOptions.setManualRecordStartTime(EPGTime.getUTCCurrentTime());
		bookingOptions.setManualRecordDuration(MANUAL_RECORD_DURATION_OF_5_MINS);
		bookingOptions.setFolder((Folder)ccFolder);

		try {
			XTVManager.getInstance().addManualRecurrenceBooking(serviceLocator,
					bookingOptions);

			stall(WAIT_TIME_FOR_1MIN);
		} catch (Exception e) {
			FolderListSuite.printErrorMessage(e);
		}

	}
	
	public void xtvEventNotification(EventLocator eventLocator, int type, int eventPropertyType) {		
		TestLog.info(" [AddEventToFolderWhileBooking][XTVEventNotification] Received notification type " + type);
		
		if(XTVEventNotificationType.BOOKED == type) {
			TestLog.info("Event is booked");
			if(ccFolder.isEmpty()) {
				TestLog.info("Folder is empty, auto tagging is not done");
				
			} else {
				TestLog.info("Folder is not empty, auto tagging is done");
				status = true;
			}
			stall(0);
		}
	}

	public void unInit() {
		TestLog.info("FolderList_017_AssociatingFolderWithParticularRecurrenceBooking unInit() start");

		bookingOptions = null;
		serList = null;
		service = null;

		if (status) {
			TestLog.info("FolderList_017_AssociatingFolderWithParticularRecurrenceBooking PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_017_AssociatingFolderWithParticularRecurrenceBooking FAIL");
			setResult(FAIL);
		}
	}
}
