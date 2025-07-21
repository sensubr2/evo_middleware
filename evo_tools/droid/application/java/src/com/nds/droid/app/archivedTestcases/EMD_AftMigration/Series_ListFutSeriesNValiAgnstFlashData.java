/*****************************************************************************
 *  
Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 * 	 Project Name   	:	 EMD         
 * 	 Task/Module Name 	:	 Series(migration)
 * 	 File Name			:	 Series_ListFutSeriesNValiAgnstFlashData.java            
 * 	 Author				:	 Basawaraj                  
 * 	 Date				:	 Jan 12, 2016           
 *****************************************************************************/
package com.nds.droid.app.testcases.EMD_AftMigration;

import com.nds.core.content.Content;
import com.nds.core.content.ContentOriginType;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.app.helper.Constants;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.ffs.FFSException;
import com.nds.epg.ffs.FFSFile;
import com.nds.epg.ffs.FFSManager;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.ContentOriginFilter;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVManager;


/**
 * Title: Test case to list series booked events from planner, read series event name from flash
 * 			 and compare against planner list.		
 * 
 * Note: This test case is for EMD_off to EMD_on migration use case
 * 	- This test to be run with EMD_ON build tree
 *  - after running Series_BookFutSeriesNWriteToFlash.java test from EMD_BefMigration suite  
 *  	with EMD_OFF build tree, run this test with EMD_ON build tree 
 *  	
 */

public class Series_ListFutSeriesNValiAgnstFlashData extends TestCase implements GlobalSearchListener, XTVEventListener {

	private String TN = "Series_ListFutSeriesNValiAgnstFlashData, ";
	
	private int NUM_SERIES_EVENTS_FOR_VALIDATION = 2;

	// global search fields
	private ContentOriginFilter[] originFilters = null;
	private GlobalSearchFilter gsFilter;
	private SortCriteria sortCriteria;
	private GlobalSearchManager gsManger;
	private GlobalSearchProvider gsProvider;
	private GlobalSearchResultList gsResultList;
	private DVRFilter[] dvrFilterArray = null;

	private XTVManager xtvManager;		

	// validation fields
	private int gPlannerListSize;
	private String gPlannerEvents[] = new String[NUM_SERIES_EVENTS_FOR_VALIDATION];	
	private int plannerEvtCount;
	private boolean isCancelBookingSuccess;
	private int gCancelBookingCount;
	private String gSeriesEvtName1ReadFrmFlash = null;
	private String gSeriesEvtName2ReadFrmFlash = null;
	private String gSeriesEvtName3ReadFrmFlash = null;
	private boolean isFlashReadSuccess;
	private boolean isEvtNameFrmPlannerNFlasReadMatch;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = false;
		log("init, start");
		
		log("init, registering for registerXTVListener");

		try {
			xtvManager = XTVManager.getInstance();	
			
			xtvManager.registerXTVListener(XTVManager.XTV_NOTIFY_ALL_MASK, this);

		} catch (InvalidParameterException e) {
			log("init, InvalidParameterException occured !!!!! " + e.getMessageId());
			e.printStackTrace();
		}
		
		// list booking from planner 
		log("init, performSearchToListBookedSeries() called");
		performSearchToListBookedSeries();		
		
		status = true;
		
		stall(40 * 1000);
		log("init, end, status = " + status);
		return status;
	}

	public void execute() {
		log("execute, start");
		
		if(gPlannerListSize > 0)
		{
			// read from flash  
			log("execute, readFromFlash() called");
			readFromFlash();			
			
			stall(10 * 1000);
		}else{
			log("execute, readFromFlash not called as gPlannerListSize is ZERO !!!!!");
		}
		
		log("execute, end");
	}

	public void unInit() {
		log("unInit, start");
		
		cleanup();
		validation();		
		
		log("unInit, end");
	}
	
	private boolean validateEvtName(){
		log("validateEvtName, start");
		boolean status = true;
		
		log("validateEvtName, gSeriesEvtName1ReadFrmFlash = " + gSeriesEvtName1ReadFrmFlash + ", gPlannerEvents[0] = " + gPlannerEvents[0]);
		if(gSeriesEvtName1ReadFrmFlash.equals(gPlannerEvents[0])){
			log("validateEvtName, 1st event name matched");
		}else{
			log("validateEvtName, 1st event name miss matched !!!!!");
			status = false;
		}
		
		log("validateEvtName, gSeriesEvtName2ReadFrmFlash = " + gSeriesEvtName2ReadFrmFlash + ", gPlannerEvents[1] = " + gPlannerEvents[1]);
		if(gSeriesEvtName2ReadFrmFlash.equals(gPlannerEvents[1])){
			log("validateEvtName, 2nd event name matched");
		}else{
			log("validateEvtName, 2nd event name miss matched !!!!!");
			status = false;
		}
		
		/*
		log("validateEvtName, gSeriesEvtName3ReadFrmFlash = " + gSeriesEvtName3ReadFrmFlash + ", gPlannerEvents[2] = " + gPlannerEvents[2]);
		if(gSeriesEvtName3ReadFrmFlash.equals(gPlannerEvents[2])){
			log("validateEvtName, 3rd event name matched");
		}else{
			log("validateEvtName, 3rd event name miss matched !!!!!");
			status = false;
		}
		*/

		if(status == true){
			isEvtNameFrmPlannerNFlasReadMatch = true;
		}

		log("validateEvtName, end status = " + status);
		
		return status;
	}
	
	private void validation(){
		log("validation, start");		
		
		log("validation, gPlannerListSize = " + gPlannerListSize);
		log("validation, isFlashReadSuccess = " + isFlashReadSuccess);
		log("validation, validateEvtName() = " + validateEvtName());
		log("validation, isEvtNameFrmPlannerNFlasReadMatch = " + isEvtNameFrmPlannerNFlasReadMatch);
		log("validation, isCancelBookingSuccess = " + isCancelBookingSuccess);
		log("validation, gCancelBookingCount = " + gCancelBookingCount);
		

		if((gPlannerListSize > 0) &&
			(isFlashReadSuccess == true) &&			
			(isEvtNameFrmPlannerNFlasReadMatch == true) &&
			(isCancelBookingSuccess == true) &&
			(gCancelBookingCount > 0)
		){
			setResult(PASS);
			log("validation, test case PASS");
		}else{
			setResult(FAIL);
			log("validation, test case FAIL");
		}
		
		log("validation, end");
	}
	
	private void cleanupSearch(){
		log("cleanupSearch, start");

		if (gsProvider != null) {
			try {
				log("cleanupSearch, gsProvider.dispose() called");
				gsProvider.dispose();

			} catch (GlobalSearchException e) {
				log("cleanupSearch, !!!!! GlobalSearchException occured = "
						+ e.getMessageId());
			}
		}

		gsFilter = null;
		sortCriteria = null;
		gsManger = null;	
		gsResultList = null;
		originFilters = null;
		dvrFilterArray = null;

		System.gc();

		log("cleanupSearch, end");
	}

	private void cleanup(){
		log("cleanup, start");
	
		try {
			log("cleanUp, deRegisterXTVListener called");
			xtvManager.deRegisterXTVListener(XTVManager.XTV_NOTIFY_ALL_MASK, this);
		
		} catch (InvalidParameterException e) {
			log("cleanUp, InvalidParameterException is occured !!!!!" + e.getMessageId());
			e.printStackTrace();
		}

		log("cleanup, end");
	}

	
	private void deleteSeriesBooking(XTVEvent event) {
		log("deleteSeriesBooking, start");
		try {
			if(event != null){
				log("deleteSeriesBooking, cancelXTVEvent called");
				xtvManager.cancelXTVEvent(event.getEventLocator(), CancelOption.DELETE_ALL_EPISODES_RETAIN_RECORDED);
			}else{
				log("deleteSeriesBooking, event is null !!!!!");
			}
		} catch (InvalidParameterException e) {
			log("deleteSeriesBooking, InvalidParameterException " + e.getMessageId());
			e.printStackTrace();
		} catch (BookingException e) {
			log("deleteSeriesBooking, BookingException " + e.getMessageId());
			e.printStackTrace();
		}
		log("deleteSeriesBooking, end");
	}

	private void performSearchToListBookedSeries(){
		log("performSearchToListBookedSeries, start");

		// set origin filters
		originFilters = new ContentOriginFilter[1];
		setOriginFilterToListBookedSeries(originFilters);

		// set dvr filters
		dvrFilterArray = new DVRFilter[1];
		setDvrFilterToListBookedSeries(dvrFilterArray);
		
		// set global search filters
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setGsFilterToListBookedSeries(gsFilter, originFilters, dvrFilterArray);

		// set sort filters
		sortCriteria = new SortCriteria();
		setSortCriteria(sortCriteria);

		// perform search for listing booked reminders
		performSearch(gsFilter, sortCriteria);

		log("performSearchToListBookedSeries, end");
	}
	
	private void setOriginFilterToListBookedSeries(ContentOriginFilter[] originFilters) {
		log("setOriginFilterToListBookedSeries, start");

		int[] origins = new int[1];

		// set origin filters to list booked reminders
		originFilters[0] = ContentOriginFilter
				.getContentOriginFilter(SourceType.RECORDED);
		origins[0] = ContentOriginType.LOCAL;
		originFilters[0].setOrigin(origins);

		log("setOriginFilterToListBookedSeries, end");
	}

	private void setDvrFilterToListBookedSeries(DVRFilter[] dvrFilterArray){
		log("setDvrFilterToListBookedSeries, start");

		dvrFilterArray[0] = DVRFilter.getDVRFilter();
		dvrFilterArray[0]
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_SERIES);
		dvrFilterArray[0]
				.setEventStatus(ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK);

		log("setDvrFilterToListBookedSeries, end");
	}
	
	private void setGsFilterToListBookedSeries(GlobalSearchFilter gsFilter,
			ContentOriginFilter[] originFilters, DVRFilter[] dvrFilters) {
		log("setGsFilterToListBookedSeries, start");

		// set search filters
		gsFilter.setContentOriginFilters(originFilters);
		gsFilter.setDVRFilters(dvrFilters);		
		gsFilter.setSource(SourceType.ALL);
		gsFilter.setSearchLanguage("eng");
		gsFilter.setTimeLimit(Constants.WAIT_TIME_3_SEC);

		log("setGsFilterToListBookedSeries, end");
	}

	private void setSortCriteria(SortCriteria sortCriteria) {
		log("setSortCriteria, start");

		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);

		log("setSortCriteria, end");
	}

	private void performSearch(GlobalSearchFilter gsFilter,
			SortCriteria sortCriteria) {
		log("performSearch, start");

		try {
			gsManger = GlobalSearchManager.getInstance();
			gsProvider = gsManger.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);

			log("performSearch, startSearch called >>>>>>>>>>>>>>>>>>>>>>>>>>>");
			gsProvider.startSearch();

		} catch (GlobalSearchException e) {
			log("performSearch, !!!!! GlobalSearchException on startSearch = "
					+ e.getMessageId() + "e.getMessage = " + e.getMessage());
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			log("performSearch, !!!!! IllegalArgumentException on getGlobalSearchProvider = "
					+ e.getMessage());
			e.printStackTrace();
		}

		log("performSearch, end");
	}



	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		log("onGlobalSearchStart, start status = " + status);

		if(status == SearchStatus.INITIATED) {
			log("onGlobalSearchStart, Search INITIATED");
		}

		if(status == SearchStatus.IN_PROGRESS) {
			log("onGlobalSearchStart, Search IN_PROGRESS");
		}
		
		if (status == SearchStatus.COMPLETED) {			
			log("onGlobalSearchStart, Search COMPLETED <<<<<<<<<<<<<<<<<<<<<<<<<<");

			try {
				int totalResultCount = 0;
				totalResultCount = globalSearchProvider.getResultCount();
				log("onGlobalSearchStart, globalSearchProvider, totalResultCount = "
								+ totalResultCount);

				if (totalResultCount > 0) {
					RetrievalConfig retrievalConfig = new RetrievalConfig();
					retrievalConfig.setSize(totalResultCount);
					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

					globalSearchProvider.retrievePage(retrievalConfig);					
				} else {
					log("onGlobalSearchStart, cleanupSearch() on called ZERO result count = " + totalResultCount);
					cleanupSearch();					
				}
			} catch (GlobalSearchException e) {
				log("onGlobalSearchStart, GlobalSearchException !!!!!, while getResultCount/retrievePage: "
								+ e.getMessageId() + " message "
								+ e.getMessage());
				e.printStackTrace();
			} catch (IllegalArgumentException e) {
				log("onGlobalSearchStart, IllegalArgumentException !!!!!, while retrievePage "
								+ e.getMessage());
			}
		}
		log("onGlobalSearchStart, end");
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		SearchResultItem gsResult;
		
		log("onGlobalSearchRetrieval, start, status = " + status);
		try {
			gsResultList = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			log("onGlobalSearchRetrieval, GlobalSearchException !!!!! while getSearchResultList = "
							+ e.getMessageId());
		}
		
		log("onGlobalSearchRetrieval, gsResultList.size = "
				+ gsResultList.size());
		gPlannerListSize = gsResultList.size();
		if ((gsResultList != null) && (gsResultList.size() > 0)) {			
			XTVEvent event = null;
			for (int i = 0; i < gsResultList.size(); i++) {
				gsResult = (SearchResultItem) gsResultList.elementAt(i);

				if (gsResult != null) {

					Content content = gsResult.getContent();
					if (content != null) {
						log("onGlobalSearchRetrieval, content.getSource = "
								+ content.getSource());

						switch (content.getSource()) {
						
							case ContentSourceType.TYPE_RECORDED:
								event = (XTVEvent) content;
								log("onGlobalSearchRetrieval, Booked XTV event name[" + i + "] = "
										+ event.getName());
								if(plannerEvtCount < NUM_SERIES_EVENTS_FOR_VALIDATION){
									gPlannerEvents[plannerEvtCount] = event.getName();
									log("onGlobalSearchRetrieval, gPlannerEvents[" + plannerEvtCount + "] = "
											+ gPlannerEvents[plannerEvtCount]);
									plannerEvtCount++;
								}
								
								break;
			
							default:
								log("onGlobalSearchRetrieval, Invalid ContentSourceType !!!!!");
								break;
						}
					}else{
						log("onGlobalSearchRetrieval, content is null");
					}
				} else {
					log("onGlobalSearchRetrieval, gsResult is null");
				}			
			}
			
			// delete series booking
			log("onGlobalSearchRetrieval, deleteSeriesBooking() called");			
			deleteSeriesBooking(event);
			
			// stop & destroy search
			log("onGlobalSearchRetrieval, cleanupSearch() called after result retrieval");
			cleanupSearch();			
		}else{
			log("onGlobalSearchRetrieval, !!!!! gsResultList is NULL OR gsResultList.size not as expected");
		}
		
		log("onGlobalSearchRetrieval, end");
	}
	
	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		log("onGlobalSearchClose, start, status = " + status);

		if(status == SearchStatus.DISPOSE_SUCCESS) {
			log("onGlobalSearchClose, Search DISPOSE_SUCCESS");
		}

		log("onGlobalSearchClose, end");
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		log("onGlobalSearchError, start, status = " + status);		
		log("onGlobalSearchError, end");
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		log("onGlobalSearchExpand, start, status = " + status);
		log("onGlobalSearchExpand, end");
	}
	
	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {

		log("onGlobalSearchStop, start status = " + status);

		if(status == SearchStatus.STOP_SUCCESS) {
			log("onGlobalSearchStop, Search STOP_SUCCESS");
		}

		if(status == SearchStatus.STOP_FAILED) {
			log("onGlobalSearchStop, Search STOP_FAILED");
		}

		try {
			log("onGlobalSearchStop, gsProvider.dispose called");
			gsProvider.dispose();
		} catch (GlobalSearchException e) {
			log("onGlobalSearchStop, GlobalSearchException !!!!! for gsProvider.dispose = "
					+ e.getMessage());
			e.printStackTrace();
		}

		gsProvider = null;
		log("onGlobalSearchStop, end");
	}
	
	/**
	 * get event from event locator.
	 * @param eventLocator
	 * @return
	 */
	private Event getEventFromEventLocator(EventLocator eventLocator) {
		log("getEventFromEventLocator, start");
		Event xtvEvent = null;
		try {
			xtvEvent = xtvManager.getXTVEvent((XTVEventLocator) eventLocator);
		} catch (com.nds.epg.appbase.InvalidLocatorException e) {
			log("getEventFromEventLocator, InvalidLocatorException " + e.getMessageId());
			e.printStackTrace();
		} catch (BookingException e) {
			log("getEventFromEventLocator, BookingException " + e.getMessageId());
			e.printStackTrace();
		}

		log("getEventFromEventLocator, end");
		return xtvEvent;
	}
	
	
	/**
	 * notification of XTV Events
	 */
	public void xtvEventNotification(EventLocator eventLocator, int type, int eventPropertyType) {
			log("xtvEventNotification, callback received " + " type = " + type + " eventPropertyType = " + eventPropertyType);

		if ((type == XTVEventNotificationType.BOOKED) && 
				(eventPropertyType == BookingType.SERIES_RECORD)) {
			log("xtvEventNotification, XTVEventNotificationType.BOOKED");	
		}
		
		if (type == XTVEventNotificationType.UPDATED) {
			log("xtvEventNotification, XTVEventNotificationType.UPDATED");
		}
		
		if (type == XTVEventNotificationType.CANCELED) {
			log("xtvEventNotification, XTVEventNotificationType.CANCELED");	
			isCancelBookingSuccess = true;
			gCancelBookingCount++;
		}
	}


	private void readFromFlash(){
		log("readFromFlash, start");
		
		FFSManager ffsManager = FFSManager.getInstance();
		String fileName = "DroidSeriesBookList.bin";
		int fileSize = 0; // fileSize is ZERO as mode is read only		
		
		try {
			// open/create file in read mode
			log("readFromFlash, ffsManager.getFile() called");
			FFSFile ffsFile = ffsManager.getFile(fileName, ffsManager.FILE_MODE_READ, fileSize);
			if(ffsFile != null){
				// read from flash
				byte eventName1[] = new byte[gPlannerEvents[0].length()];
				byte eventName2[] = new byte[gPlannerEvents[1].length()];
				//byte eventName3[] = new byte[gPlannerEvents[2].length()];
				
				log("readFromFlash, ffsFile.read() called");
				ffsFile.read(eventName1, gPlannerEvents[0].length(), 0);
				ffsFile.read(eventName2, gPlannerEvents[1].length(), gPlannerEvents[0].length());
				//ffsFile.read(eventName3, gPlannerEvents[2].length(), (gPlannerEvents[0].length() + gPlannerEvents[1].length()));
				
				gSeriesEvtName1ReadFrmFlash = new String(eventName1);
				gSeriesEvtName2ReadFrmFlash = new String(eventName2);
				//gSeriesEvtName3ReadFrmFlash = new String(eventName3);
				
				log("readFromFlash, gSeriesEvtName1ReadFrmFlash = " + gSeriesEvtName1ReadFrmFlash);
				log("readFromFlash, gSeriesEvtName2ReadFrmFlash = " + gSeriesEvtName2ReadFrmFlash);
				//log("readFromFlash, gSeriesEvtName3ReadFrmFlash = " + gSeriesEvtName3ReadFrmFlash);			

				// flash file delete is called in other test case were read flash done 
				if(ffsFile != null){
					log("readFromFlash, ffsFile.delete() - called");
					ffsFile.delete();
				}
				
				isFlashReadSuccess = true;
			}else {
				log("readFromFlash, ffsFile is NULL !!!!!");
			}
			
		} catch (IllegalArgumentException e) {
			log("readFromFlash, IllegalArgumentException !!!!! = "
					+ e.getMessage());
			e.printStackTrace();
		} catch (FFSException e) {
			log("readFromFlash, FFSException !!!!! = "
					+ e.getMessage());
			e.printStackTrace();
		}
		
		log("readFromFlash, end");
	}

	
	private void log(String msg) {
		//System.out.println(TN + msg);
		TestLog.debug(TN + msg);
	}



}
