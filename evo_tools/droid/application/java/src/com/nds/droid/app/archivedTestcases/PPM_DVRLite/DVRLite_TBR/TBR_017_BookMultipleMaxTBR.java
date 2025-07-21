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
 * 	 Project Name   	:	 PPM         
 * 	 Task/Module Name 	:	 Personal  Planner Management
 * 	 File Name			:	 TBR_001_BookSingleSequenceNPlayBack.java            
 * 	 Author				:	 silambarasanm                  
 * 	 Date				:	 Oct 24, 2013           
 *****************************************************************************
 */
package com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_TBR;

import com.nds.core.content.Content;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMHelper1;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.ppm.PlannerEvent;
import com.nds.epg.ppm.PlannerEventListener;
import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerParam.TBRFrequency;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * Book a single TBR with sequence MONDAY,TUESDAY,WEDNESDAY..SUNDAY.
 * 
 */

public class TBR_017_BookMultipleMaxTBR extends TestCase implements
		PlannerEventListener, PlannerRequestListener, GlobalSearchListener {

	private String mainClassName = "TBR_017_BookMultipleMaxTBR ";
	private static final int ONE_MIN = 60 * 1000;
	private static final int TBR_MULTIPLE_MAX_COUNT = 25;
	private ServiceList serList;
	private int indexOfService;
	private Service service;
	private PPMHelper1 pPMHelper1;
	private boolean status;
	private ServiceLocator serviceLocator;
	private PlannerRequest plannerRequest;
	private PlannerRequest[] deletePlannerRequest;
	private boolean bookingSucess;
	private boolean deleteAllSuccess;
	private boolean recordStarted;
	TimerManager timerManager;
	String title;

	private String languageCode;
	private int searchField;
	private int sourceType;
	private GlobalSearchFilter globalSearchFilter;
	private GlobalSearchProvider globalSearchProvider;
	private GlobalSearchResultList gsResult;
	private boolean retrieveStatus;
	private SearchResultItem gsResultsOne;
	private int sourceOfResults;
	private int recordStartTime;
	private int recordDuration;
	private int bookingRequestCount;
	private boolean testCase;
	private int deletecount;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info(mainClassName + " [init] Entry");
		deletePlannerRequest = new PlannerRequest[30];

		// Select service to be TBRed

		try {

			ServiceSelector serviceSelector = new ServiceSelector();
			serList = serviceSelector.getServiceList();
			TestLog.info(mainClassName + " init() serList size "
					+ serList.size());
			indexOfService = serList
					.findService(PPMContantFields.SERVICE_NUMBER_101);
			service = (Service) serList.elementAt(indexOfService);
			TestLog.info(mainClassName + " [init] Service Name"
					+ service.getServiceName());
			serviceLocator = service.getServiceLocator();

			// Fill planner request Info to create planner request
			title = "TBR_MULTIPLE_RECORD";
			recordStartTime = EPGTime.getLocalCurrentTime()
					+ PPMContantFields.FUTURE_TIME_SECS;
			recordDuration = ONE_MIN;
			pPMHelper1 = PPMHelper1.getInstance(this);
			// Create planner request
			plannerRequest = pPMHelper1.createplannerRequestForTBRMultiple(
					serviceLocator, title, recordStartTime, recordDuration,
					TBRFrequency.DAILY, this);

			plannerRequest.send();
			TestLog.info(mainClassName + " [init] Sent for TBR Record");
			stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
			status = true;
		} catch (PlannerException e) {
			TestLog.info(mainClassName + " [init] PlannerException"
					+ e.getMessageId());
			status = false;
		} catch (ServiceNotFoundException e) {
			TestLog.info(mainClassName + " [init] ServiceNotFoundException"
					+ e.getMessageId());
			status = false;
		} catch (InvalidServiceException e) {
			TestLog.info(mainClassName + " [init] InvalidServiceException"
					+ e.getMessageId());
			status = false;
		}

		return status;

	}

	public void execute() {
		TestLog.info(mainClassName + " [execute] Entry");
		sourceType = SourceType.RECORDED;
		searchField = 1;
		languageCode = "eng";

		globalSearchFilter = pPMHelper1.getGSFilter(sourceType, searchField,
				languageCode);
		/**
		 * DVR Filter to get booked series as group
		 * */
		DVRFilter dvrFilters[] = new DVRFilter[1];
		dvrFilters[0] = DVRFilter.getDVRFilter();
		dvrFilters[0]
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_RECURRING_TBR);
		dvrFilters[0]
				.setEventStatus(ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK
						| ContentFilterConstants.EVENT_STATUS_RECORDING_IN_PROGRESS_MASK
						| ContentFilterConstants.EVENT_STATUS_FAILED_RECORDING_MASK
						| ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDED_MASK
						| ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDING_MASK
						| ContentFilterConstants.EVENT_STATUS_RECORDED_MASK
						| ContentFilterConstants.EVENT_STATUS_RECORDED_MASK
						| ContentFilterConstants.EVENT_STATUS_STARTING_RECORDING_MASK
						| ContentFilterConstants.EVENT_STATUS_STOPPING_RECORDING_MASK
						| ContentFilterConstants.EVENT_STATUS_SUSPENDED_RECORDING_MASK);

		globalSearchFilter.setDVRFilters(dvrFilters);

		globalSearchProvider = pPMHelper1.getGSProvider(globalSearchFilter,
				this);
		try {
			TestLog.info("Start Search");
			globalSearchProvider.startSearch();
			TestLog.info(mainClassName
					+ " execute() start search : wait for notification");
			stall(2 * 60 * 1000);
		} catch (GlobalSearchException e) {
			TestLog.info(mainClassName
					+ " execute() GlobalSearchException while starting search "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (Exception E) {

			TestLog.info(mainClassName
					+ " execute()Exception while starting search "
					+ E.getMessage());

		}

	}

	public void unInit() {

		TestLog.info(mainClassName + " [unInit] Entry");
		TestLog.info(mainClassName + " [unInit] bookingSucess " + bookingSucess);
		TestLog.info(mainClassName + " [unInit] recordStarted " + recordStarted);
		TestLog.info(mainClassName + " [unInit] BOOKING COUNT "
				+ bookingRequestCount);
		TestLog.info(mainClassName + " [unInit] All event deleted success? "
				+ deleteAllSuccess);

		boolean status = false;

		if (pPMHelper1 != null)
			status = pPMHelper1.destroyInstances(this);
		TestLog.info(mainClassName + " unInit() status " + status);
		if (globalSearchProvider != null) {
			try {
				globalSearchProvider.dispose();
			} catch (GlobalSearchException e) {
				TestLog.info(mainClassName + " [unInit] GlobalSearchException"
						+ e.getMessageId());
			}
		}
		if (testCase && (bookingRequestCount == TBR_MULTIPLE_MAX_COUNT)) {
			TestLog.info(mainClassName + " [unInit] Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(mainClassName + " [unInit] Test case FAIL");
			setResult(FAIL);
		}

		serList = null;
		service = null;
		pPMHelper1 = null;
		System.gc();
		TestLog.info(mainClassName + " [unInit] Exit");

	}

	public void onPlannerResponse(PlannerResponseEvent responseEvent) {

		TestLog.info(mainClassName + " [onPlannerResponse] getRequestStatus "
				+ responseEvent.getRequestStatus());

		TestLog.info(mainClassName
				+ " [onPlannerResponse]getRequestType "
				+ responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType());

		if (responseEvent.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.BOOK) {

			bookingRequestCount++;
			if (bookingRequestCount == TBR_MULTIPLE_MAX_COUNT + 1) {
				TestLog.info(mainClassName
						+ " [onPlannerResponse] BOOKING COUNT"
						+ bookingRequestCount);
				boolean isDestroyed = pPMHelper1
						.destroyPlannerRequest(responseEvent
								.getPlannerRequest());
				TestLog.info(mainClassName
						+ "onPlannerResponse() is planner request destroyed "
						+ isDestroyed);
				return;
			}
			TestLog.info(mainClassName + " [onPlannerResponse] BOOKING COUNT"
					+ bookingRequestCount);
			recordStartTime = EPGTime.getLocalCurrentTime()
					+ ((bookingRequestCount + 1) * PPMContantFields.FUTURE_TIME_SECS);

			// Create planner request
			plannerRequest = pPMHelper1.createplannerRequestForTBRMultiple(
					serviceLocator, title, recordStartTime, recordDuration,
					TBRFrequency.DAILY, this);

			try {
				plannerRequest.send();
				TestLog.info(mainClassName
						+ " [onPlannerResponse] Sent for TBR Record");
				stall(30 * 1000);
			} catch (PlannerException e) {
				TestLog.info(mainClassName
						+ " [onPlannerResponse] PlannerException "
						+ e.getMessageId());
			}

		} else if (responseEvent.getRequestStatus() == PlannerRequestStatus.FAILED
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(mainClassName + "[onPlannerResponse] Booking FAIL :  ");

		} else if (responseEvent.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.CANCEL_BOOKING) {
			TestLog.info(mainClassName + "[onPlannerResponse] CANCEL SUCCESS ");
			deletecount++;
			if (deletecount < deletePlannerRequest.length
					&& deletePlannerRequest[deletecount] != null) {
				try {
					deletePlannerRequest[deletecount].send();
					TestLog.info(mainClassName
							+ " "
							+ ":onGlobalSearchRetrieval (): Sent Planner Request for delete");

					stall(PPMContantFields.WAIT_TIME_FOR_EVENT_DELETE);
				} catch (PlannerException e) {
					TestLog.info(mainClassName + " "
							+ ":onGlobalSearchRetrieval (): PlannerException"
							+ e.getMessageId());
				}
			} else {

				TestLog.info(mainClassName
						+ "[onPlannerResponse] All delete requests are sent ");
				deleteAllSuccess = true;
			}

		} else if (responseEvent.getRequestStatus() == PlannerRequestStatus.MAXIMUM_COLLECTION_BOOKING
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(mainClassName
					+ "[onPlannerResponse] MAXIMUM BOOKING REACHED. Booking Count is "
					+ bookingRequestCount);
			testCase = true;

		} else {
			TestLog.info(mainClassName
					+ "onPlannerResponse Booking is fail : Test cases fail");
		}

		boolean isDestroyed = pPMHelper1.destroyPlannerRequest(responseEvent
				.getPlannerRequest());
		TestLog.info(mainClassName
				+ "onPlannerResponse() is planner request destroyed "
				+ isDestroyed);

	}

	public void onPlannerEvent(PlannerEvent plannerEvent) {
		return;
		/*
		 * TestLog.debug("[onPlannerEvent] Entry  "); if (plannerEvent
		 * instanceof PlannerUpdateEvent) {
		 * 
		 * TestLog.debug("[onPlannerEvent] getBookingType " +
		 * ((PlannerUpdateEvent) plannerEvent).getBookingType());
		 * TestLog.debug("[onPlannerEvent]getEventType  " +
		 * ((PlannerUpdateEvent) plannerEvent).getEventType());
		 * 
		 * updateEvent = (PlannerUpdateEvent) plannerEvent;
		 * 
		 * if (updateEvent.getBookingType() == BookingType.RECORD &&
		 * updateEvent.getEventType() ==
		 * PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_BOOKED) { TestLog.debug(
		 * "[onPlannerEvent] UPDATE PLANNER_UPDATE_EVENT_TYPE_BOOKED  ");
		 * xTVLocator = updateEvent.getLocator();
		 * 
		 * } else if (updateEvent.getBookingType() == BookingType.RECORD &&
		 * updateEvent.getEventType() ==
		 * PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_CANCELLED) {
		 * TestLog.debug
		 * ("[onPlannerEvent] UDPATE PLANNER_UPDATE_EVENT_TYPE_CANCELLED  ");
		 * 
		 * } else if (updateEvent.getBookingType() == BookingType.RECORD &&
		 * updateEvent.getEventType() ==
		 * PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_UPDATED) {
		 * TestLog.debug(
		 * "[onPlannerEvent] UPDATE PLANNER_UPDATE_EVENT_TYPE_UPDATED");
		 * 
		 * }
		 * 
		 * } else if (plannerEvent instanceof PlannerRecordEvent) {
		 * 
		 * recordEvent = (PlannerRecordEvent) plannerEvent;
		 * TestLog.debug("[onPlannerEvent] getNotificationType " +
		 * recordEvent.getNotificationType());
		 * TestLog.debug("[onPlannerEvent]getRecordReasonCode  " +
		 * recordEvent.getRecordReasonCode());
		 * 
		 * if (recordEvent.getNotificationType() ==
		 * PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED) {
		 * TestLog.debug(
		 * "[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED  "
		 * ); recordStarted = true;
		 * 
		 * } else if (recordEvent.getNotificationType() ==
		 * PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED) {
		 * TestLog.debug(
		 * "[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED  "
		 * );
		 * 
		 * } else if (recordEvent.getNotificationType() ==
		 * PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_FAILED) {
		 * TestLog.debug(
		 * "[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_FAILED  "
		 * );
		 * 
		 * }
		 * 
		 * }
		 */
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchClose");
		TestLog.info(mainClassName + " " + "onGlobalSearchClose ");
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchError");
		TestLog.info(mainClassName + " " + "onGlobalSearchError ");
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchExpand");
		TestLog.info(mainClassName + " " + "onGlobalSearchExpand ");
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchRetrieval");
		TestLog.info(mainClassName + " " + "onGlobalSearchRetrieval ");
		try {
			gsResult = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog.info(mainClassName + " "
					+ "GlobalSearchException : while getting results"
					+ e.getMessageId());
		}
		if (gsResult != null && gsResult.size() > 0) {
			TestLog.info(mainClassName + " " + " Global search result "
					+ gsResult.size());
			for (int i = 0; i < gsResult.size(); i++) {
				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				TestLog.info(mainClassName + " " + "CurrentIndex: "
						+ gsResult.getCurrentIndex());
				pPMHelper1.printGlobalSearchResult(gsResultsOne);
				sourceOfResults = gsResultsOne.getContent().getSource();
				TestLog.info(mainClassName + " " + " sourceOfResults "
						+ sourceOfResults);
			}
			for (int i = 0; i < gsResult.size(); i++) {

				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				Content content = (Content) gsResultsOne.getContent();
				TestLog.info(mainClassName + " "
						+ ":onGlobalSearchRetrieval (): Content Source: "
						+ content.getSource());
				Event event = (Event) content;
				if (i < deletePlannerRequest.length)
					deletePlannerRequest[i] = pPMHelper1
							.createplannerRequestForDelete(
									(XTVEventLocator) event.getEventLocator(),
									this);

			}
			try {
				deletePlannerRequest[deletecount].send();
				TestLog.info(mainClassName
						+ " "
						+ ":onGlobalSearchRetrieval (): Sent Planner Request for delete");

				stall(PPMContantFields.WAIT_TIME_FOR_EVENT_DELETE);
			} catch (PlannerException e) {
				TestLog.info(mainClassName + " "
						+ ":onGlobalSearchRetrieval (): PlannerException"
						+ e.getMessageId());
			}

		}

	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchStart");
		TestLog.info(mainClassName + " " + "onGlobalSearchStart ");

		if (status == SearchStatus.COMPLETED) {
			/* Retrieve first page. */
			retrieveStatus = pPMHelper1.getPage(PPMContantFields.PAGE_SIZE,
					RetrievalDirection.FIRST_PAGE, globalSearchProvider);
			TestLog.info(" :onGlobalSearchStart() retrievalSucess "
					+ retrieveStatus);
			if (retrieveStatus) {
				stall(PPMContantFields.GSA_WIATING_TIME);
			} else {
				stall(PPMContantFields.CLEAR_WAITING_TIME);
			}
		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchStop");
		TestLog.info(mainClassName + " " + "onGlobalSearchStop ");
	}

}