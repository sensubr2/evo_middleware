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
 * File Name			:	 TBR_BookTunedServieEventWithRBON.java
 * Author				:	 Ajayk
 * Date					:	 Oct 20, 2015
 * ***************************************************************************
 */
package com.nds.droid.app.testcases.EMD_TBR;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.epg.system.PVRControlImpl;
import com.nds.core.epg.xtvsi.BookingOptionsImpl;
import com.nds.droid.app.helper.GSAResultListener;
import com.nds.droid.app.helper.GSASearchHelper;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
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
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.system.PVRControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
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
 * Test to time based record for currently tuned service while RB is ON.
 * 
 * Steps:- please refer comments written over methods init(), execute() and
 * uninit()
 * 
 * validation:- 1. event should book and list in the planner 2. record should be
 * successful. 3. start time should match 4. deletion should be successful
 * 
 */

public class TBR_BookTunedServieEventWithRBON extends TestCase implements
		XTVEventListener, RecordListener {

	private ServiceLocator locator;
	private RecordHelper recordHelper;
	private XTVManager xtvm;
	private GSASearchHelper gsaHelper;
	private SortCriteria sortCriteria;
	private PVRControl pvrControl;
	private String TN = "TBR_BookTunedServieEventWithRBON";
	private int startTime = 0;
	private boolean recordStarted;
	private boolean eventLocatorMatched;
	private boolean eventStartTimeMatched;
	private boolean eventBookedForRecording;
	private int initialPlannerList;
	private int plannerListAfterCanecl;
	private boolean eventDeletedSuccessful;
	private boolean deleteAlreadyCalled;

	/*
	 * steps:- 1.configure service locator and tune to the service 2.set booking
	 * option as time based and book the events for record 3.on notification
	 * match the eventlocator and event start time
	 */

	public boolean init(String sequenceId, TestCaseParam param) {
		log("init starts");
		SystemManager sysManager = SystemManager.getInstance();
		pvrControl = new PVRControlImpl();
		try {
			pvrControl.setRBDuration(15 * 60 * 1000, true);
			sysManager.setXTVControl(pvrControl);
			log("rb depth = " + pvrControl.getRBDuration());
			log("rb start time guard = " + pvrControl.getRecordGuardTime(0));
			log("rb end time guard = " + pvrControl.getRecordGuardTime(1));
		} catch (InvalidParameterException e) {
			log("invalid parameter exception occured" + e.getMessage());
			e.printStackTrace();
		} catch (PersistentStoreException e) {
			log("PersistentStore exception occured" + e.getExceptionID());
			e.printStackTrace();
		}
		configureServiceLocator();
		configureAndBookEventForRecord();
		log("init ends");
		stall(200 * 1000);
		return true;
	}

	// list and delete the recorded event
	public void execute() {
		log("execute starts");
		performSearchToListPlannerEvent();
		log("execute ends");
		stall(1 * 60 * 1000);
	}

	/*
	 * validation :-eventStartTimeMatched should match eventLocatorMatched
	 * should match. event book notification should come record should start
	 * event delete should work
	 */
	public void unInit() {
		log("unInit starts");
		log("rb depth = " + pvrControl.getRBDuration());
		log(" eventBookedForRecording = " + eventBookedForRecording);
		log(" recordStarted = " + recordStarted);
		log(" eventStartTimeMatched = " + eventStartTimeMatched);
		log(" eventLocatorMatched = " + eventLocatorMatched);
		log(" eventDeletedSuccessful = " + eventDeletedSuccessful);
		log(" plannerListAfterCanecl = " + plannerListAfterCanecl);

		try {
			recordHelper.deRegisterRecordListener(this, this);
		} catch (InvalidParameterException e) {
			TestLog.debug("  unInit InvalidParameterException and id = "
					+ e.getMessageId());
		}
		if ((eventBookedForRecording == true) && (recordStarted == true)
				&& (eventStartTimeMatched == true)
				&& (eventLocatorMatched == true)
				&& (eventDeletedSuccessful == true)
				&& (plannerListAfterCanecl == 0)) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		log("unInit ends");
	}

	private void configureAndBookEventForRecord() {
		log("configureAndBookEventForRecord starts");
		recordHelper = new RecordHelper();
		xtvm = XTVManager.getInstance();
		gsaHelper = new GSASearchHelper();
		sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);
		try {
			recordHelper.registerRecordListener(this, this);
			log("registering record listener ");
			BookingOptions bookingOption = new BookingOptionsImpl();

			bookingOption.setBookingType(BookingType.MANUAL_RECORD);

			startTime = EPGTime.getUTCCurrentTime() + 1 * 60;

			log(EPGTime.getUTCCurrentTime() + "  StartTime ->  " + startTime);
			bookingOption.setManualRecordStartTime(startTime);
			bookingOption.setManualRecordTitle("" + startTime);
			bookingOption.setManualRecordFrequency(ManualRecordFrequency.ONCE);
			bookingOption.setManualRecordDuration(60 * 1000);

			if ((locator != null) && (bookingOption != null)) {
				EventLocator eventLocator = xtvm.addManualBooking(locator,
						bookingOption);
				if (eventLocator != null) {
					xtvm.commitEventBooking(eventLocator,
							BookingCommitOptions.IGNORE_ALL_CONFLICT);
					log(" XTVEvent booked for Recording ");
				}
			}
			log("configureAndBookEventForRecord ends");
		} catch (InvalidParameterException e) {
			log(" configureAndBookEventForRecord, InvalidParameterException "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (BookingException e) {
			log(" configureAndBookEventForRecord, BookingException "
					+ e.getMessageId());
			e.printStackTrace();
		}
	}

	// list the planner event and on notification delete the event

	private void performSearchToListPlannerEvent() {
		log("performSearchToListPlannerEvent starts");
		int sourceType = SourceType.RECORDED;
		int searchField = SearchFields.TITLE;
		String languageCode = "eng";

		GlobalSearchFilter globalSearchFilter = getGSPlannerFilter(sourceType,
				searchField, languageCode);
		DVRFilter dvrFilters[] = new DVRFilter[1];
		dvrFilters[0] = DVRFilter.getDVRFilter();
		dvrFilters[0]
				.setBookingType(ContentFilterConstants.EVENT_STATUS_STOPPING_RECORDING_MASK);

		globalSearchFilter.setDVRFilters(dvrFilters);
		log("performSearchToListPlannerEvent :: start search calling");
		gsaHelper.startGSASearch(globalSearchFilter, sortCriteria,
				new gsaSearchListener(), true);
	}

	private class gsaSearchListener implements GSAResultListener {

		private XTVEvent plannerEvent;

		public void onGSACallback(GlobalSearchResultList list) {
			log("onGSACallback starts");
			SearchResultItem resultItem = null;
			log(" getPDLAssetsList " + list.size());
			if (list.size() > 0) {
				if (initialPlannerList == 0) {
					initialPlannerList = list.size();
				} else {
					plannerListAfterCanecl = list.size();
					log("plannerListAfterCanecl = " + plannerListAfterCanecl);
				}
				while (list.hasNext()) {
					resultItem = (SearchResultItem) list.next();
					XTVEvent event = (XTVEvent) resultItem.getContent();
					log("GSAListener ::  Event name = " + event.getName());
					log("GSAListener ::  Event duration = "
							+ event.getEventDuration());
					plannerEvent = event;
					deleteRecordedContent(plannerEvent);
				}
			}
		}
	}

	public GlobalSearchFilter getGSPlannerFilter(int sourceType,
			int searchField, String languageCode) {
		log("getGSPlannerFilter starts");
		GlobalSearchFilter globalSearchFilter = GlobalSearchFilter
				.getGlobalSearchFilter();
		globalSearchFilter.setSource(sourceType);
		globalSearchFilter.setMaxResults(PPMContantFields.MAX_GSA_RESULTS);
		globalSearchFilter.setThreshold(PPMContantFields.GSA_THRESHOLD_LIMIT);
		log("getGSPlannerFilter ends");
		return globalSearchFilter;

	}

	private void deleteRecordedContent(Event plannerEvent) {
		log("deleteRecordedContent starts");

		try {
			if (plannerEvent != null) {
				xtvm.cancelXTVEvent(plannerEvent.getEventLocator(),
						CancelOption.DELETE);
				eventDeletedSuccessful = true;
				log("deleteRecordedContent :: Cancel requested to XTVManager");
				if ((eventDeletedSuccessful == true)
						&& (deleteAlreadyCalled == false)) {
					deleteAlreadyCalled = true;
					performSearchToListPlannerEvent();
				}
			} else {
				log("deleteRecordedContent: Event to cancel is null");
			}
		} catch (InvalidParameterException e) {
			log("InvalidParameterException " + e.getMessageId());
		} catch (BookingException e) {
			log("BookingException " + e.getMessageId());
		}
	}

	private ServiceLocator configureServiceLocator() {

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

			log("configureServiceLocator" + ", EpgServiceList size = "
					+ epgServiceList.size());
			DVBService service = null;
			boolean firstServiceGot = false;
			for (int serviceIndex = 0; serviceIndex < epgServiceList.size(); serviceIndex++) {
				service = (DVBService) epgServiceList.get(serviceIndex);
				if (service.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_SATELLITE) {

					/*
					 * this is make to ensure we will book different tuned
					 * service
					 */
					if (firstServiceGot == false) {
						firstServiceGot = true;
						continue;
					}
					log("service channel NUmber  = "
							+ service.getServiceChannelNumber());
					log("Actual channel NUmber  = "
							+ service.getActualChannelNumber());
			log("service name  = " + service.getServiceName());
					break;
				}
			}
			locator = service.getServiceLocator();
			tuneToChannel(service);
			log("configureServiceLocator ends");
		} catch (InvalidParameterException e) {
			log("configureServiceLocator"
					+ ", IllegalArgumentException is occured !!!!!"
					+ e.getMessageId());
		} catch (ObjectNotCreatedException e) {
			log("configureServiceLocator"
					+ ", ObjectNotCreatedException is occured !!!!!"
					+ e.getMessage());
		} catch (InvalidServiceException e) {
			log("configureServiceLocator"
					+ ", InvalidServiceException is occured !!!!!"
					+ e.getMessageId());
		}
		return locator;
	}

	private void tuneToChannel(DVBService service) {
		log("tuneToChannel starts");
		try {
			StreamManager.getInstance().tune(service.getServiceLocator(), true);
			log("tuneToChannel ends");
		} catch (InvalidLocatorException e) {
			e.printStackTrace();
			log("tuneToChannel:: InvalidLocatorException " + e.getMessageId());
		} catch (StreamException e) {
			e.printStackTrace();
			log("tuneToChannel:: Streamexception " + e.getMessageId());
		}
	}

	private void log(String msg) {
		TestLog.info(TN + " : " + msg);
	}

	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {
		log("  xtvEventNotification:: recieved   type -> " + type);
		if (type == XTVEventNotificationType.BOOKED) {
			log("[xtvEventNotification] Recording booked ");
			eventBookedForRecording = true;
		}
	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {
		log("record Listener notification recieved " + eventLocator.getType()
				+ "  " + type + "  " + reason);
		XTVEventLocator xtvEventLocator = null;
		if (type == RecordNotificationType.RECORD_STARTED) {
			recordStarted = true;
			log(" Recording Started");
		}
		if (type == RecordNotificationType.RECORD_FAILED) {

			log(" Recording Failed");
		}
		if (type == RecordNotificationType.RECORD_STOPED) {
			log("Recording Stopped");
			try {
				xtvEventLocator = (XTVEventLocator) eventLocator;
				if (xtvEventLocator.getServiceLocator().equal(locator)) {
					log("Service Locator matches");
					eventLocatorMatched = true;
				} else {
					log(" Different Service Locator ");
				}
				Event xtvEent = xtvm.getXTVEvent(eventLocator);
				if (xtvEent.getEventStartTime() == startTime) {
					log("Start Time Matches ");
					eventStartTimeMatched = true;
				}
			} catch (InvalidLocatorException e) {
				log(" TBRTestCase2 Exception caught " + e.getMessage() + "  "
						+ e.getClass().getName());
				e.printStackTrace();
			} catch (BookingException e) {
				e.printStackTrace();
				log(e.getMessage() + "  " + e.getClass().getName());
			}

		}
	}
}
