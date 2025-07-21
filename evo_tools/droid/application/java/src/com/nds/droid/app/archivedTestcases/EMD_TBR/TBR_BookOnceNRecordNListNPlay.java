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
 * Task/Module Name 	:	 TBR
 * File Name			:	 TBR_BookOnceNRecordNList.java
 * Author				:	 Ajayk
 * Date					:	 Oct 20, 2015
 * ***************************************************************************
 */
package com.nds.droid.app.testcases.EMD_TBR;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.epg.xtvsi.BookingOptionsImpl;
import com.nds.droid.app.helper.GSAResultListener;
import com.nds.droid.app.helper.GSASearchHelper;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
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
import com.nds.epg.stream.PlaybackConfig;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.BookingCommitOptions;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.ManualRecordFrequency;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVManager;

/**
 * Title;
 * Book TBR Once for nearest time N record it N List recorded events N playback it N Delete them
 * 
 * Steps:
 * 	please refer comments written over methods init(), execute() and
 * 	uninit()
 * 
 * Validation:
 * - Booking should be success
 * - booking event channel number and booked list channel number should match
 * - booking event channel name and booked list channel name should match
 * - booking event start time and searched event start time should match
 * - booking event locator and searched event locator should match
 * - booked search list count should be 1 and match with number of events being booked
 * - start recording and complete recording notification should be received to confirm recording done
 * - playback notification should come to confirm playback started
 * - booked event deletion should be success
 * - search count after deletion should be zero 
 * 
 */

public class TBR_BookOnceNRecordNListNPlay extends TestCase implements
		XTVEventListener, RecordListener, StreamStateListener {

	private ServiceLocator locator;
	private RecordHelper recordHelper;
	private XTVManager xtvm;
	private GSASearchHelper gsaHelper;
	private SortCriteria sortCriteria;
	private String TN = "TBR_BookOnceNRecordNListNPlay, ";
	private int startTime = 0;
	private boolean eventLocatorMatched;
	private boolean eventStartTimeMatched;
	private boolean eventBookedForRecording;
	private int plannerListCountAfterBooking = -1;
	private int plannerListCountAfterCancel = -1;
	private boolean eventDeletedSuccessful;

	private boolean bookingListFlag = true;
	private boolean deleteListFlag = true;

	private int gServiceNumOfEventToBeBooked;
	private String gServiceNameOfEventToBeBooked;
	private int gBookedEventChNum;
	private String gBookedEventChName;
	private int gBookedForRecordCount;
	private int gRecordCancledCount;
	private PlaybackConfig playBackConfig;
	private XTVEvent event;
	private boolean gPlaybackStarted;
	private boolean gRecordingStarted;
	private boolean gRecordingCompleted;
	
	/*
	 * - set RB depth to zero
	 * - get DVB service locator(later used for booking), tune to DVB service
	 * - set booking options for record with Once(start time 1 min from current time and 1 min duration)
	 * - let recording complete
	 * - perform search to list recorded(TBR for Once), search count should be 1, update validation fields,
     * - playback the recorded content till complete(1min) playback is done
	 */
	public boolean init(String sequenceId, TestCaseParam param) {
		log("init start");
		
		log("init, configureServiceLocator called");
		configureServiceLocator();
		
		log("init, configureAndBookEventForRecord called");
		configureAndBookEventForRecord();
		
		log("init end");
		
		// wait time includes, Booking(after 1 min), recording(for 1 min), and playback(for 1 min) 
		stall(4 * 60 * 1000);
		return true;
	}

	/*
	 * - delete the recorded events
	 * - again perform search to verify recorded event deleted, search count should be zero, update validation fields
	 * 
	 */
	public void execute() {
		log("execute start");
		
		if((event != null) && (eventBookedForRecording == true)){
			log("execute, deleteRecordedContent called");
			deleteRecordedContent(event);
			
			log("execute, performSearchToListPlannerEvent is called after all the booking deletion is done");
			performSearchToListPlannerEvent();			
		}
		
		log("execute end");
		stall(6 * 1000);
	}

	/*
	 * Validation:
	 * - Booking should be success
	 * - booking event channel number and booked list channel number should match
	 * - booking event channel name and booked list channel name should match
	 * - booking event start time and searched event start time should match
	 * - booking event locator and searched event locator should match
	 * - booked search list count should be 1 and match with number of events being booked
	 * - start recording and complete recording notification should be received to confirm recording done
     * - playback notification should come to confirm playback started
	 * - booked event deletion should be success
	 * - search count after deletion should be zero  
     * 
     * - perform the clean up
	 */
	public void unInit() {
		log("unInit start");
		
		log("unInit, Validation fields start ==========================");
		log("unInit, eventBookedForRecording = " + eventBookedForRecording);
		log("unInit, gServiceNumOfEventToBeBooked = " + gServiceNumOfEventToBeBooked);
		log("unInit, gBookedEventChNum = " + gBookedEventChNum);		
		log("unInit, gServiceNameOfEventToBeBooked = " + gServiceNameOfEventToBeBooked);
		log("unInit, gBookedEventChName = " + gBookedEventChName);
		log("unInit, eventStartTimeMatched = " + eventStartTimeMatched);
		log("unInit, eventLocatorMatched = " + eventLocatorMatched);
		log("unInit, plannerListCountAfterBooking = " + plannerListCountAfterBooking);

		log("unInit, gRecordingStarted = " + gRecordingStarted);
		log("unInit, gRecordingCompleted = " + gRecordingCompleted);
		log("unInit, gPlaybackStarted = " + gPlaybackStarted);
		
		log("unInit, eventDeletedSuccessful = " + eventDeletedSuccessful);		
		log("unInit, plannerListCountAfterCancel = " + plannerListCountAfterCancel);			
		log("unInit, gBookedForRecordCount = " + gBookedForRecordCount);
		log("unInit, gRecordCancledCount = " + gRecordCancledCount);
		log("unInit, Validation fields end ==========================");

		if ((eventBookedForRecording == true) && 
				(gServiceNumOfEventToBeBooked == gBookedEventChNum) &&
				(gServiceNameOfEventToBeBooked.equals(gBookedEventChName)) &&
				(eventStartTimeMatched == true) &&
				(eventLocatorMatched == true) && 
				(plannerListCountAfterBooking == gBookedForRecordCount) &&
				(gRecordingStarted == true) &&
				(gRecordingCompleted == true) &&
				(gPlaybackStarted == true) &&
				(eventDeletedSuccessful == true) &&  
				(plannerListCountAfterCancel == 0) &&
				(gBookedForRecordCount == gRecordCancledCount)) {
			setResult(PASS);
			log("unInit, Test Case PASS");
		} else {
			setResult(FAIL);
			log("unInit, Test Case FAIL");
		}

		try {
			recordHelper.deRegisterRecordListener(this, this);
		} catch (InvalidParameterException e) {
			TestLog.debug("unInit, InvalidParameterException and id = "
					+ e.getMessageId());
		}
		log("unInit end");
	}

	private void configureAndBookEventForRecord() {
		log("configureAndBookEventForRecord start");
		
		recordHelper = new RecordHelper();
		xtvm = XTVManager.getInstance();

		try {
			log("configureAndBookEventForRecord, registerRecordListener");
			recordHelper.registerRecordListener(this, this);
			
			BookingOptions bookingOption = new BookingOptionsImpl();

			bookingOption.setBookingType(BookingType.MANUAL_RECORD);

			// start time for record booking is 1min from current time
			startTime = EPGTime.getUTCCurrentTime() + 1 * 60;
			
			log("configureAndBookEventForRecord, StartTime(hrs:min:sec) = " + 
										EPGTime.getHour(startTime) + " : " + 
										EPGTime.getMinute(startTime) + " : " + 
										EPGTime.getSecond(startTime));	
			
			log("configureAndBookEventForRecord, setManualRecordStartTime startTime = " + startTime);
			bookingOption.setManualRecordStartTime(startTime);
			
			String title = "TBR_" + startTime;
			log("configureAndBookEventForRecord, setManualRecordTitle = " + title);
			bookingOption.setManualRecordTitle(title);
			
			log("configureAndBookEventForRecord, setManualRecordFrequency, ManualRecordFrequency.ONCE");
			bookingOption.setManualRecordFrequency(ManualRecordFrequency.ONCE);

			// duration to record is 1min from startTime
			int duration = 1 * 60 * 1000;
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
		dvrFilters[0].setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_SINGLE_TBR);
		dvrFilters[0].setEventStatus(ContentFilterConstants.EVENT_STATUS_RECORDED_MASK);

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
						event = (XTVEvent) resultItem.getContent();
						log("onGSACallback, event name = " + event.getName());
						log("onGSACallback, event duration = "
								+ event.getEventDuration());
						log("onGSACallback, event start time = "
								+ event.getEventStartTime());
						log("onGSACallback, event channel name = "
								+ event.getEventChannelName());
						log("onGSACallback, event channel number = "
								+ event.getEventChannelNumber());
						
						gBookedEventChNum = event.getEventChannelNumber();
						gBookedEventChName = event.getEventChannelName();
						
						XTVEventLocator xtvEventLocator = (XTVEventLocator) event
								.getEventLocator();
						try {
							if (xtvEventLocator.getServiceLocator().equal(locator)) {
								log("onGSACallback, Service Locator matches");
								eventLocatorMatched = true;
							} else {
								log("onGSACallback, Different Service Locator !!!!!");
							}
							
							log("onGSACallback, before booking event start time = " + event.getEventStartTime()/60 + ", booked event start time = " + startTime/60);
							if ((event.getEventStartTime()/60) == (startTime/60)) {
								log("onGSACallback, Start Time Matching for first booked event");
								eventStartTimeMatched = true;
							}else{
								log("onGSACallback, Start Time miss matches as events are off next days .. this log is fine");
							}
							
							// playback the recorded event
							startPlayback(xtvEventLocator);
								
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

	private void deleteRecordedContent(Event plannerEvent) {
		log("deleteRecordedContent start");
		try {
			if (plannerEvent != null) {
				log("deleteRecordedContent, cancelXTVEvent called with CancelOption.DELETE");
				xtvm.cancelXTVEvent(plannerEvent.getEventLocator(),
						CancelOption.DELETE);
				
				eventDeletedSuccessful = true;
			} else {
				log("deleteRecordedContent, plannerEvent is null !!!!!");
			}
		} catch (InvalidParameterException e) {
			log("deleteRecordedContent, InvalidParameterException " + e.getMessageId());
		} catch (BookingException e) {
			log("deleteRecordedContent, BookingException " + e.getMessageId());
		}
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
					log("configureServiceLocator, Actual channel Number = "
							+ service.getActualChannelNumber());
					log("configureServiceLocator, service name = " + service.getServiceName());
					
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
			log("tuneToChannel end");
		} catch (InvalidLocatorException e) {
			e.printStackTrace();
			log("tuneToChannel, InvalidLocatorException occured !!!!!" + e.getMessageId());
		} catch (StreamException e) {
			e.printStackTrace();
			log("tuneToChannel, Streamexception occured !!!!!" + e.getMessageId());
		}
	}

	private void log(String msg) {
		TestLog.info(TN + msg);
		//System.out.println(TN + msg);
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {
		log("xtvEventNotification, type = " + type);
		if (type == XTVEventNotificationType.BOOKED) {
			eventBookedForRecording = true;
			gBookedForRecordCount++;
			log("xtvEventNotification, Booked for Recording, gBookedForRecordCount = " + gBookedForRecordCount);
		}
		
		if (type == XTVEventNotificationType.CANCELED) {
			gRecordCancledCount++;
			log("xtvEventNotification, cancled event booked for record, gRecordCancledCount = " + gRecordCancledCount);
		}
	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {
		log("recordNotification, eventLocator.getType = " + eventLocator.getType()
				+ ", type = " + type + ", reason = " + reason);

		if (type == RecordNotificationType.RECORD_STARTED) {
			log("recordNotification, RecordNotificationType.RECORD_STARTED");
			gRecordingStarted = true;
		}
		if (type == RecordNotificationType.RECORD_FAILED) {
			log("recordNotification, RecordNotificationType.RECORD_FAILED");
		}
		if (type == RecordNotificationType.RECORD_STOPED) {
			log("recordNotification, RecordNotificationType.RECORD_STOPED");
			gRecordingCompleted = true;
			log("recordNotification, performSearchToListPlannerEvent called to list Recorded TBR events");
			performSearchToListPlannerEvent();
		}
	}
	
	private void startPlayback(XTVEventLocator xtvEventLocator) {
		log("startPlayback, start");
		
		playBackConfig = PlaybackConfig.getPlaybackConfig();
		playBackConfig.setPosition(PlaybackConfig.PLAYBACK_OFFSET_START);
		if (xtvEventLocator != null) {
			
			try {
				log("startPlayback, registerListener for STREAM_STATE_LISTENER");
				StreamManager.getInstance().registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				
				log("startPlayback, playback start");
				StreamManager.getInstance().playback(xtvEventLocator, playBackConfig);
				
				log("startPlayback, playback should start now");
			} catch (InvalidParameterException e) {
				log("startPlayback, InvalidParameterException occured = "
						+ e.getMessageId());
				e.printStackTrace();
			} catch (StreamException e) {
				log("startPlayback, StreamException occured = "
						+ e.getMessageId());
				e.printStackTrace();
			}
		}
		
		log("startPlayback, end");
	}


	public void streamStateChanged(int streamType, int newState) {
		log("streamStateChanged, start");
		
		log("streamStateChanged, streamType = " + streamType + ", newState = " + newState);
		if(streamType == StreamType.PLAYBACK){
			log("streamStateChanged, StreamType.PLAYBACK");			
		}else if(streamType == StreamType.RB_PLAYBACK){
			log("streamStateChanged, StreamType.RB_PLAYBACK");			
		}else if(streamType == StreamType.LIVE){
			log("streamStateChanged, StreamType.LIVE");
		}

		if(newState == StreamState.STREAM_STATE_CREATED){
			log("streamStateChanged, StreamState.STREAM_STATE_CREATED");
		}else if(newState == StreamState.STREAM_STATE_NONE){
			log("streamStateChanged, StreamState.STREAM_STATE_NONE");
		}else if(newState == StreamState.STREAM_STATE_PAUSED){
			log("streamStateChanged, StreamState.STREAM_STATE_PAUSED");
		}else if(newState == StreamState.STREAM_STATE_START_FAILED){
			log("streamStateChanged, StreamState.STREAM_STATE_START_FAILED");
		}else if(newState == StreamState.STREAM_STATE_STARTED){
			log("streamStateChanged, StreamState.STREAM_STATE_STARTED");
		}else if(newState == StreamState.STREAM_STATE_STARTING){
			log("streamStateChanged, StreamState.STREAM_STATE_STARTING");
		}else if(newState == StreamState.STREAM_STATE_STOP_FAILED){
			log("streamStateChanged, StreamState.STREAM_STATE_STOP_FAILED");
		}else if(newState == StreamState.STREAM_STATE_STOPPED){
			log("streamStateChanged, StreamState.STREAM_STATE_STOPPED");
		}else if(newState == StreamState.STREAM_STATE_STOPPING){
			log("streamStateChanged, StreamState.STREAM_STATE_STOPPING");
		}
		
		if((streamType == StreamType.PLAYBACK) && (newState == StreamState.STREAM_STATE_STARTED)){
			gPlaybackStarted = true;
		}
		
		log("streamStateChanged, end");		
	}
}
