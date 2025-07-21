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
 * File Name			:	 TBR_BookOnceEvtNWriteToFlash.java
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
import com.nds.epg.xtvsi.BookingCommitOptions;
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
 * Title: Test case to Book future TBR Once for record, list TBR once booked events from planner,
 * 			and write booked TBR once event name from planner db to flash.		
 * 
 * Note: This test case is for EMD_off to EMD_on migration use case
 * 	- This test to be run with EMD_OFF build tree
 *  - after running this test, run TBR_ListOnceEvtNValiAgnstFlashData.java test 
 *  	with EMD_ON build tree from EMD_AftMigration suite
 */

public class TBR_BookOnceEvtNWriteToFlash extends TestCase implements
		XTVEventListener {

	private ServiceLocator locator;
	private XTVManager xtvm;
	private GSASearchHelper gsaHelper;
	private SortCriteria sortCriteria;
	private String TN = "TBR_BookOnceEvtNWriteToFlash, ";
	private int startTime = 0;
	
	private int plannerListCountAfterBooking = -1;
	private int plannerListCountAfterCancel = -1;

	private boolean bookingListFlag = true;
	private boolean deleteListFlag = true;

	private int gServiceNumOfEventToBeBooked;
	private String gServiceNameOfEventToBeBooked;
	
	private boolean isDvbServiceAvailable;
	private String gEventNameToBeBooked;
	private boolean isBookingSuccess;
	private String gBookedEventName;
	private int gBookedForRecordCount;
	private String gBookedEventNameFrmPlanner;
	//private int gBookedEventChNumFrmPlanner;
	//private String gBookedEventChNameFrmPlanner;
	private boolean isBookedNPlannerEvtLocatorMatch;
	private boolean isBookedNPlannerEvtStartTimeMatch;	
	private boolean isFlashWriteSuccess;
	

	public boolean init(String sequenceId, TestCaseParam param) {
		log("init start");
		
		log("init, configureServiceLocator called");
		configureServiceLocator();

		log("init, configureAndBookEventForRecord called");
		configureAndBookEventForRecord();

		log("init end");
		stall(20 * 1000);
		return true;
	}

	public void execute() {
		log("execute, start");
		
		if((isBookingSuccess == true) &&
				(plannerListCountAfterBooking > 0)){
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
		
		log("validation, isDvbServiceAvailable = " + isDvbServiceAvailable);
		log("validation, isBookingSuccess = " + isBookingSuccess);
		log("validation, gEventNameToBeBooked = " + gEventNameToBeBooked);		
		log("validation, gBookedEventName = " + gBookedEventName);
		log("validation, gBookedEventNameFrmPlanner = " + gBookedEventNameFrmPlanner);
		log("validation, gBookedForRecordCount = " + gBookedForRecordCount);
		log("validation, plannerListCountAfterBooking = " + plannerListCountAfterBooking);
		log("validation, isBookedNPlannerEvtLocatorMatch = " + isBookedNPlannerEvtLocatorMatch);	
		log("validation, isBookedNPlannerEvtStartTimeMatch = " + isBookedNPlannerEvtStartTimeMatch);
		log("validation, isFlashWriteSuccess = " + isFlashWriteSuccess);

		if((isDvbServiceAvailable == true) &&
				(isBookingSuccess == true) &&
				(gEventNameToBeBooked.equals(gBookedEventName)) &&
				(gBookedEventName.equals(gBookedEventNameFrmPlanner)) &&
				(gBookedForRecordCount == plannerListCountAfterBooking) &&
				(isBookedNPlannerEvtLocatorMatch == true) &&
				(isBookedNPlannerEvtStartTimeMatch == true) &&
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

			String title = "TBR_" + startTime;
			gEventNameToBeBooked = title;
			log("configureAndBookEventForRecord, setManualRecordTitle = " + title);
			bookingOption.setManualRecordTitle(title);

			log("configureAndBookEventForRecord, setManualRecordFrequency, ManualRecordFrequency.ONCE");
			bookingOption.setManualRecordFrequency(ManualRecordFrequency.ONCE);

			int duration = 10 * 60 * 1000; // 10 min record duration 
			log("configureAndBookEventForRecord, setManualRecordDuration duration = " + duration + " msec");
			bookingOption.setManualRecordDuration(duration);

			if ((locator != null) && (bookingOption != null)) {
				log("configureAndBookEventForRecord, addManualBooking called");
				EventLocator eventLocator = xtvm.addManualBooking(locator, bookingOption);
				if(eventLocator != null){
					log("configureAndBookEventForRecord, commitEventBooking called");
					xtvm.commitEventBooking(eventLocator,
							BookingCommitOptions.IGNORE_ALL_CONFLICT);
				}else{
					log("configureAndBookEventForRecord, eventLocator is null !!!!!");
				}
			}
			log("configureAndBookEventForRecord, end");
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
		dvrFilters[0].setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_SINGLE_TBR);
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
						//gBookedEventChNumFrmPlanner = event.getEventChannelNumber();
						//gBookedEventChNameFrmPlanner = event.getEventChannelName();

						XTVEventLocator xtvEventLocator = (XTVEventLocator) event
								.getEventLocator();
						try {
							if (xtvEventLocator.getServiceLocator().equal(locator)) {
								log("onGSACallback, Service Locator matches");
								isBookedNPlannerEvtLocatorMatch = true;
							} else {
								log("onGSACallback, Different Service Locator !!!!!");
							}

							log("onGSACallback, before booking event start time = " + event.getEventStartTime()/60 + ", booked event start time = " + startTime/60);
							if ((event.getEventStartTime()/60) == (startTime/60)) {
								log("onGSACallback, Start Time Matching for first booked event");
								isBookedNPlannerEvtStartTimeMatch = true;
							}else{
								log("onGSACallback, Start Time miss matches as events are off next days .. this log is fine");
							}

						} catch (InvalidLocatorException e) {
							log("onGSACallback, InvalidLocatorException occured"
									+ e.getMessage() + "  " + e.getMessageId());
							e.printStackTrace();
						}

						//log("onGSACallback, deleteRecordedContent called");
						//deleteRecordedContent(event);
					}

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
		String fileName = "DroidTBROnceList.bin";
		int fileSize = 1024;		
		
		try {
			// open/create file in read and write mode
			log("writeToFlash, ffsManager.getFile() called");
			FFSFile ffsFile = ffsManager.getFile(fileName, ffsManager.FILE_MODE_READ_WRITE, fileSize);
			if(ffsFile != null){
				// write to flash
				log("writeToFlash, Booked Reminder events to be written to flash are:");
				log("writeToFlash, gBookedEventNameFrmPlanner = " + gBookedEventNameFrmPlanner);
				
				log("writeToFlash, ffsFile.write() called");
				ffsFile.write(gBookedEventNameFrmPlanner.getBytes(), gBookedEventNameFrmPlanner.length(), 0);				
								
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
				
				log("readFromFlash, read, locEventName = " + locEventName);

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
		}
	}
	
	private void log(String msg) {
		TestLog.info(TN + msg);
		//System.out.println(TN + msg);
	}
}
