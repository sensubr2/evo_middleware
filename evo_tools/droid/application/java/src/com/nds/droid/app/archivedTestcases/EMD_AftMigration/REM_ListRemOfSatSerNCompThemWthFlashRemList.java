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
 * 	 Project Name   	:	 PDLLite_EMD         
 * 	 Task/Module Name 	:	 Reminders(migration)
 * 	 File Name			:	 REM_ListRemOfSatSerNCompThemWthFlashRemList.java            
 * 	 Author				:	 Basawaraj                  
 * 	 Date				:	 Oct 4, 2015           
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
import com.nds.epg.si.event.Event;
import com.nds.epg.xtvsi.BookingException;

/**
 * Title: 
 * List reminders from planner DB and compare them with reminders listed from flash read
 * 
 * Steps: 
 * please refer comments written over methods init(), execute() and uninit()  
 * 
 * Validation:
 *    - reminder search should be success
 *    - reminder list size should be > 0
 *    - flash read should be success
 *    - reminders listed from search results and reminders listed from flash read should match
 * 
 * Sequence of running this test case
 * 1) first run "REM_BookMultiRemOfSatSerNListThemNWriteToFlash" test case(with EMD = off) from suite "Bef_Migration".
 * 2) reboot box and than run "REM_ListRemOfSatSerNCompThemWthFlashRemList" test case(with EMD = on) from suite "Aft_Migration"
 * 3) these tests perform software migration use cases from EMD = off build to EMD = on build
 *
 */

public class REM_ListRemOfSatSerNCompThemWthFlashRemList extends TestCase implements GlobalSearchListener {

	private String TN = "REM_ListRemOfSatSerNCompThemWthFlashRemList, ";

	// global search fields
	private int MAX_EVENT_TO_BOOK_FOR_REM = 3;
	private ContentOriginFilter[] originFilters = null;
	private GlobalSearchFilter gsFilter;
	private SortCriteria sortCriteria;
	private GlobalSearchManager gsManger;
	private GlobalSearchProvider gsProvider;
	private GlobalSearchResultList gsResultList;
	private DVRFilter[] dvrFilterArray = null;
	
	private String[] gRemListFrmPlannerDb;
	private String[] gRemListFromFlash = new String[MAX_EVENT_TO_BOOK_FOR_REM];
	private boolean gFlashRead = false;
	private boolean gRemindersSearchSuccess = false;
	private int gRemindersListSize = 0;	

	/*
	 * 1) perform search to list booked reminders from planner DB
	 * 2) read reminder list from flash(reminder list written to flash from test case REM_BookMultipleRemFrmSatSerNWriteToFlash)
	 * 
	 */
	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = false;
		
		log("init, start");
		
		// perform search to list booked events
		log("execute, performSearchToListBookedRem() called");
		performSearchToListBookedRem();
		
		// 20 sec delay added for below operations
		// search to complete, flash read and delete file from flash 
		stall(20 * 1000);
		
		status = true;
		log("init, end, status = " + status);
		return (status);
	}

	/*
	 * 1) delete booked reminders
	 *  
	 */
	public void execute() {
		log("execute, start");
		
		// delete booked reminders
		deleteBookedReminders();
		
		// 6 sec delay added to make sure reminder events are deleted completely
		stall(6 * 1000);
		
		log("execute, end");			
	}

	/*
	 * 1) validation
	 *    - reminder search should be success
	 *    - reminder list size should be > 0
	 *    - flash read should be success
	 *    - reminders listed from search results and reminders listed from flash read should match
	 * 
	 * 2) cleanup
	 *    - stop search and dispose
	 */
	public void unInit() {
		log("unInit, start");
		
		validation();
		cleanupSearch();
		
		log("unInit, end");		
	}	
	
	private void validation(){
		log("validation, start");

		log("validation, gRemindersSearchSuccess = " + gRemindersSearchSuccess);
		log("validation, gRemindersListSize = " + gRemindersListSize);
		log("validation, gFlashRead = " + gFlashRead);
		for(int i = 0; i < MAX_EVENT_TO_BOOK_FOR_REM; i++){
			log("validation, gRemListFromFlash[" + i +  "] = " + gRemListFromFlash[i] + ", gRemListFrmPlannerDb[" + i + "] = " + gRemListFrmPlannerDb[i]);
		}		
		
		if((gRemindersSearchSuccess == true) &&
				(gRemindersListSize == MAX_EVENT_TO_BOOK_FOR_REM) &&
				(gFlashRead == true) &&
				(gRemListFromFlash[0].equals(gRemListFrmPlannerDb[0])) &&
				(gRemListFromFlash[1].equals(gRemListFrmPlannerDb[1])) &&
				(gRemListFromFlash[2].equals(gRemListFrmPlannerDb[2])) ){
			setResult(PASS);
			log("validation, PASS");
		}else{
			setResult(FAIL);
			log("validation, FAIL");
		}
		
		log("validation, end");
	}
	
	private void cleanupSearch(){
		log("cleanupSearch, start");

		if (gsProvider != null) {
			try {
				log("cleanupSearch, gsProvider.stopSearch() called");
				gsProvider.stopSearch();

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
		//gsFilter.setMaxResults(MAX_RESULTS);
		//gsFilter.setThreshold(MAX_RESULTS);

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
		if ((gsResultList != null) && (gsResultList.size() == MAX_EVENT_TO_BOOK_FOR_REM)) {
			gRemListFrmPlannerDb = new String[gsResultList.size()];
			gRemindersListSize = gsResultList.size();
			
			for (int i = 0; i < gsResultList.size(); i++) {
				gsResult = (SearchResultItem) gsResultList.elementAt(i);

				if (gsResult != null) {

					Content content = gsResult.getContent();
					if (content != null) {
						//log("onGlobalSearchRetrieval, content.getSource = "
							//	+ content.getSource());

						switch (content.getSource()) {

							case ContentSourceType.TYPE_RECORDED:
								Event event = (Event) content;
								log("onGlobalSearchRetrieval, Booked event name frm planner DB[" + i + "] = "
										+ event.getEventName());
								gRemListFrmPlannerDb[i] = event.getEventName();
								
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
			
			// read reminders event list from flash
			log("onGlobalSearchRetrieval, readFromFlash() called");
			readFromFlash();
			
		}else{
			log("onGlobalSearchRetrieval, !!!!! gsResultList is NULL OR gsResultList.size is ZERO = " + gsResultList.size());
		}
		
		// stop & destroy search
		log("onGlobalSearchRetrieval, cleanupSearch() called");
		cleanupSearch();
		
		log("onGlobalSearchRetrieval, end");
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
			gRemindersSearchSuccess = true;
			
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
					log("onGlobalSearchStart, globalSearchProvider, ZERO result count = "
									+ totalResultCount);
					log("onGlobalSearchStart, cleanupSearch() called");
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
		log("onGlobalSearchStart end");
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
		String fileName = "DroidReminderList.bin";
		int fileSize = 0; // fileSize is ZERO as mode is read only		
		
		try {
			
			//log("readFromFlash, booked reminder events to be read from flash are:");
			//log("readFromFlash, gRemListFrmPlannerDb[0] = " + gRemListFrmPlannerDb[0]);
			//log("readFromFlash, gRemListFrmPlannerDb[1] = " + gRemListFrmPlannerDb[1]);
			//log("readFromFlash, gRemListFrmPlannerDb[2] = " + gRemListFrmPlannerDb[2]);
			
			// open/create file in read mode
			log("readFromFlash, ffsManager.getFile() called");
			FFSFile ffsFile = ffsManager.getFile(fileName, ffsManager.FILE_MODE_READ, fileSize);			
			if(ffsFile != null){
				// read from flash
				byte eventName1[] = new byte[gRemListFrmPlannerDb[0].length()];
				byte eventName2[] = new byte[gRemListFrmPlannerDb[1].length()];
				byte eventName3[] = new byte[gRemListFrmPlannerDb[2].length()];
				
				log("readFromFlash, ffsFile.read() called");
				ffsFile.read(eventName1, gRemListFrmPlannerDb[0].length(), 0);						
				ffsFile.read(eventName2, gRemListFrmPlannerDb[1].length(), gRemListFrmPlannerDb[0].length());						
				ffsFile.read(eventName3, gRemListFrmPlannerDb[2].length(), (gRemListFrmPlannerDb[0].length() + gRemListFrmPlannerDb[1].length()));
								
				gRemListFromFlash[0] = new String(eventName1);
				gRemListFromFlash[1] = new String(eventName2);
				gRemListFromFlash[2] = new String(eventName3);
				
				log("readFromFlash, reminder event names read from flash are:");
				log("readFromFlash, read, gRemListFromFlash[0] = " + gRemListFromFlash[0]);
				log("readFromFlash, read, gRemListFromFlash[1] = " + gRemListFromFlash[1]);
				log("readFromFlash, read, gRemListFromFlash[2] = " + gRemListFromFlash[2]);
				
				log("readFromFlash, ffsFile.delete() - called");
				ffsFile.delete();
				
				gFlashRead = true;
				
			}else{
				log("readFromFlash, ffsFile is NULL !!!!!");
			}
			
		} catch (IllegalArgumentException e) {
			log("readFromFlash, IllegalArgumentException !!!!! = "
					+ e.getMessage());
			e.printStackTrace();
		} catch (FFSException e) {
			log("readFromFlash, FFSException !!!!! = "
					+ e.getMessage() + ", ExceptionId = " + e.getExceptionId());
			e.printStackTrace();
		}
		
		log("readFromFlash, end");
	}

	private void deleteBookedReminders(){
		log("deleteBookedReminders, start");
		
		// delete all reminders
		try {
			log("deleteBookedReminders, ReminderOperartion.deleteAllReminders called");
			ReminderOperartion.deleteAllReminders();
		} catch (InvalidParameterException e) {
			log("deleteBookedReminders, InvalidParameterException is occured !!!!! "
					+ e.getMessage());
			e.printStackTrace();
		} catch (BookingException e) {
			log("deleteBookedReminders, BookingException is occured !!!!! "
					+ e.getMessage());
			e.printStackTrace();
		}		
		
		log("deleteBookedReminders, end");
	}
	
	private void log(String msg) {
		//System.out.println(TN + msg);
		TestLog.debug(TN + msg);
	}
}
