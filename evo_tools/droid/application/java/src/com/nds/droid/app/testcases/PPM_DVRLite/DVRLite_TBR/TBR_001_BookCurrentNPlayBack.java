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
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMHelper1;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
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
import com.nds.epg.ppm.PlannerParam.BookingType;
import com.nds.epg.ppm.PlannerRecordEvent;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.ppm.PlannerUpdateEvent;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.PlaybackConfig;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * Book a current single TBR and play back the recorded event
 * 
 */

public class TBR_001_BookCurrentNPlayBack extends TestCase implements
		PlannerEventListener, PlannerRequestListener, GlobalSearchListener,
		TimerListener, StreamStateListener {

	private String mainClassName = "TBR_001_BookSingleNPlayBack ";
	private static final int ONE_MIN = 60 * 1000;
	private ServiceList serList;
	private int indexOfService;
	private Service service;
	private PPMHelper1 pPMHelper1;
	private boolean status;
	private ServiceLocator serviceLocator;
	private PlannerRequest plannerRequest;
	private boolean bookingSucess;
	private boolean eventDeletedSucess;
	private PlannerUpdateEvent updateEvent;
	private PlannerRecordEvent recordEvent;
	private boolean recordStarted;
	private boolean playBackSuccess;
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
	private Locator xTVLocator;
	private boolean recordSuccess;
	private EventLocator eventlocator;
	private boolean streamStarted;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info(mainClassName + " [init] Entry");

		// Select service to be TBRed
		try {
			timerManager = TimerManager.getInstace();
			try {
				timerManager.registerTimerListener(this);
				StreamManager.getInstance().registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
			} catch (InvalidParameterException e) {
				TestLog.info(mainClassName
						+ " execute() timerManager InvalidParameterException"
						+ e.getMessageId());
				return false;
			} catch (Exception e) {
				TestLog.info(mainClassName
						+ " execute() timerManager Exception" + e.getMessage());
				return false;
			}

			TestLog.debug("Registered STREAM_STATE_LISTENER");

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
			title = "TBR_SINGLE_CURRENT_RECORD";
			int recordStartTime = EPGTime.getLocalCurrentTime();
			int recordDuration = ONE_MIN;
			pPMHelper1 = PPMHelper1.getInstance(this);
			// Create planner request
			plannerRequest = pPMHelper1.createplannerRequestForTBRSingle(
					serviceLocator, title, recordStartTime, recordDuration,
					this);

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
		stall(30 * 1000);
		timerManager.setWaitTime(5 * 1000);

	}

	public void unInit() {

		TestLog.info(mainClassName + " [unInit] Entry");
		TestLog.info(mainClassName + " [unInit] bookingSucess " + bookingSucess);
		TestLog.info(mainClassName + " [unInit] recordStarted " + recordStarted);
		TestLog.info(mainClassName + " [unInit] recordSuccess " + recordSuccess);
		TestLog.info(mainClassName + " [unInit] playBackSuccess "
				+ playBackSuccess);
		TestLog.info(mainClassName + " [unInit] eventDeletedSucess "
				+ eventDeletedSucess);

		boolean status = false;

		if (pPMHelper1 != null)
			status = pPMHelper1.destroyInstances(this);
		TestLog.info(mainClassName + " unInit() status " + status);
		if (timerManager != null) {

			timerManager.deRegisterTimerListener(this);
		}
		if (globalSearchProvider != null) {
			try {
				globalSearchProvider.dispose();
			} catch (GlobalSearchException e) {
				TestLog.info(mainClassName + " [unInit] GlobalSearchException"
						+ e.getMessageId());
			}
		}

		if (bookingSucess && recordStarted && playBackSuccess
				&& eventDeletedSucess && recordSuccess) {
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
			TestLog.info(mainClassName
					+ "[onPlannerResponse] Booking SUCCESS :  ");
			bookingSucess = true;

		} else if (responseEvent.getRequestStatus() == PlannerRequestStatus.FAILED
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(mainClassName + "[onPlannerResponse] Booking FAIL :  ");

		} else if (responseEvent.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.CANCEL_BOOKING) {
			TestLog.info(mainClassName + "[onPlannerResponse] CANCEL SUCCESS ");
			eventDeletedSucess = true;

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

		TestLog.debug("[onPlannerEvent] Entry  ");
		if (plannerEvent instanceof PlannerUpdateEvent) {

			TestLog.debug("[onPlannerEvent] getBookingType "
					+ ((PlannerUpdateEvent) plannerEvent).getBookingType());
			TestLog.debug("[onPlannerEvent]getEventType  "
					+ ((PlannerUpdateEvent) plannerEvent).getEventType());

			updateEvent = (PlannerUpdateEvent) plannerEvent;

			if (updateEvent.getBookingType() == BookingType.RECORD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_BOOKED) {
				TestLog.debug("[onPlannerEvent] UPDATE PLANNER_UPDATE_EVENT_TYPE_BOOKED  ");
				xTVLocator = updateEvent.getLocator();

			} else if (updateEvent.getBookingType() == BookingType.RECORD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_CANCELLED) {
				TestLog.debug("[onPlannerEvent] UDPATE PLANNER_UPDATE_EVENT_TYPE_CANCELLED  ");

			} else if (updateEvent.getBookingType() == BookingType.RECORD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_UPDATED) {
				TestLog.debug("[onPlannerEvent] UPDATE PLANNER_UPDATE_EVENT_TYPE_UPDATED");

			}

		} else if (plannerEvent instanceof PlannerRecordEvent) {

			recordEvent = (PlannerRecordEvent) plannerEvent;
			TestLog.debug("[onPlannerEvent] getNotificationType "
					+ recordEvent.getNotificationType());
			TestLog.debug("[onPlannerEvent]getRecordReasonCode  "
					+ recordEvent.getRecordReasonCode());

			if (recordEvent.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED) {
				TestLog.debug("[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED  ");
				recordStarted = true;

			} else if (recordEvent.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED) {
				TestLog.debug("[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED  ");

				sourceType = SourceType.RECORDED;
				searchField = 1;
				languageCode = "eng";

				globalSearchFilter = pPMHelper1.getGSFilter(sourceType,
						searchField, languageCode);
				/**
				 * DVR Filter to get booked series as group
				 * */
				DVRFilter dvrFilters[] = new DVRFilter[1];
				dvrFilters[0] = DVRFilter.getDVRFilter();
				dvrFilters[0]
						.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_SINGLE_TBR);
				dvrFilters[0]
						.setEventStatus(ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDED_MASK
								| ContentFilterConstants.EVENT_STATUS_RECORDED_MASK);

				globalSearchFilter.setDVRFilters(dvrFilters);

				globalSearchProvider = pPMHelper1.getGSProvider(
						globalSearchFilter, this);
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

			} else if (recordEvent.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_FAILED) {
				TestLog.debug("[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_FAILED  ");

			}

		}
	}

	public void waitTimeComplete() {
		TestLog.info(mainClassName + "[waitTimeComplete] Entry");
		if (xTVLocator != null)
			plannerRequest = pPMHelper1.createplannerRequestStopRecord(
					(XTVEventLocator) xTVLocator, this);

		try {
			plannerRequest.send();
			TestLog.info("Sent planner request. Wait for event to book");
			stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
		} catch (PlannerException e) {
			TestLog.info(mainClassName
					+ " execute() PlannerException while sending request  "
					+ e.getMessageId());
		}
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

			gsResultsOne = (SearchResultItem) gsResult.elementAt(0);
			Content content = (Content) gsResultsOne.getContent();
			TestLog.info(mainClassName + " "
					+ ":onGlobalSearchRetrieval (): Content Source: "
					+ content.getSource());
			Event event = (Event) content;
			TestLog.info(mainClassName + " "
					+ ":onGlobalSearchRetrieval (): Event Got ");
			if (event.getEventName().equals(title)) {
				eventlocator = event.getEventLocator();
				recordSuccess = true;
				TestLog.info(mainClassName
						+ " "
						+ ":onGlobalSearchRetrieval (): RECORD SUCCESS. CHECK PLAYBACK");

				// Playing back the recorded event
				try {
					PlaybackConfig playBackConfig = PlaybackConfig
							.getPlaybackConfig();
					playBackConfig
							.setPosition(PlaybackConfig.PLAYBACK_OFFSET_START);
					TestLog.debug("SetPosition PLAYBACK_OFFSET_START");

					if (eventlocator != null) {
						StreamManager.getInstance().playback(eventlocator,
								playBackConfig);
						TestLog.debug("Playback called");
						stall(PPMContantFields.WAIT_TIME_FOR_RECORD);
					}
				} catch (InvalidParameterException e) {
					TestLog.debug("InvalidParameterException"
							+ e.getMessageId());
					setResult(FAIL);
				} catch (StreamException e) {
					TestLog.debug("StreamException" + e.getMessageId());
					setResult(FAIL);
				} catch (Exception e) {
					TestLog.debug("Exception" + e.getMessage());
					setResult(FAIL);
				}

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

	public void streamStateChanged(int streamType, int newState) {

		TestLog.debug(mainClassName
				+ "[streamStateChanged]Callback for streamstateChanged");
		TestLog.debug(mainClassName + "[streamStateChanged] StreamType : "
				+ streamType + "and NewState : " + newState);

		if ((newState == StreamStateListener.STREAM_STARTED) && !streamStarted
				&& StreamType.PLAYBACK == streamType) {
			try {
				streamStarted = true;
				TestLog.debug(mainClassName
						+ "[streamStateChanged] STREAM_STARTED");
				StreamManager.getInstance().getStream().stop();
				stall(PPMContantFields.WAIT_TIME_FOR_TUNE);
			} catch (StreamException e) {
				TestLog.debug(mainClassName
						+ "[streamStateChanged]Stream Exception in stream state changed "
						+ e.getMessageId());
				playBackSuccess = false;
			}
		}

		if ((newState == StreamStateListener.STREAM_STOPPED) && streamStarted) {
			playBackSuccess = true;
			TestLog.debug(mainClassName
					+ "[streamStateChanged] STREAM_STOPPED : Testcase Passed");

			try {
				StreamManager.getInstance().deRegisterListener(
						StreamListener.STREAM_STATE_LISTENER, this);
			} catch (InvalidParameterException e) {
				TestLog.debug(mainClassName
						+ "[streamStateChanged]InvalidParameterException in uninit "
						+ e.getMessageId());
				playBackSuccess = false;
			}

			// Cleanup the event after playing back
			plannerRequest = pPMHelper1.createplannerRequestForDelete(
					(XTVEventLocator) xTVLocator, this);
			try {
				plannerRequest.send();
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

}