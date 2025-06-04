/**
 * **************************************************************************
 * <p/>
 * Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 * <p/>
 * P R O P R I E T A R Y        C O N F I D E N T I A L
 * <p/>
 * The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 * whose prior written permission its contents must not be published,adapted
 * or reproduced in any form or disclosed or issued to any third party.
 * ****************************************************************************
 * <p/>
 * Project Name   		:	 EMD
 * Task/Module Name 	:	 TBR(migration)
 * File Name			:	 TBR_ListDailyEvtNValiAgnstFlashData.java
 * Author				:	 Basawaraj
 * Date					:	 Jan 12, 2016
 * ***************************************************************************
 */
package com.nds.droid.app.testcases.EMD_AftMigration;

import com.nds.droid.app.helper.GSAResultListener;
import com.nds.droid.app.helper.GSASearchHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.ffs.FFSException;
import com.nds.epg.ffs.FFSFile;
import com.nds.epg.ffs.FFSManager;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVManager;

/**
 * Title: Test case to list future TBR Daily booked events from planner, 
 * 		read booked TBR Daily event name from flash and compare against planner list.		
 * 
 * Note: This test case is for EMD_off to EMD_on migration use case
 * 	- This test to be run with EMD_ON build tree
 *  - after running TBR_BookDailyEvtNWriteToFlash.java test from EMD_BefMigration suite  
 *  	with EMD_OFF build tree, run this test with EMD_ON build tree 
 *  	
 */

public class TBR_ListDailyEvtNValiAgnstFlashData extends TestCase implements
		XTVEventListener {

	private int TBR_DAILY_EVT_BOOK_COUNT = 7;
	private ServiceLocator locator;
	private XTVManager xtvm;
	private GSASearchHelper gsaHelper;
	private SortCriteria sortCriteria;
	private String TN = "TBR_ListDailyEvtNValiAgnstFlashData, ";
	private int startTime = 0;
	
	private int plannerListSize = -1;
	private int plannerListCountAfterCancel = -1;

	private boolean bookingListFlag = true;
	private boolean deleteListFlag = true;

	private int gServiceNumOfEventToBeBooked;
	private String gServiceNameOfEventToBeBooked;
	
	private boolean isDvbServiceAvailable;
	private String gEventNameToBeBooked;
	private boolean isBookingSuccess;
	private String[] gBookedEventName = new String[TBR_DAILY_EVT_BOOK_COUNT];
	private int gBookedForRecordCount;
	private String[] gBookedEventNameFrmPlanner = new String[TBR_DAILY_EVT_BOOK_COUNT];
	private int gBookedEventFrmPlannerCount;
	private boolean isBookedNPlannerEvtLocatorMatch;
	private int gEventLocMatchCount;
	private boolean isBookedNPlannerEvtStartTimeMatch;	
	private boolean isFlashWriteSuccess;
	private int gBookingCancelCount;
	private boolean isCancelBookingSuccess;
	private boolean isFlashReadSuccess;
	
	String gTBRDailyEventName1ReadFrmFlash = null;
	String gTBRDailyEventName2ReadFrmFlash = null;
	String gTBRDailyEventName3ReadFrmFlash = null;
	String gTBRDailyEventName4ReadFrmFlash = null;
	String gTBRDailyEventName5ReadFrmFlash = null;
	String gTBRDailyEventName6ReadFrmFlash = null;
	String gTBRDailyEventName7ReadFrmFlash = null;
	private boolean isEvtNameMatchFrmPlannerNFlash;
	private XTVEvent gPlannerEvents[] = new XTVEvent[TBR_DAILY_EVT_BOOK_COUNT];
	

	public boolean init(String sequenceId, TestCaseParam param) {
		log("init start");

		xtvm = XTVManager.getInstance();		
		
		try {
			log("init, registerXTVListener called");
			xtvm.registerXTVListener(XTVManager.XTV_NOTIFY_ALL_MASK, this);
		} catch (InvalidParameterException e) {
			log("init, InvalidParameterException occured "
					+ e.getMessageId());
			e.printStackTrace();
		}
		
		log("init, performSearchToListPlannerEvent called");
		performSearchToListPlannerEvent();

		log("init end");
		stall(10 * 1000);
		return true;
	}

	public void execute() {
		log("execute, start");
		
		if(plannerListSize > 0){
			log("execute, readFromFlash called");
				
			readFromFlash();
			
			stall(3 * 1000);
		}else{
			log("execute, planner result count is ZERO !!!!!");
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
		log("validation, start ========================");
		
		log("validation, validateEvtName called");
		validateEvtName();
		
		log("validation, plannerListSize = " + plannerListSize);
		log("validation, isCancelBookingSuccess = " + isCancelBookingSuccess);
		log("validation, gBookingCancelCount = " + gBookingCancelCount);
		log("validation, isFlashReadSuccess = " + isFlashReadSuccess);		
		log("validation, isEvtNameMatchFrmPlannerNFlash = " + isEvtNameMatchFrmPlannerNFlash);
		
		if((plannerListSize == TBR_DAILY_EVT_BOOK_COUNT) &&
				(isCancelBookingSuccess == true) &&
				(gBookingCancelCount == TBR_DAILY_EVT_BOOK_COUNT) &&				
				(isFlashReadSuccess == true) &&
				(isEvtNameMatchFrmPlannerNFlash == true))
		{			
			log("validation, Test case PASS");
			setResult(PASS);
		} else {
			log("validation, Test case FAIL");
			setResult(FAIL);
		}
		
		log("validation, end ========================");		
	}
	

	private void cleanup(){
		log("cleanup, start");		
		
		try {
			if(xtvm != null){
				log("cleanup, deRegisterXTVListener caleld");
				xtvm.deRegisterXTVListener(XTVManager.XTV_NOTIFY_ALL_MASK, this);
			}
		} catch (InvalidParameterException e) {
			log("cleanup, InvalidParameterException and id = "
					+ e.getMessageId());
		}
		xtvm = null;
		
		log("cleanup, end");		
	}
	
	private boolean validateEvtName(){
		log("validateEvtName, start");
		boolean status = true;
		
		if(gBookedEventNameFrmPlanner[0].equals(gTBRDailyEventName1ReadFrmFlash)){
			log("validateEvtName, 1st event name matched");
		}else{
			log("validateEvtName, 1st event name miss matched !!!!!");
			status = false;
		}
		
		if(gBookedEventNameFrmPlanner[1].equals(gTBRDailyEventName2ReadFrmFlash)){
			log("validateEvtName, 2nd event name matched");
		}else{
			log("validateEvtName, 2nd event name miss matched !!!!!");
			status = false;
		}
		
		if(gBookedEventNameFrmPlanner[2].equals(gTBRDailyEventName3ReadFrmFlash)){
			log("validateEvtName, 3rd event name matched");
		}else{
			log("validateEvtName, 3rd event name miss matched !!!!!");
			status = false;
		}
		
		if(gBookedEventNameFrmPlanner[3].equals(gTBRDailyEventName4ReadFrmFlash)){
			log("validateEvtName, 4th event name matched");
		}else{
			log("validateEvtName, 4th event name miss matched !!!!!");
			status = false;
		}

		if(gBookedEventNameFrmPlanner[4].equals(gTBRDailyEventName5ReadFrmFlash)){
			log("validateEvtName, 5th event name matched");
		}else{
			log("validateEvtName, 5th event name miss matched !!!!!");
			status = false;
		}
		
		if(gBookedEventNameFrmPlanner[5].equals(gTBRDailyEventName6ReadFrmFlash)){
			log("validateEvtName, 6th event name matched");
		}else{
			log("validateEvtName, 6th event name miss matched !!!!!");
			status = false;
		}
		
		if(gBookedEventNameFrmPlanner[6].equals(gTBRDailyEventName7ReadFrmFlash)){
			log("validateEvtName, 7th event name matched");
		}else{
			log("validateEvtName, 7th event name miss matched !!!!!");
			status = false;
		}

		if(status == true){
			isEvtNameMatchFrmPlannerNFlash = true;
		}

		log("validateEvtName, end status = " + status);
		
		return status;
	}
	
	private void performSearchToListPlannerEvent() {
		log("performSearchToListPlannerEvent start");
		int sourceType = SourceType.RECORDED;
		int searchField = SearchFields.TITLE;
		String languageCode = "eng";

		gsaHelper = new GSASearchHelper();
		sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);

		GlobalSearchFilter globalSearchFilter = getGSPlannerFilter(sourceType,
				searchField, languageCode);
		DVRFilter dvrFilters[] = new DVRFilter[1];
		dvrFilters[0] = DVRFilter.getDVRFilter();
		dvrFilters[0].setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_RECURRING_TBR);
		dvrFilters[0].setEventStatus(ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK);

		globalSearchFilter.setDVRFilters(dvrFilters);
		log("performSearchToListPlannerEvent, startGSASearch called");
		gsaHelper.startGSASearch(globalSearchFilter, sortCriteria,
				new gsaSearchListener(), true);
	}

	private class gsaSearchListener implements GSAResultListener {	


		public void onGSACallback(GlobalSearchResultList list) {
			log("onGSACallback start");
			SearchResultItem resultItem = null;

			if(bookingListFlag == true){
				bookingListFlag = false;

				log("onGSACallback, get Planner List for booked, list.size = " + list.size());
				plannerListSize = list.size();

				if (list.size() > 0) {

					while (list.hasNext()) {
						resultItem = (SearchResultItem) list.next();
						XTVEvent event = (XTVEvent) resultItem.getContent();
						log("onGSACallback, event name = " + event.getName());
						log("onGSACallback, event duration = "
								+ event.getEventDuration());
						log("onGSACallback, event start time = "
								+ event.getEventStartTime());
						log("onGSACallback, event channel name = "
								+ event.getEventChannelName());
						log("onGSACallback, event channel number = "
								+ event.getEventChannelNumber());

						gPlannerEvents[gBookedEventFrmPlannerCount] = event;
						gBookedEventNameFrmPlanner[gBookedEventFrmPlannerCount] = event.getName();
						gBookedEventFrmPlannerCount++;				
					}
					
					log("onGSACallback, deleteRecordedContent called");
					deleteRecordedContent(gPlannerEvents[gBookingCancelCount]);
					
					//log("onGSACallback, performSearchToListPlannerEvent is called after all the booking deletion is done");
					//performSearchToListPlannerEvent();
				}else{
					log("onGSACallback, list.size is ZERO !!!!! for booked list");
				}
			}else if(deleteListFlag == true){

				deleteListFlag = false;
				log("onGSACallback, get Planner List after delete, list.size = " + list.size());

				plannerListCountAfterCancel = list.size();
			}
		}
	}

	public GlobalSearchFilter getGSPlannerFilter(int sourceType,
			int searchField, String languageCode) {
		log("getGSPlannerFilter start");
		GlobalSearchFilter globalSearchFilter = GlobalSearchFilter
				.getGlobalSearchFilter();
		globalSearchFilter.setSource(sourceType);
		globalSearchFilter.setMaxResults(100);
		globalSearchFilter.setThreshold(10);

		log("getGSPlannerFilter end");
		return globalSearchFilter;
	}
		
	private void readFromFlash(){
		log("readFromFlash, start");
		
		FFSManager ffsManager = FFSManager.getInstance();
		String fileName = "DroidTBRDailyList.bin";
		int fileSize = 0; // fileSize is ZERO as mode is read only		
		
		try {
			// open/create file in read mode
			log("readFromFlash, ffsManager.getFile() called");
			FFSFile ffsFile = ffsManager.getFile(fileName, ffsManager.FILE_MODE_READ, fileSize);
			if(ffsFile != null){
				// read from flash
				byte event1Name[] = new byte[gBookedEventNameFrmPlanner[0].length()];
				byte event2Name[] = new byte[gBookedEventNameFrmPlanner[1].length()];
				byte event3Name[] = new byte[gBookedEventNameFrmPlanner[2].length()];
				byte event4Name[] = new byte[gBookedEventNameFrmPlanner[3].length()];
				byte event5Name[] = new byte[gBookedEventNameFrmPlanner[4].length()];
				byte event6Name[] = new byte[gBookedEventNameFrmPlanner[5].length()];
				byte event7Name[] = new byte[gBookedEventNameFrmPlanner[6].length()];
				
				log("readFromFlash, ffsFile.read() called");
				ffsFile.read(event1Name, gBookedEventNameFrmPlanner[0].length(), 0);
				ffsFile.read(event2Name, gBookedEventNameFrmPlanner[1].length(), gBookedEventNameFrmPlanner[0].length());
				ffsFile.read(event3Name, gBookedEventNameFrmPlanner[2].length(), gBookedEventNameFrmPlanner[1].length());
				ffsFile.read(event4Name, gBookedEventNameFrmPlanner[3].length(), gBookedEventNameFrmPlanner[2].length());
				ffsFile.read(event5Name, gBookedEventNameFrmPlanner[4].length(), gBookedEventNameFrmPlanner[3].length());
				ffsFile.read(event6Name, gBookedEventNameFrmPlanner[5].length(), gBookedEventNameFrmPlanner[4].length());
				ffsFile.read(event7Name, gBookedEventNameFrmPlanner[6].length(), gBookedEventNameFrmPlanner[5].length());
			
		
				gTBRDailyEventName1ReadFrmFlash = new String(event1Name);
				gTBRDailyEventName2ReadFrmFlash = new String(event2Name);
				gTBRDailyEventName3ReadFrmFlash = new String(event3Name);
				gTBRDailyEventName4ReadFrmFlash = new String(event4Name);
				gTBRDailyEventName5ReadFrmFlash = new String(event5Name);
				gTBRDailyEventName6ReadFrmFlash = new String(event6Name);
				gTBRDailyEventName7ReadFrmFlash = new String(event7Name);
				
				log("readFromFlash, read, gTBRDailyEventName1ReadFrmFlash = " + gTBRDailyEventName1ReadFrmFlash);
				log("readFromFlash, read, gTBRDailyEventName2ReadFrmFlash = " + gTBRDailyEventName2ReadFrmFlash);
				log("readFromFlash, read, gTBRDailyEventName3ReadFrmFlash = " + gTBRDailyEventName3ReadFrmFlash);
				log("readFromFlash, read, gTBRDailyEventName4ReadFrmFlash = " + gTBRDailyEventName4ReadFrmFlash);
				log("readFromFlash, read, gTBRDailyEventName5ReadFrmFlash = " + gTBRDailyEventName5ReadFrmFlash);
				log("readFromFlash, read, gTBRDailyEventName6ReadFrmFlash = " + gTBRDailyEventName6ReadFrmFlash);
				log("readFromFlash, read, gTBRDailyEventName7ReadFrmFlash = " + gTBRDailyEventName7ReadFrmFlash);

				// flash file delete is called in other test case were read flash done 
				if(ffsFile != null){
					log("readFromFlash, ffsFile.delete() - called");
					ffsFile.delete();
				}
				
				isFlashReadSuccess = true;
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

	private void deleteRecordedContent(XTVEvent plannerEvent) {
		log("deleteRecordedContent, start");
		try {
			if (plannerEvent != null) {
				log("deleteRecordedContent, cancelXTVEvent called with CancelOption.DELETE");
				xtvm.cancelXTVEvent(plannerEvent.getEventLocator(),
						CancelOption.DELETE);			
				
			} else {
				log("deleteRecordedContent, plannerEvent is null !!!!!");
			}
		} catch (InvalidParameterException e) {
			log("deleteRecordedContent, InvalidParameterException " + e.getMessageId());
		} catch (BookingException e) {
			log("deleteRecordedContent, BookingException " + e.getMessageId());
		}
	}

	private Event getEventFromEventLocator(EventLocator eventLocator) {
		log("getEventFromEventLocator, start");
		Event xtvEvent = null;
		try {
			xtvEvent = xtvm.getXTVEvent((XTVEventLocator) eventLocator);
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
	
	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {
		log("xtvEventNotification, type = " + type + ", eventPropertyType = " + eventPropertyType);
		
		if ((type == XTVEventNotificationType.BOOKED) &&
				(eventPropertyType == BookingType.MANUAL_RECORD)) {
			
			Event xtvEvent = getEventFromEventLocator(eventLocator);
			log("xtvEventNotification, XTVEvent = " + xtvEvent.getEventName());
			//log("xtvEventNotification, gEventNameToBeBooked = " + gEventNameToBeBooked);
			
			log("xtvEventNotification, XTVEventNotificationType.BOOKED = " + gBookedForRecordCount + " >>>>>>>>>>>>>>>");
			gBookedEventName[gBookedForRecordCount] = xtvEvent.getEventName();			
			if(gBookedForRecordCount == (TBR_DAILY_EVT_BOOK_COUNT - 1)){
				log("xtvEventNotification, TBR Daily Booking Success(7 events booked)");
				isBookingSuccess = true;
				
				log("xtvEventNotification, performSearchToListPlannerEvent called");
				performSearchToListPlannerEvent();
			}
			gBookedForRecordCount++;			
		}
		
		if ((type == XTVEventNotificationType.CANCELED) &&
				(eventPropertyType == BookingType.MANUAL_RECORD)) {
			log("xtvEventNotification, XTVEventNotificationType.CANCELED " + gBookingCancelCount + " >>>>>>>>>>>>>>>");
			
			//Event xtvEvent = getEventFromEventLocator(eventLocator);
			//log("xtvEventNotification, XTVEvent = " + xtvEvent.getEventName());			
			
			if(gBookingCancelCount == (TBR_DAILY_EVT_BOOK_COUNT - 1)){
				log("xtvEventNotification, TBR Daily Cancel Success(7 events canceled)");
				isCancelBookingSuccess = true;
			}
			
			gBookingCancelCount++;
			if(gBookingCancelCount < plannerListSize) {
				deleteRecordedContent(gPlannerEvents[gBookingCancelCount]);
			}			
		}
	}
	
	private void log(String msg) {
		TestLog.info(TN + msg);
		//System.out.println(TN + msg);
	}
}
