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
 *  File Name           	:  FolderList_003_AddEventToFolderWhileBooking.java
 *  Description				:  Add event to the folder at the time of booking an event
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
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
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
import com.nds.epg.xtvsi.DiskEvent;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;

/**
 * Add event to folder while booking. 
 * Steps:
 * 1. Get XTV Event list, from that an event to be added to Folder
 * 2. Then get the folder list 
 * 3. Then set booking options with folderName
 * 4. once booking is done, it should have been added to folder automatically
 * 5. Do the validation to check if event is added to required folder
 */
public class FolderList_003_AddEventToFolderWhileBooking extends TestCase implements XTVEventListener, 
RecordListener, StreamStateListener {

	boolean status;
	boolean initStatus;
	TestCaseParam tcp;
    ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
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
    String folderName = new String("TestCase3");
    RecordHelper recordHelper;
    final int WAIT_TIME_FOR_30SECS = 30 * 1000;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_003_AddEventToFolderWhileBooking Inside init");
		
		int cnt = 0;
		tcp = param;
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();
		
		/* Register all required listeners */
		try {
			recordHelper = new RecordHelper();
			recordHelper.registerRecordListener(this, this);
			XTVManager.getInstance().registerXTVListener(XTVManager.XTV_NOTIFY_ALL_MASK, this);
			StreamManager.getInstance().registerListener(
					StreamListener.STREAM_STATE_LISTENER, this);
		} catch (Exception e) {
			FolderListSuite.printErrorMessage(e);
		}
		try {
			//Get service list
			serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			if((serList != null) && (!serList.isEmpty())) {
				service1 = (Service) serList.elementAt(indexOfService);
				try {
					serviceSelector.tuneToChannel(indexOfService);
					stall(WAIT_TIME_FOR_30SECS);
				} catch (Exception e) {
					FolderListSuite.printErrorMessage(e);
				}
				initStatus = true;
			} else {
				TestLog.info("Invalid service list");
			}
		} catch (NoSuchElementException e) {
			TestLog.info("NoSuchElementException");
		
		} 
		return initStatus;
	}
	
	public void execute() {
		TestLog.info("FolderList_003_AddEventToFolderWhileBooking Inside execute");
		
		BookingOptions bookingOptns = null;
		XTVManager xtvMngr = null;
		
		/* Get the list of ContentCollections */
		ccFilter.setFilter(ContentCollectionFilterType.FILTER_NONE);
		sortCriteria = ccFilter.getSortCriteria();
		sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_CREATION_DATE);
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		ccFilter.setSortCriteria(sortCriteria);
		
		cIterator = ccBrowser.getContentIterator(ccFilter);
		
		while(cIterator.hasNext()) {
			ccFolder = (ContentCollection) cIterator.next();
			ccProperty = ccFolder.getCollectionProperty();
			TestLog.info("Folder Name: " + ccProperty.getProperty(ContentCollectionPropertyType.NAME));
			if(ccFolder.isEmpty())
				break;
		}

		TestLog.info("Got the folder ");
		/* Get an instance of booking options */ 
		bookingOptns = BookingOptions.getBookingOptions(BookingType.SCHEDULER_RECORD);
		
		/* Set booking options */ 
		bookingOptns.setBookingType(BookingType.SCHEDULER_RECORD);
		
		bookingOptns.setFolder((Folder) ccFolder);
		
		TestLog.info("Booking options are set ");
		/* get an event to be booked  */
		DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter.getDVBEventFilter();
		try {
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());
			eventFilter.setEventFilterMaxEvent(maxEvent);
			TestLog.info("Evet filter start time and max event are set ");
		} catch (Exception e) {
			FolderListSuite.printErrorMessage(e);
		}

		try {
			eventList1 = (DVBEventList) service1.getServiceEventList(eventFilter);
			TestLog.info("getServiceEventList ");
		} catch (Exception e) {
			FolderListSuite.printErrorMessage(e);
		}
		
		//Get an evnt to be booked
		if(!eventList1.isEmpty()) {
			TestLog.info("eventList is not empty ");
			try {
				eventToBeBooked = (Event) eventList1.getCurrentElement();
				TestLog.info("event.name " + eventToBeBooked.getEventName());
			} catch (Exception e) {
				FolderListSuite.printErrorMessage(e);
			}
		}
		
		/* Book an event */
		xtvMngr = XTVManager.getInstance();
		recordHelper = new RecordHelper();
		try {
			TestLog.info("Adding event for booking ");
			EventLocator evntLoc = xtvMngr.addEventBooking(eventToBeBooked, bookingOptns);
			xtvMngr.commitEventBooking(evntLoc,BookingCommitOptions.IGNORE_ALL_CONFLICT);
			stall(WAIT_TIME_FOR_30SECS);
		} catch (Exception e) {
			FolderListSuite.printErrorMessage(e);
		}
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {
		DiskEvent dskEvnt = null;
		XTVEvent xtvEvent = null;
		XTVEventList xtvEventList = null;
		int loop_cnt = 0;
		
		TestLog.info(" [AddEventToFolderWhileBooking][XTVEventNotification] Received notification type " + type);
		if(XTVEventNotificationType.BOOKED == type) {
			TestLog.info("Event is booked");
			/* get the xtv event list */
			try {
				xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.RECORD);
			} catch (Exception e) {
				FolderListSuite.printErrorMessage(e);
			}	

			if (null == xtvEventList){
				TestLog.info("[CreateFolderAddAnEvent][execute()] Getting xtv Event List returned NULL ");
			} else {
				TestLog.info("[CreateFolderAddAnEvent][execute()] Got xtv Event List size " + xtvEventList.size());
				loop_cnt = xtvEventList.size();
				try {
					loop_cnt--;
					/* Getting recorded events from list */
					while(loop_cnt > 0) {
						xtvEvent = (XTVEvent) xtvEventList.elementAt(loop_cnt);
						TestLog.info("xtvEvent name " + xtvEvent.getName());
						loop_cnt--;
					}
				} catch (Exception e) {
					FolderListSuite.printErrorMessage(e);
				}
			}				
			xtvEvent = (XTVEvent) xtvEventList.elementAt(1);
			TestLog.info("check if folder contains this event : " + xtvEvent.getName());
			dskEvnt = (DiskEvent)xtvEvent;
			status = ccFolder.contains(dskEvnt);
			stall(0);
		}
	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {
		TestLog.info(" [AddEventToFolderWhileBooking][recordNotification] Received notification type " + type);
		
	}
	
	public void streamStateChanged(int streamType, int newState) {

		TestLog.info("streamstateChanged callback");
		TestLog.info("streamType : " + streamType + " newState : " + newState);

		if ((streamType == StreamType.LIVE)
				&& (newState == StreamStateListener.STREAM_STARTED)) {
			TestLog.info("stream started..");
		}

		if ((streamType == StreamType.RB_PLAYBACK)
				&& (newState == StreamStateListener.STREAM_STARTED)) {
			TestLog.info("rb playback stream started..");
		}
	}
	
	public void unInit() {
		TestLog.info("FolderList_003_AddEventToFolderWhileBooking Inside uninit");
		
		//Clean up activity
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
	    
	    //Stop the running stream if any GK: check if required
	    try {
			StreamManager.getInstance().getStream().stop();
		} catch (StreamException e1) {
			TestLog.info("Stream Exception");
			e1.printStackTrace();
		}
		
		//Deregister listeners
	    try {
	    	XTVManager.getInstance().deRegisterXTVListener(XTVManager.XTV_NOTIFY_ALL_MASK, this);
			recordHelper.deRegisterRecordListener(this, this);
		} catch (InvalidParameterException e) {
			FolderListSuite.printErrorMessage(e);
		}
	    System.gc();
	    
		if(status) {
			TestLog.info("FolderList_003_AddEventToFolderWhileBooking PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_003_AddEventToFolderWhileBooking FAIL");
			setResult(FAIL);
		}
		
	}

}
