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
 * File Name			:	 TBR_ListOnceEvtNValiAgnstFlashData.java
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
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVManager;

/**
 * Title: Test case to list future TBR Once booked events from planner, 
 * 		read booked TBR Once event name from flash and compare against planner list.		
 * 
 * Note: This test case is for EMD_off to EMD_on migration use case
 * 	- This test to be run with EMD_ON build tree
 *  - after running TBR_BookOnceEvtNWriteToFlash.java test from EMD_BefMigration suite  
 *  	with EMD_OFF build tree, run this test with EMD_ON build tree 
 *  	
 */

public class TBR_ListOnceEvtNValiAgnstFlashData extends TestCase implements
		XTVEventListener {

	private XTVManager xtvm;
	private GSASearchHelper gsaHelper;
	private SortCriteria sortCriteria;
	private String TN = "TBR_ListOnceEvtNValiAgnstFlashData, ";
	
	private int plannerListCountAfterBooking = -1;
	private String gBookedEventNameFrmPlanner;
	private boolean isCancelBookingSuccess;
	private int gRecordCancledCount;
	private boolean isFlashReadSuccess;
	private String gTBROnceEventNameReadFrmFlash;
	
	// below variables are not used in this test
	private boolean bookingListFlag = true;
	private String gEventNameToBeBooked;
	private boolean isBookingSuccess;
	private String gBookedEventName;
	private int gBookedForRecordCount;
	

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
		
		if(plannerListCountAfterBooking > 0){
			log("execute, readFromFlash called");
				
			readFromFlash();
			
			stall(3 * 1000);
		}else{
			log("execute, planner result count is ZERO !!!!!");
		}
		
		log("execute, end");		
	}

	public void unInit() {
		log("unInit start");
		
		validation();
		
		cleanup();

		log("unInit end");
	}

	private void validation(){
		log("validation, start ========================");
		
		log("validation, plannerListCountAfterBooking = " + plannerListCountAfterBooking);		
		log("validation, isCancelBookingSuccess = " + isCancelBookingSuccess);
		log("validation, gRecordCancledCount = " + gRecordCancledCount);
		log("validation, isFlashReadSuccess = " + isFlashReadSuccess);
		log("validation, gBookedEventNameFrmPlanner = " + gBookedEventNameFrmPlanner);
		log("validation, gTBROnceEventNameReadFrmFlash = " + gTBROnceEventNameReadFrmFlash);
		if(gBookedEventNameFrmPlanner.equals(gTBROnceEventNameReadFrmFlash)){
			log("validation, event name from planner db and Flash data match");
		}else{
			log("validation, event name from planner db and Flash data miss match !!!!!");
		}

		if((plannerListCountAfterBooking == 1) &&
				(isCancelBookingSuccess == true) &&
				(gRecordCancledCount == 1) &&
				(isFlashReadSuccess == true) &&
				(gBookedEventNameFrmPlanner.equals(gTBROnceEventNameReadFrmFlash)))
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
	
	

	private void performSearchToListPlannerEvent() {
		log("performSearchToListPlannerEvent, start");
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
		dvrFilters[0].setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_SINGLE_TBR);
		dvrFilters[0].setEventStatus(ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK);

		globalSearchFilter.setDVRFilters(dvrFilters);
		log("performSearchToListPlannerEvent, startGSASearch called");
		gsaHelper.startGSASearch(globalSearchFilter, sortCriteria,
				new gsaSearchListener(), true);
	}

	private class gsaSearchListener implements GSAResultListener {
		

		public void onGSACallback(GlobalSearchResultList list) {
			log("onGSACallback, start");
			SearchResultItem resultItem = null;

			if(bookingListFlag == true){
				bookingListFlag = false;

				log("onGSACallback, get Planner List for booked, list.size = " + list.size());
				plannerListCountAfterBooking = list.size();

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

						gBookedEventNameFrmPlanner = event.getName();
						
						log("onGSACallback, deleteRecordedContent called");
						deleteRecordedContent(event);
					}
				}else{
					log("onGSACallback, list.size is ZERO !!!!! for booked list");
				}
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
		globalSearchFilter.setThreshold(7);

		log("getGSPlannerFilter end");
		return globalSearchFilter;
	}

	private void deleteRecordedContent(Event plannerEvent) {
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
		
		log("deleteRecordedContent, end");
	}
	
	// commented as its was added for testing purpose	
	private void readFromFlash(){
		log("readFromFlash, start");
		
		FFSManager ffsManager = FFSManager.getInstance();
		String fileName = "DroidTBROnceList.bin";
		int fileSize = 0; // fileSize is ZERO as mode is read only		
		
		try {
			// open/create file in read mode
			log("readFromFlash, ffsManager.getFile() called");
			FFSFile ffsFile = ffsManager.getFile(fileName, ffsManager.FILE_MODE_READ, fileSize);
			if(ffsFile != null){
				// read from flash
				byte eventName[] = new byte[gBookedEventNameFrmPlanner.length()];
				
				log("readFromFlash, ffsFile.read() called");
				ffsFile.read(eventName, gBookedEventNameFrmPlanner.length(), 0);			
				
				String locEventName = null;
				locEventName = new String(eventName);
				gTBROnceEventNameReadFrmFlash = locEventName;
				log("readFromFlash, read, locEventName = " + locEventName);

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
			log("xtvEventNotification, gEventNameToBeBooked = " + gEventNameToBeBooked);

			if (xtvEvent != null && gEventNameToBeBooked.equals(xtvEvent.getEventName())) {				
				log("xtvEventNotification, XTVEventNotificationType.BOOKED >>>>>>>>>>>>>>>");
				gBookedEventName = xtvEvent.getEventName();
				isBookingSuccess = true;
				gBookedForRecordCount++;		
			}
			
			log("xtvEventNotification, performSearchToListPlannerEvent called");
			performSearchToListPlannerEvent();
		}

		if ((type == XTVEventNotificationType.CANCELED) &&
				(eventPropertyType == BookingType.MANUAL_RECORD)) {
			log("xtvEventNotification, XTVEventNotificationType.CANCELED >>>>>>>>>>>>>>>");
			gRecordCancledCount++;
			isCancelBookingSuccess = true;			
		}
	}

	private void log(String msg) {
		TestLog.info(TN + msg);
		//System.out.println(TN + msg);
	}
}
