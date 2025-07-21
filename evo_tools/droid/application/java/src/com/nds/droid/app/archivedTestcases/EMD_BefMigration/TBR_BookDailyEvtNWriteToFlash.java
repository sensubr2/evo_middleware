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
 * File Name			:	 TBR_BookDailyEvtNWriteToFlash.java
 * Author				:	 Basawaraj
 * Date					:	 Jan 12, 2016
 * ***************************************************************************
 */
package com.nds.droid.app.testcases.EMD_BefMigration;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.epg.xtvsi.BookingOptionsImpl;
import com.nds.droid.app.helper.GSAResultListener;
import com.nds.droid.app.helper.GSASearchHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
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
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceFilter;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.ManualRecordFrequency;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVManager;

/**
 * Title: Test case to Book future TBR Daily for record, list TBR Daily booked events from planner,
 * 			and write booked TBR Daily event name from planner db to flash.		
 * 
 * Note: This test case is for EMD_off to EMD_on migration use case
 * 	- This test to be run with EMD_OFF build tree
 *  - after running this test, run TBR_ListDailyEvtNValiAgnstFlashData.java test 
 *  	with EMD_ON build tree from EMD_AftMigration suite
 */

public class TBR_BookDailyEvtNWriteToFlash extends TestCase implements
		XTVEventListener {

	private int TBR_DAILY_EVT_BOOK_COUNT = 7;
	private ServiceLocator locator;
	private XTVManager xtvm;
	private GSASearchHelper gsaHelper;
	private SortCriteria sortCriteria;
	private String TN = "TBR_BookDailyEvtNWriteToFlash, ";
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
	private boolean isBookingNPlannerEvtNameMatch;
	

	public boolean init(String sequenceId, TestCaseParam param) {
		log("init start");
	
		log("init, configureServiceLocator called");
		configureServiceLocator();

		log("init, configureAndBookEventForRecord called");
		configureAndBookEventForRecord();

		log("init end");
		stall(25 * 1000);
		return true;
	}

	public void execute() {
		log("execute, start");
		
		if((isBookingSuccess == true) &&
				(plannerListSize > 0)){
			log("execute, writeToFlash called");
			writeToFlash();
			
			/*
			// commented as its was added for testing purpose 			 
			readFromFlash();
			*/
		}else{
			log("execute, either booking failed or planner result count is ZERO !!!!!");
		}
		
		log("execute, end");
		stall(3 * 1000);
	}

	public void unInit() {
		log("unInit start");
		
		validation();
		
		cleanup();

		log("unInit end");
	}

	private void validation(){
		log("validation, start ========================");
		
		log("validation, validateEvtName called");
		validateEvtName();
		
		log("validation, isDvbServiceAvailable = " + isDvbServiceAvailable);
		log("validation, isBookingSuccess = " + isBookingSuccess);
		log("validation, gBookedForRecordCount = " + gBookedForRecordCount);
		log("validation, gBookedEventFrmPlannerCount = " + gBookedEventFrmPlannerCount);		
		log("validation, plannerListSize = " + plannerListSize);		
		log("validation, isBookedNPlannerEvtLocatorMatch = " + isBookedNPlannerEvtLocatorMatch);	
		log("validation, gEventLocMatchCount = " + gEventLocMatchCount);	
		log("validation, isBookingNPlannerEvtNameMatch = " + isBookingNPlannerEvtNameMatch);
		log("validation, isFlashWriteSuccess = " + isFlashWriteSuccess);

		if((isDvbServiceAvailable == true) &&
				(isBookingSuccess == true) &&
				(gBookedForRecordCount == gBookedEventFrmPlannerCount) &&
				(plannerListSize == TBR_DAILY_EVT_BOOK_COUNT) &&
				(isBookedNPlannerEvtLocatorMatch == true) &&
				(gEventLocMatchCount == TBR_DAILY_EVT_BOOK_COUNT) &&
				(isBookingNPlannerEvtNameMatch == true) &&
				(isFlashWriteSuccess == true))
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
		locator = null;
		
		log("cleanup, end");		
	}
	
	private boolean validateEvtName(){
		log("validateEvtName, start");
		boolean status = true;
		
		if(gBookedEventNameFrmPlanner[0].equals(gBookedEventName[0])){
			log("validateEvtName, 1st event name matched");
		}else{
			log("validateEvtName, 1st event name miss matched !!!!!");
			status = false;
		}
		
		if(gBookedEventNameFrmPlanner[1].equals(gBookedEventName[1])){
			log("validateEvtName, 2nd event name matched");
		}else{
			log("validateEvtName, 2nd event name miss matched !!!!!");
			status = false;
		}
		
		if(gBookedEventNameFrmPlanner[2].equals(gBookedEventName[2])){
			log("validateEvtName, 3rd event name matched");
		}else{
			log("validateEvtName, 3rd event name miss matched !!!!!");
			status = false;
		}
		
		if(gBookedEventNameFrmPlanner[3].equals(gBookedEventName[3])){
			log("validateEvtName, 4th event name matched");
		}else{
			log("validateEvtName, 4th event name miss matched !!!!!");
			status = false;
		}

		if(gBookedEventNameFrmPlanner[4].equals(gBookedEventName[4])){
			log("validateEvtName, 5th event name matched");
		}else{
			log("validateEvtName, 5th event name miss matched !!!!!");
			status = false;
		}
		
		if(gBookedEventNameFrmPlanner[5].equals(gBookedEventName[5])){
			log("validateEvtName, 6th event name matched");
		}else{
			log("validateEvtName, 6th event name miss matched !!!!!");
			status = false;
		}
		
		if(gBookedEventNameFrmPlanner[6].equals(gBookedEventName[6])){
			log("validateEvtName, 7th event name matched");
		}else{
			log("validateEvtName, 7th event name miss matched !!!!!");
			status = false;
		}

		if(status == true){
			isBookingNPlannerEvtNameMatch = true;
		}

		log("validateEvtName, end status = " + status);
		
		return status;
	}
	
	private void configureAndBookEventForRecord() {
		log("configureAndBookEventForRecord, start");		
		
		xtvm = XTVManager.getInstance();

		try {
			log("configureAndBookEventForRecord, registerXTVListener called");
			xtvm.registerXTVListener(XTVManager.XTV_NOTIFY_ALL_MASK, this);
			
			BookingOptions bookingOption = new BookingOptionsImpl();

			bookingOption.setBookingType(BookingType.MANUAL_RECORD);

			startTime = EPGTime.getUTCCurrentTime() + 4 * 60 * 60; // record start time 4 hrs from current time

			log("configureAndBookEventForRecord, StartTime(hrs:min:sec) = " +
										EPGTime.getHour(startTime) + " : " +
										EPGTime.getMinute(startTime) + " : " +
										EPGTime.getSecond(startTime));

			log("configureAndBookEventForRecord, setManualRecordStartTime startTime = " + startTime);
			bookingOption.setManualRecordStartTime(startTime);

			String title = "TBR_Daily_" + startTime;
			gEventNameToBeBooked = title;
			log("configureAndBookEventForRecord, setManualRecordTitle = " + title);
			bookingOption.setManualRecordTitle(title);
			
			log("configureAndBookEventForRecord, setManualRecordFrequency, ManualRecordFrequency.DAILY");
			bookingOption.setManualRecordFrequency(ManualRecordFrequency.DAILY);

			int duration = 10 * 60 * 1000; // 10 min record duration 
			log("configureAndBookEventForRecord, setManualRecordDuration duration = " + duration + " msec");
			bookingOption.setManualRecordDuration(duration);

			if ((locator != null) && (bookingOption != null)) {
				log("configureAndBookEventForRecord, addManualRecurrenceBooking called");
				xtvm.addManualRecurrenceBooking(locator, bookingOption);
			}

			log("configureAndBookEventForRecord end");

		} catch (InvalidParameterException e) {
			log("configureAndBookEventForRecord, InvalidParameterException occured"
					+ e.getMessageId());
			e.printStackTrace();
		} catch (BookingException e) {
			log("configureAndBookEventForRecord, BookingException occured"
					+ e.getMessageId());
			e.printStackTrace();
		}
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

						gBookedEventNameFrmPlanner[gBookedEventFrmPlannerCount] = event.getName();
						gBookedEventFrmPlannerCount++;

						XTVEventLocator xtvEventLocator = (XTVEventLocator) event
								.getEventLocator();
						try {
							if (xtvEventLocator.getServiceLocator().equal(locator)) {
								log("onGSACallback, Service Locator matches");
								isBookedNPlannerEvtLocatorMatch = true;
								gEventLocMatchCount++;
							} else {
								log("onGSACallback, Different Service Locator !!!!!");
								isBookedNPlannerEvtLocatorMatch = false;
							}

						} catch (InvalidLocatorException e) {
							log("onGSACallback, InvalidLocatorException occured"
									+ e.getMessage() + "  " + e.getMessageId());
							e.printStackTrace();
						}

						/* commented as its was added for testing purpose 
						log("onGSACallback, deleteRecordedContent called");
						deleteRecordedContent(event);
						*/
					}					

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
		globalSearchFilter.setThreshold(7);

		log("getGSPlannerFilter end");
		return globalSearchFilter;
	}


	private void configureServiceLocator() {

		log("configureServiceLocator start");
		ServiceFilter serviceFilter = EPGServiceListFilter
				.getEPGServiceListFilter();
		ServiceListFactory serviceListFactory = ServiceListFactory
				.getInstance();
		CompositeServiceFilter compositeServiceFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		try {
			serviceFilter.setServiceFilterStartChannelNumber(1);
			serviceFilter.setServiceFilterEndChannelNumber(1000);
			compositeServiceFilter.add(serviceFilter);
			EPGServiceList epgServiceList = serviceListFactory
					.getEPGServiceList(compositeServiceFilter);

			log("configureServiceLocator, epgServiceList.size = "
					+ epgServiceList.size());
			DVBService service = null;
			for (int serviceIndex = 0; serviceIndex < epgServiceList.size(); serviceIndex++) {
				service = (DVBService) epgServiceList.get(serviceIndex);
				if (service.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_SATELLITE) {

					log("configureServiceLocator, service channel Number = "
							+ service.getServiceChannelNumber());
					log("configureServiceLocator, service name = " + service.getServiceName());
					isDvbServiceAvailable = true;
					gServiceNumOfEventToBeBooked = service.getServiceChannelNumber();
					gServiceNameOfEventToBeBooked  = service.getServiceName();

					locator = service.getServiceLocator();
					break;
				}
			}

			if(service != null){
				log("configureServiceLocator, tuneToChannel called");
				tuneToChannel(service);
			}else{
				log("configureServiceLocator, service is null !!!!!");
			}

			log("configureServiceLocator end");
		} catch (InvalidParameterException e) {
			log("configureServiceLocator, IllegalArgumentException is occured !!!!!"
					+ e.getMessageId());
		} catch (ObjectNotCreatedException e) {
			log("configureServiceLocator, ObjectNotCreatedException is occured !!!!!"
					+ e.getMessage());
		} catch (InvalidServiceException e) {
			log("configureServiceLocator, InvalidServiceException is occured !!!!!"
					+ e.getMessageId());
		}
	}

	private void tuneToChannel(DVBService service) {
		log("tuneToChannel start");
		try {
			log("tuneToChannel, tune called");
			StreamManager.getInstance().tune(service.getServiceLocator(), true);
			log("tuneToChannel, end");
		} catch (InvalidLocatorException e) {
			e.printStackTrace();
			log("tuneToChannel, InvalidLocatorException occured !!!!!" + e.getMessageId());
		} catch (StreamException e) {
			e.printStackTrace();
			log("tuneToChannel, Streamexception occured !!!!!" + e.getMessageId());
		}
	}

	private void writeToFlash(){
		log("writeToFlash, start");
				
		FFSManager ffsManager = FFSManager.getInstance();
		String fileName = "DroidTBRDailyList.bin";
		int fileSize = 1024;		
		
		try {
			// open/create file in read and write mode
			log("writeToFlash, ffsManager.getFile() called");
			FFSFile ffsFile = ffsManager.getFile(fileName, ffsManager.FILE_MODE_READ_WRITE, fileSize);
			if(ffsFile != null){
				// write to flash
				log("writeToFlash, Booked TBR events to be written to flash");					
				log("writeToFlash, ffsFile.write() called");
				
				log("writeToFlash, gBookedEventNameFrmPlanner[0] = " + gBookedEventNameFrmPlanner[0]);
				ffsFile.write(gBookedEventNameFrmPlanner[0].getBytes(), gBookedEventNameFrmPlanner[0].length(), 0);				
				
				log("writeToFlash, gBookedEventNameFrmPlanner[1] = " + gBookedEventNameFrmPlanner[1]);
				ffsFile.write(gBookedEventNameFrmPlanner[1].getBytes(), gBookedEventNameFrmPlanner[1].length(), gBookedEventNameFrmPlanner[0].length());				

				log("writeToFlash, gBookedEventNameFrmPlanner[2] = " + gBookedEventNameFrmPlanner[2]);
				ffsFile.write(gBookedEventNameFrmPlanner[2].getBytes(), gBookedEventNameFrmPlanner[2].length(), gBookedEventNameFrmPlanner[1].length());				

				log("writeToFlash, gBookedEventNameFrmPlanner[3] = " + gBookedEventNameFrmPlanner[3]);
				ffsFile.write(gBookedEventNameFrmPlanner[3].getBytes(), gBookedEventNameFrmPlanner[3].length(), gBookedEventNameFrmPlanner[2].length());				

				log("writeToFlash, gBookedEventNameFrmPlanner[4] = " + gBookedEventNameFrmPlanner[4]);
				ffsFile.write(gBookedEventNameFrmPlanner[4].getBytes(), gBookedEventNameFrmPlanner[4].length(), gBookedEventNameFrmPlanner[3].length());			

				log("writeToFlash, gBookedEventNameFrmPlanner[5] = " + gBookedEventNameFrmPlanner[5]);
				ffsFile.write(gBookedEventNameFrmPlanner[5].getBytes(), gBookedEventNameFrmPlanner[5].length(), gBookedEventNameFrmPlanner[4].length());			

				log("writeToFlash, gBookedEventNameFrmPlanner[6] = " + gBookedEventNameFrmPlanner[6]);
				ffsFile.write(gBookedEventNameFrmPlanner[6].getBytes(), gBookedEventNameFrmPlanner[6].length(), gBookedEventNameFrmPlanner[5].length());			

				isFlashWriteSuccess = true;

			}else{
				log("writeToFlash, ffsFile is NULL !!!!!");
			}
			
		} catch (IllegalArgumentException e) {
			log("writeToFlash, IllegalArgumentException !!!!! = "
					+ e.getMessage());
			e.printStackTrace();
		} catch (FFSException e) {
			log("writeToFlash, FFSException !!!!! = "
					+ e.getMessage());
			e.printStackTrace();
		}
		
		log("writeToFlash, end");
	}
	
/*	
	// commented as its was added for testing purpose	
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
				
				String locEvent1Name = null;
				String locEvent2Name = null;
				String locEvent3Name = null;
				String locEvent4Name = null;
				String locEvent5Name = null;
				String locEvent6Name = null;
				String locEvent7Name = null;
				
				locEvent1Name = new String(event1Name);
				locEvent2Name = new String(event2Name);
				locEvent3Name = new String(event3Name);
				locEvent4Name = new String(event4Name);
				locEvent5Name = new String(event5Name);
				locEvent6Name = new String(event6Name);
				locEvent7Name = new String(event7Name);
				
				log("readFromFlash, read, locEvent1Name = " + locEvent1Name);
				log("readFromFlash, read, locEvent2Name = " + locEvent2Name);
				log("readFromFlash, read, locEvent3Name = " + locEvent3Name);
				log("readFromFlash, read, locEvent4Name = " + locEvent4Name);
				log("readFromFlash, read, locEvent5Name = " + locEvent5Name);
				log("readFromFlash, read, locEvent6Name = " + locEvent6Name);
				log("readFromFlash, read, locEvent7Name = " + locEvent7Name);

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
*/
/*	
 	// commented as its was added for testing purpose
	private void deleteRecordedContent(Event plannerEvent) {
		log("deleteRecordedContent start");
		try {
			if (plannerEvent != null) {
				log("deleteRecordedContent, cancelXTVEvent called with CancelOption.DELETE");
				xtvm.cancelXTVEvent(plannerEvent.getEventLocator(),
						CancelOption.DELETE);
				
				//eventDeletedSuccessful = true;
			} else {
				log("deleteRecordedContent, plannerEvent is null !!!!!");
			}
		} catch (InvalidParameterException e) {
			log("deleteRecordedContent, InvalidParameterException " + e.getMessageId());
		} catch (BookingException e) {
			log("deleteRecordedContent, BookingException " + e.getMessageId());
		}
	}
*/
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
			log("xtvEventNotification, XTVEventNotificationType.CANCELED >>>>>>>>>>>>>>>");
		}
	}
	
	private void log(String msg) {
		TestLog.info(TN + msg);
		//System.out.println(TN + msg);
	}
}
