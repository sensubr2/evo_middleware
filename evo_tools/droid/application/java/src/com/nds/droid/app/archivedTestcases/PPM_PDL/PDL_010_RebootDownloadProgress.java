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
 * 	 File Name			:	 PDL_001_PDLPlayBack.java            
 * 	 Author				:	 silambarasanm                  
 * 	 Date				:	 Feb 17, 2014           
 *****************************************************************************
 */
package com.nds.droid.app.testcases.PPM_PDL;

import com.nds.core.content.Content;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMHelper1;
import com.nds.droid.framework.testapp.TestCaseEx;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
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
import com.nds.epg.ppm.PlannerDownloadSessionConfig;
import com.nds.epg.ppm.PlannerEvent;
import com.nds.epg.ppm.PlannerEventListener;
import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerParam;
import com.nds.epg.ppm.PlannerParam.BookingType;
import com.nds.epg.ppm.PlannerRecordEvent;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.ppm.PlannerSessionConfig;
import com.nds.epg.ppm.PlannerSessionEvent;
import com.nds.epg.ppm.PlannerUpdateEvent;
import com.nds.epg.xtvsi.IPEvent;
import com.nds.epg.xtvsi.PDLEvent;
import com.nds.epg.xtvsi.XTVEventLocator;

/**
 * Download a PDL and reboot the STB
 * 
 */

public class PDL_010_RebootDownloadProgress extends TestCaseEx implements
		PlannerEventListener, PlannerRequestListener, GlobalSearchListener {

	private String mainClassName = "PDL_010_RebootDownloadProgress ";
	private PPMHelper1 pPMHelper1;
	private boolean status;
	private PlannerRequest plannerRequest;
	private boolean eventDeletedSucess;
	private PlannerUpdateEvent updateEvent;
	private PlannerRecordEvent recordEvent;
	TimerManager timerManager;
	String title;

	private IPEvent shortPDL;

	private PlannerDownloadSessionConfig sesConfig;
	private PlannerSessionEvent sessionEvent;
	private String gsaClassName = "GlobalSearchListenerImpl ";
	private boolean retrieveStatus;
	private SearchResultItem gsResultsOne;
	private int sourceOfResults;
	private String languageCode;
	private int searchField;
	private int sourceType;
	private GlobalSearchFilter globalSearchFilter;
	private GlobalSearchProvider globalSearchProvider;
	private GlobalSearchResultList gsResult;
	private boolean downloadInGoodShape;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info(mainClassName + " [init] Entry");

		// Select service to be TBRed

		try {

			pPMHelper1 = PPMHelper1.getInstance(this);
			shortPDL = PPM_PDLSuite.ShortPDLEventList[0];

			// Create Session Config Info
			sesConfig = (PlannerDownloadSessionConfig) PlannerSessionConfig
					.getPlannerSessionConfig(PlannerParam.SessionParam.SessionType.DOWNLOAD);
			sesConfig
					.setSessionStartType(PlannerParam.SessionParam.SessionStartType.IMMEDIATE);
			sesConfig
					.setSessionQueueOption(PlannerParam.SessionParam.SessionQueueOption.ADD_TO_TOP);
			sesConfig
					.setSessionConfigInfo(PlannerParam.SessionParam.SessionConfigInfo.RESERVE_DISK_ON_START_FLAG);

			TestLog.info(mainClassName + " [init] IP event Name:"
					+ shortPDL.getEventName());
			TestLog.info(mainClassName + " [init] IP event URL:"
					+ shortPDL.getEventURL());
			// Create planner request
			plannerRequest = pPMHelper1.createplannerRequestForPDL(sesConfig,
					shortPDL, this);

			plannerRequest.send();
			TestLog.info(mainClassName + " [init] Sent for PDL Booking");
			stall(PPMContantFields.WAIT_TIME_FOR_PDL_COMPLETE);
			status = true;
		} catch (PlannerException e) {
			TestLog.info(mainClassName + " [init] PlannerException"
					+ e.getMessageId());
			status = false;
		}

		return status;

	}

	public void execute() {

		TestLog.info(mainClassName + " [execute] Block Entry ");

		TestLog.info(mainClassName + " [execute] Block Exit ");

	}

	public void unInit() {

		TestLog.info(mainClassName + " [unInit] Entry");
		TestLog.info(mainClassName + " [unInit] downloadInGoodShape "
				+ downloadInGoodShape);
		TestLog.info(mainClassName + " [unInit] eventDeletedSucess "
				+ eventDeletedSucess);

		boolean status = false;

		if (pPMHelper1 != null)
			status = pPMHelper1.destroyInstances(this);
		TestLog.info(mainClassName + " unInit() status " + status);

		if (downloadInGoodShape) {
			TestLog.info(mainClassName + " [unInit] Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(mainClassName + " [unInit] Test case FAIL");
			setResult(FAIL);
		}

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

		TestLog.info(mainClassName + "[onPlannerEvent] Entry  ");
		if (plannerEvent instanceof PlannerUpdateEvent) {

			TestLog.info(mainClassName + "[onPlannerEvent] getBookingType "
					+ ((PlannerUpdateEvent) plannerEvent).getBookingType());
			TestLog.info(mainClassName + "[onPlannerEvent]getEventType  "
					+ ((PlannerUpdateEvent) plannerEvent).getEventType());

			updateEvent = (PlannerUpdateEvent) plannerEvent;

			if (updateEvent.getBookingType() == BookingType.CONTENT_DOWNLOAD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_BOOKED) {
				TestLog.info(mainClassName + "[onPlannerEvent] UPDATE PLANNER_UPDATE_EVENT_TYPE_BOOKED  ");
				updateEvent.getLocator();

			} else if (updateEvent.getBookingType() == BookingType.CONTENT_DOWNLOAD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_CANCELLED) {
				TestLog.info(mainClassName + "[onPlannerEvent] UDPATE PLANNER_UPDATE_EVENT_TYPE_CANCELLED  ");

			} else if (updateEvent.getBookingType() == BookingType.CONTENT_DOWNLOAD
					&& updateEvent.getEventType() == PlannerUpdateEvent.PLANNER_UPDATE_EVENT_TYPE_UPDATED) {
				TestLog.info(mainClassName + "[onPlannerEvent] UPDATE PLANNER_UPDATE_EVENT_TYPE_UPDATED");

			}

		} else if (plannerEvent instanceof PlannerRecordEvent) {

			recordEvent = (PlannerRecordEvent) plannerEvent;
			TestLog.info(mainClassName + "[onPlannerEvent] getNotificationType "
					+ recordEvent.getNotificationType());
			TestLog.info(mainClassName + "[onPlannerEvent]getRecordReasonCode  "
					+ recordEvent.getRecordReasonCode());

			if (recordEvent.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED) {
				TestLog.info(mainClassName + "[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STARTED  ");

			} else if (recordEvent.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED) {
				TestLog.info(mainClassName + "[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED  ");

			} else if (recordEvent.getNotificationType() == PlannerRecordEvent.PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_FAILED) {
				TestLog.info(mainClassName + "[onPlannerEvent] RECORD PLANNER_RECORD_NOTIFICATION_TYPE_RECORD_FAILED  ");

			}

		} else if (plannerEvent instanceof PlannerSessionEvent) {

			sessionEvent = (PlannerSessionEvent) plannerEvent;
			TestLog.info(mainClassName + "[onPlannerEvent] getSessionStatus "
					+ sessionEvent.getSessionStatus());
			TestLog.info(mainClassName + "[onPlannerEvent]getSessionType  "
					+ sessionEvent.getSessionType());

			if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_STARTED) {

				TestLog.info(mainClassName + "[onPlannerEvent] SESSION_STATUS_STARTED  ");
				setRebootStatus(true);
			} else if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_PROGRESS) {

				TestLog.info(mainClassName + "[onPlannerEvent] SESSION_STATUS_PROGRESS  ");
			} else if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_COMPLETED) {

				TestLog.info(mainClassName + "[onPlannerEvent] SESSION_STATUS_COMPLETED  ");
			} else if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_DESTROYED) {

				TestLog.info(mainClassName + "[onPlannerEvent] SESSION_STATUS_DESTROYED  ");
			} else if (sessionEvent.getSessionStatus() == PlannerParam.SessionParam.SessionStatus.SESSION_STATUS_ERROR_OCCURED) {

				TestLog.info(mainClassName + "[onPlannerEvent] SESSION_STATUS_ERROR_OCCURED  ");
			}

		}
	}

	public void resume(String sequenceId, TestCaseParam param) {

		TestLog.info(mainClassName + " [resume] Block Entry");

		pPMHelper1 = PPMHelper1.getInstance(this);

		sourceType = SourceType.RECORDED;
		searchField = 1;
		languageCode = "eng";

		globalSearchFilter = pPMHelper1.getGSFilter(sourceType, searchField,
				languageCode);
		/**
		 * DVR Filter to get Record in progress event
		 * */
		DVRFilter dvrFilters[] = new DVRFilter[1];
		dvrFilters[0] = DVRFilter.getDVRFilter();
		dvrFilters[0]
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_DOWNLOAD);
		dvrFilters[0]
				.setEventStatus(ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_DOWNLOAD_MASK
						| ContentFilterConstants.EVENT_STATUS_DOWNLOAD_IN_PROGRESS_MASK
						| ContentFilterConstants.EVENT_STATUS_DOWNLOADED_MASK);

		globalSearchFilter.setDVRFilters(dvrFilters);

		globalSearchProvider = pPMHelper1.getGSProvider(globalSearchFilter,
				this);
		try {
			TestLog.info("Start Search");
			globalSearchProvider.startSearch();
			TestLog.info(mainClassName
					+ " execute() start search : wait for notification");
			stall(PPMContantFields.GSA_WIATING_TIME);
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

	// GSA methods
	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchClose");
		TestLog.info(mainClassName + " " + gsaClassName
				+ "onGlobalSearchClose ");

	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchError");
		TestLog.info(mainClassName + " " + gsaClassName
				+ "onGlobalSearchError ");
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchExpand");
		TestLog.info(mainClassName + " " + gsaClassName
				+ "onGlobalSearchExpand ");
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchRetrieval");
		TestLog.info(mainClassName + " " + gsaClassName
				+ "onGlobalSearchRetrieval ");
		try {
			gsResult = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog.info(mainClassName + " " + gsaClassName
					+ "GlobalSearchException : while getting results"
					+ e.getMessageId());
		}
		if (gsResult != null && gsResult.size() > 0) {
			TestLog.info(mainClassName + " " + gsaClassName
					+ " Global search result " + gsResult.size());
			for (int i = 0; i < gsResult.size(); i++) {
				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				TestLog.info(mainClassName + " " + gsaClassName
						+ "CurrentIndex: " + gsResult.getCurrentIndex());
				pPMHelper1.printGlobalSearchResult(gsResultsOne);
				sourceOfResults = gsResultsOne.getContent().getSource();
				TestLog.info(mainClassName + " " + gsaClassName
						+ " sourceOfResults " + sourceOfResults);
				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				Content content = (Content) gsResultsOne.getContent();
				PDLEvent event = (PDLEvent) content;
				TestLog.info(mainClassName + " " + gsaClassName
						+ ":onGlobalSearchRetrieval (): event "
						+ event.getName());
			}
		}

		if (gsResult.size() > 0) {
			gsResultsOne = (SearchResultItem) gsResult.elementAt(0);
			Content content = (Content) gsResultsOne.getContent();
			TestLog.info(mainClassName + " " + gsaClassName
					+ ":onGlobalSearchRetrieval (): Content Source: "
					+ content.getSource());

			PDLEvent event = (PDLEvent) content;

			if ((event.getName()).equals(PPM_PDLSuite.ShortPDLEventList[0]
					.getEventName())) {

				TestLog.info(mainClassName
						+ " "
						+ ":onGlobalSearchRetrieval (): downloadInGoodShape = TRUE "
						+ content.getSource());
				downloadInGoodShape = true;
			} else {

				TestLog.info(mainClassName + ":Something Wrong with download");
			}

			// Delete the event
			plannerRequest = pPMHelper1.createplannerRequestForDelete(
					(XTVEventLocator) event.getEventLocator(), this);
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

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchStart");
		TestLog.info(mainClassName + " " + gsaClassName
				+ "onGlobalSearchStart ");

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
		TestLog.info(mainClassName + " " + gsaClassName + "onGlobalSearchStop ");
	}

}