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
 *  Task/Module Name		:  Folder List
 *  File Name           	:  FolderList_070_TestAutoTagging.java
 *  Description				:  Add event to the folder at the time of manual booking an event
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import java.util.NoSuchElementException;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionFilter;
import com.nds.epg.content.management.ContentCollectionBrowser;
import com.nds.epg.content.management.ContentCollectionFilterType;
import com.nds.epg.content.management.ContentCollectionSortType;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.content.management.Folder;
import com.nds.epg.content.management.SortCriteria;
import com.nds.epg.xtvsi.BookingCommitOptions;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.DiskStoreType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.ManualRecordFrequency;
import com.nds.epg.stream.StreamListener;

/**
 * Add event to folder while booking. 
 * Steps:
 * 1. Get XTV Event list from that an event to be added to Folder
 * 2. Then get the folder list 
 * 3. Then set booking options with folderName
 * 4. once booking is done, it should have been added to folder automatically
 * 5. Do the validation to check if event is added to required folder
 */
public class FolderList_070_TestAutoTagging extends TestCase implements XTVEventListener,
StreamStateListener{

	boolean status;
	boolean initStatus;
	TestCaseParam tcp;
    ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
    ContentCollection ccFolder1;			//Null folder
    ContentCollectionBrowser ccBrowser;
    ContentCollectionFilter ccFilter;
    ContentIterator cIterator;
    ServiceSelector serviceSelector;
    ServiceList serList;
    Service service1;
    DVBEventList eventList1;
    int indexOfService = 31;
    static int maxEvent = 20;
    Event eventToBeBooked;
    SortCriteria sortCriteria;
    RecordHelper recordHelper;
    final int WAIT_TIME_OF_1_MINS = 1 * 60 * 1000;
    final int MANUAL_RECORD_DURATION_OF_5_MINS = 5 * 60 * 1000;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_070_TestAutoTagging Inside init");
		
		tcp = param;
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();
		
		/* Stop any running stream */
		try {
			StreamManager.getInstance().getStream().stop();
			stall(WAIT_TIME_OF_1_MINS);
		} catch (StreamException e1) {
			FolderListSuite.printErrorMessage(e1);
		}

		/* Register all required listeners */
		try {
			StreamManager.getInstance().registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);
			XTVManager.getInstance().registerXTVListener(XTVManager.XTV_NOTIFY_ALL_MASK, this);
		} catch (InvalidParameterException e) {
			FolderListSuite.printErrorMessage(e);
		}
		try {
			serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			if(serList != null) {
				service1 = (Service) serList.elementAt(indexOfService);
				TestLog.info(" Service1 = "
						+ service1.getServiceName() + "at indexOfService: " + indexOfService);
				initStatus = true;
			} else {
				TestLog.info("Invalid service list");
				initStatus = false;
			}
		} catch (NoSuchElementException e) {
			FolderListSuite.printErrorMessage(e);
		} catch (InvalidServiceException e) {
			FolderListSuite.printErrorMessage(e);
		}
		return initStatus;
	}
	
	public void execute() {
		TestLog.info("FolderList_070_TestAutoTagging Inside execute");
		
		BookingOptions bookingOptns = null;
		ServiceLocator serviceLoc= null;
		
		TestLog.info("Tuning to service");
		try {
			serviceSelector.tuneToChannelByIndex(indexOfService);
			stall(WAIT_TIME_OF_1_MINS);
		} catch (Exception e) {
			FolderListSuite.printErrorMessage(e);
			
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
			if(ccFolder.isEmpty()) {
				TestLog.info("got empty folder, now breaking");
				break;
			}
		}
		serviceLoc = service1.getServiceLocator();
		
		TestLog.info("Booking options are set ");
		
		bookingOptns = BookingOptions.getBookingOptions();
		bookingOptns.setBookingType(BookingType.MANUAL_RECORD);
		bookingOptns.setDiskStoringType(DiskStoreType.RESIDENT);
		bookingOptns.setManualRecordFrequency(ManualRecordFrequency.ONCE);
		bookingOptns.setManualRecordStartTime(EPGTime.getUTCCurrentTime());
		bookingOptns.setManualRecordDuration(MANUAL_RECORD_DURATION_OF_5_MINS);
		bookingOptns.setFolder((Folder)ccFolder);

		try {
			EventLocator evntLoc = XTVManager.getInstance().addManualBooking(serviceLoc, bookingOptns);
			XTVManager.getInstance().commitEventBooking(evntLoc,BookingCommitOptions.IGNORE_ALL_CONFLICT);
			stall(WAIT_TIME_OF_1_MINS);
		}  catch (Exception e) {
			FolderListSuite.printErrorMessage(e);
			
		}	
	}

	public void xtvEventNotification(EventLocator eventLocator, int type, int eventPropertyType) {
		
		TestLog.info("[XTVEventNotification] Received notification type " + type);
		if(XTVEventNotificationType.BOOKED == type) {
			TestLog.info("Event is booked");
			if(ccFolder1 != null) {
				if(ccFolder.isEmpty()) {
					TestLog.info("Folder is still empty, auto tagging not done");
				} else {
					TestLog.info("Folder is not empty, auto tagging done");
					status = true;
				}
			}			
			stall(0);
		}
	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog.info("streamstateChanged callback");
		TestLog.info("streamType : " + streamType + " newState : " + newState);

		if ((streamType == StreamType.LIVE)
				&& (newState == StreamStateListener.STREAM_STARTED)) {
			TestLog.info("stream started..");
		} else if ((streamType == StreamType.RB_PLAYBACK)
				&& (newState == StreamStateListener.STREAM_STARTED)) {
			TestLog.info("rb playback stream started..");
		}
	}
	
	public void unInit() {
		TestLog.info("FolderList_070_TestAutoTagging uninit start");
		
	    ccProperty= null;
	    ccFolder = null;
	    ccBrowser = null;
	    ccFilter = null;
	    cIterator = null;
	    sortCriteria = null;
	    eventToBeBooked = null;
	    serviceSelector = null;
	    serList = null;
	    service1 = null;
	    eventList1 = null;
	    
	    try {
	    	XTVManager.getInstance().deRegisterXTVListener(XTVManager.XTV_NOTIFY_ALL_MASK, this);
		} catch (Exception e) {
			FolderListSuite.printErrorMessage(e);
			
		}
	    System.gc();
	    
		if(status) {
			TestLog.info("FolderList_070_TestAutoTagging PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_070_TestAutoTagging FAIL");
			setResult(FAIL);
		}	
	}
}
