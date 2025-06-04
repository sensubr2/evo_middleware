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
 * 	 Task/Module Name 	:	 Reminders(migration)
 * 	 File Name			:	 REM_ListSingleRemNValiAgnstFlashData.java            
 * 	 Author				:	 Basawaraj                  
 * 	 Date				:	 Jan 12, 2016           
 *****************************************************************************/
package com.nds.droid.app.testcases.EMD_AftMigration;


import com.nds.core.content.Content;
import com.nds.core.content.ContentOriginType;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.app.helper.Constants;
import com.nds.droid.app.helper.ReminderOperartion;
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
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVManager;


/**
 * Title: Test case to list reminder booked events from planner, read reminder event name from flash
 * 			 and compare against planner list.		
 * 
 * Note: This test case is for EMD_off to EMD_on migration use case
 * 	- This test to be run with EMD_ON build tree
 *  - after running REM_BookSingleRemNWriteToFlash.java test from EMD_BefMigration suite  
 *  	with EMD_OFF build tree, run this test with EMD_ON build tree 
 *  	
 */

public class REM_ListSingleRemNValiAgnstFlashData extends TestCase implements  GlobalSearchListener, XTVEventListener {

	private String TN = "REM_ListSingleRemNValiAgnstFlashData, ";
	
	private int MAX_EVENT_TO_BOOK_FOR_REM = 1;
	private XTVManager xtvManager;
	
	// global search fields
	private ContentOriginFilter[] originFilters = null;
	private GlobalSearchFilter gsFilter;
	private SortCriteria sortCriteria;
	private GlobalSearchManager gsManger;
	private GlobalSearchProvider gsProvider;
	private GlobalSearchResultList gsResultList;
	private DVRFilter[] dvrFilterArray = null;	

	// validation fields
	private int gPlannerEventsListSize = -1;
	private boolean isPlannerEventsAvailable = false;
	private String[] gPlannerEvents;
	private boolean isFlashReadSuccess = false;
	private String gBookedEventNameReadFrmFlash = null;	
	private boolean isPlannerEventDeleteSuccess;

	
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
		
		log("init, performSearchToListBookedRem() called");
		performSearchToListBookedRem();
		
		status = true;
		stall(50 * 1000);
		log("init, end, status = " + status);
		return status;
	}


	public void execute() {
		log("execute, start");
		
		if(isPlannerEventsAvailable == true){
			log("execute, readFromFlash() called");
			readFromFlash();
			
			stall(5 * 1000);
		}else{
			log("execute, planner list not available !!!!!");
		}
		
		log("execute, end");
	}


	public void unInit() {
		log("unInit, start");
		
		validation();
		cleanup();
		
		log("unInit, end");
	}
	
	private void validation(){
		log("validation, start");
		
		log("validation, gPlannerEventsListSize = " + gPlannerEventsListSize);
		log("validation, isPlannerEventsAvailable = " + isPlannerEventsAvailable);
		if(gPlannerEvents[0] != null){
			log("validation, gPlannerEvents[0] name = " + gPlannerEvents[0]);
		}else{
			log("validation, gPlannerEvents[0] name is null !!!!!");
		}
		log("validation, isFlashReadSuccess = " + isFlashReadSuccess);
		if(gBookedEventNameReadFrmFlash != null){
			log("validation, gBookedEventNameReadFrmFlash name = " + gBookedEventNameReadFrmFlash);
		}else{
			log("validation, gBookedEventNameReadFrmFlash name is null !!!!!");
		}
		log("validation, isPlannerEventDeleteSuccess = " + isPlannerEventDeleteSuccess);


		if((gPlannerEventsListSize == 1) &&
			(isPlannerEventsAvailable == true) &&
			(isFlashReadSuccess == true) &&
			(gPlannerEvents[0].equals(gBookedEventNameReadFrmFlash)) &&
			(isPlannerEventDeleteSuccess == true)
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

		xtvManager = null;

		System.gc();
		
		log("cleanup, end");
	}

	
	private void deleteReminder(XTVEvent event) {
		log("deleteReminder, start");
		try {
			if (event != null) {
				log("deleteReminder, deleteReminder called for event name = " + event.getName());
				ReminderOperartion.deleteReminder(event);
			} else {
				log("deleteReminder, Event to delete is null");
			}
		} catch (InvalidParameterException e) {
			log("deleteReminder, InvalidParameterException " + e.getMessage());
			e.printStackTrace();
		} catch (BookingException e) {
			log("deleteReminder, BookingException " + e.getMessage());
			e.printStackTrace();
		} catch (Exception e) {
			log("deleteReminder, Exception " + e.getMessage());
		}
		log("deleteReminder, end");
	}
	
	
	private void performSearchToListBookedRem(){
		log("performSearchToListBookedRem, start");

		// set origin filters
		originFilters = new ContentOriginFilter[1];
		setOriginFilterToListBookedRem(originFilters);

		// set dvr filters
		dvrFilterArray = new DVRFilter[1];
		setDvrFilterToListBookedRem(dvrFilterArray);
		
		// set global search filters
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setGsFilterToListBookedRem(gsFilter, originFilters, dvrFilterArray);

		// set sort filters
		sortCriteria = new SortCriteria();
		setSortCriteria(sortCriteria);

		// perform search for listing booked reminders
		performSearch(gsFilter, sortCriteria);

		log("performSearchToListBookedRem, end");
	}
	
	private void setOriginFilterToListBookedRem(ContentOriginFilter[] originFilters) {
		log("setOriginFilterToListBookedRem, start");

		int[] origins = new int[1];

		// set origin filters to list booked reminders
		originFilters[0] = ContentOriginFilter
				.getContentOriginFilter(SourceType.RECORDED);
		origins[0] = ContentOriginType.LOCAL;
		originFilters[0].setOrigin(origins);

		log("setOriginFilterToListBookedRem, end");
	}

	private void setDvrFilterToListBookedRem(DVRFilter[] dvrFilterArray){
		log("setDvrFilterToListBookedRem, start");

		dvrFilterArray[0] = DVRFilter.getDVRFilter();
		dvrFilterArray[0]
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_REMINDER);
		dvrFilterArray[0]
				.setEventStatus(ContentFilterConstants.EVENT_STATUS_REMINDED_MASK
						| ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_REMINDER_MASK);

		log("setDvrFilterToListBookedRem, end");
	}
	
	private void setGsFilterToListBookedRem(GlobalSearchFilter gsFilter,
			ContentOriginFilter[] originFilters, DVRFilter[] dvrFilters) {
		log("setGsFilterToListBookedRem, start");

		// set search filters
		gsFilter.setContentOriginFilters(originFilters);
		gsFilter.setDVRFilters(dvrFilters);
		gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL);
		gsFilter.setSource(SourceType.ALL);
		gsFilter.setSearchLanguage("eng");
		gsFilter.setTimeLimit(Constants.WAIT_TIME_3_SEC);

		log("setGsFilterToListBookedRem, end");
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
		gPlannerEventsListSize = gsResultList.size();
		if ((gsResultList != null) && (gsResultList.size() == MAX_EVENT_TO_BOOK_FOR_REM)) {
			gPlannerEvents = new String[gsResultList.size()];			

			for (int i = 0; i < gsResultList.size(); i++) {
				gsResult = (SearchResultItem) gsResultList.elementAt(i);

				if (gsResult != null) {

					Content content = gsResult.getContent();
					if (content != null) {
						//log("onGlobalSearchRetrieval, content.getSource = "
							//	+ content.getSource());

						switch (content.getSource()) {

							case ContentSourceType.TYPE_RECORDED:
								XTVEvent event = (XTVEvent) content;
								log("onGlobalSearchRetrieval, Booked xtv event name[" + i + "] = "
										+ event.getName());
								gPlannerEvents[i] = event.getName();
								
								isPlannerEventsAvailable = true;								
								
								// delete the planner event
								log("onGlobalSearchRetrieval, deleteReminder called");
								deleteReminder(event);
								break;
			
							default:
								log("onGlobalSearchRetrieval, "
										+ "Invalid ContentSourceType !!!!!");
								break;
						}
					}else{
						log("onGlobalSearchRetrieval, content is null");
					}
				} else {
					log("onGlobalSearchRetrieval, gsResult is null");
				}			
			}
			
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

	
	private void readFromFlash(){
		log("readFromFlash, start");
		
		FFSManager ffsManager = FFSManager.getInstance();
		String fileName = "DroidSingleReminderList.bin";
		int fileSize = 0; // fileSize is ZERO as mode is read only		
		
		try {
			// open/create file in read mode
			log("readFromFlash, ffsManager.getFile() called");
			FFSFile ffsFile = ffsManager.getFile(fileName, ffsManager.FILE_MODE_READ, fileSize);
			if(ffsFile != null){
				// read from flash
				byte eventName1[] = new byte[gPlannerEvents[0].length()];
				
				log("readFromFlash, ffsFile.read() called");
				ffsFile.read(eventName1, gPlannerEvents[0].length(), 0);			
				
				gBookedEventNameReadFrmFlash = new String(eventName1);
				if(gBookedEventNameReadFrmFlash != null){
					log("readFromFlash, gBookedEventNameReadFrmFlash = " + gBookedEventNameReadFrmFlash);
					isFlashReadSuccess  = true;
				}else{
					log("readFromFlash, gBookedEventNameReadFrmFlash is null !!!!!");
				}

				// flash file delete is called in other test case were read flash done 
				if(ffsFile != null){
					log("readFromFlash, ffsFile.delete() - called");
					ffsFile.delete();
				}
			}else{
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
	
	
	/**
	 * notification of XTV Events
	 */
	public void xtvEventNotification(EventLocator eventLocator, int type, int eventPropertyType) {
			log("xtvEventNotification, callback received " + " type = " + type + " eventPropertyType = " + eventPropertyType);

		if (type == XTVEventNotificationType.BOOKED && eventPropertyType == BookingType.REMIND) {
			log("xtvEventNotification, XTVEventNotificationType.BOOKED >>>>>>>>>>>>>>>");
		}
		if (type == XTVEventNotificationType.UPDATED) {
			log("xtvEventNotification, XTVEventNotificationType.UPDATED");
		}
		if (type == XTVEventNotificationType.CANCELED && eventPropertyType == BookingType.REMIND) {
			log("xtvEventNotification, XTVEventNotificationType.CANCELED >>>>>>>>>>>>>");
			
			isPlannerEventDeleteSuccess = true;				
		}
	}
	
	private void log(String msg) {
		//System.out.println(TN + msg);
		TestLog.debug(TN + msg);
	}



}
