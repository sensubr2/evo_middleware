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
 * 	 Task/Module Name 	:	 Unified Resource Conflict Manager
 * 	 File Name			:	 URCM_001_BC_ConflictResolution.java            
 * 	 Author				:	 silambarasanm                  
 * 	 Date				:	 Dec 2, 2013           
 *****************************************************************************
 */
package com.nds.droid.app.testcases.URCM.BookingConflict;

import com.nds.core.content.Content;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMHelper1;
import com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.URCM.URCMSuite;
import com.nds.droid.app.testcases.URCM.URCMHelper.URCMConstantFields;
import com.nds.droid.app.testcases.URCM.URCMHelper.URCMHelper;
import com.nds.droid.framework.testapp.TestCaseEx;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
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
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.rcm.ConflictEvent;
import com.nds.epg.rcm.ConflictListener;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEvent;

/**
 * Description:Check and resolve the conflict. 1. Book two future events e1 and
 * e2 of service s1 and s2. e1 and e2 should overlap in time. Book event e3 of
 * service s3. 2. After fail response from PPM, check for conflict with
 * initiator(here e3) in URCM 3. Get the conflict items using controller.
 * 4.Resolve the conflict by using resolveConflict()
 */

public class URCM_023_BC_Reboot extends TestCaseEx implements
		PlannerEventListener, PlannerRequestListener, ConflictListener,
		GlobalSearchListener {

	private String mainClassName = "URCM_023_BC_Reboot ";

	private PPMHelper1 pPMHelper1;
	private URCMHelper conflictHelper;
	private RecordHelper recordHelper;
	private DVBEventList eventList1, eventList2, eventList3;
	private PlannerRequest plannerRequest[];
	private Event event1, event2, event3;
	private boolean ppmConflictResponse;

	private String languageCode;
	private int searchField;
	private int sourceType;
	private GlobalSearchFilter globalSearchFilter;
	private GlobalSearchProvider globalSearchProvider;
	private GlobalSearchResultList gsResult;
	private boolean retrieveStatus;
	private SearchResultItem gsResultsOne;
	private int sourceOfResults;

	private boolean testCase;

	private int bookingCount;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(mainClassName + " init[] Entry ");
		boolean status = true;

		pPMHelper1 = PPMHelper1.getInstance(this);
		conflictHelper = URCMHelper.getInstance(this);
		plannerRequest = new PlannerRequest[3];
		recordHelper = new RecordHelper();

		try {
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e1) {
			TestLog.info(mainClassName
					+ " init() Delete Record Invalid Parameter exception"
					+ e1.getMessage());
			status = false;
		} catch (BookingException e1) {
			TestLog.info(mainClassName
					+ " init() Delete Record Booking exception"
					+ e1.getMessage());
			status = false;
		}

		try {
			URCMSuite.eventFilter.setEventFilterStartTime(EPGTime
					.getUTCCurrentTime());
		} catch (InvalidParameterException e) {
			TestLog.info(mainClassName + " init[] InvalidParameterException "
					+ e.getMessageId());
		}

		try {
			eventList1 = (DVBEventList) URCMSuite.serviceOne
					.getServiceEventList(URCMSuite.eventFilter);

			TestLog.info(mainClassName + "[init()] Size of Event List 1 is = "
					+ eventList1.size());
			eventList2 = (DVBEventList) URCMSuite.serviceTwo
					.getServiceEventList(URCMSuite.eventFilter);
			TestLog.info(mainClassName + "[init()] Size of Event List 2 is = "
					+ eventList2.size());
			eventList3 = (DVBEventList) URCMSuite.serviceThree
					.getServiceEventList(URCMSuite.eventFilter);
			TestLog.info(mainClassName + "[init()] Size of Event List 3 is = "
					+ eventList3.size());
		} catch (InvalidServiceException e1) {
			TestLog.info(mainClassName + " init[] InvalidServiceException "
					+ e1.getMessageId());
			status = false;
		} catch (InvalidEventFilterException e1) {
			TestLog.info(mainClassName + " init[] InvalidServiceException "
					+ e1.getMessageId());
			status = false;
		}
		TestLog.info(mainClassName + " init[] Assigning Events");
		event1 = (Event) eventList1.elementAt(10);
		event2 = (Event) eventList2.elementAt(10);
		event3 = (Event) eventList3.elementAt(10);

		TestLog.info(mainClassName + " init[] Creating Planner Request");
		plannerRequest = conflictHelper.createBookingConflictRequest(event1,
				event2, event3, pPMHelper1, this);
		try {
			plannerRequest[0].send();
			TestLog.info(mainClassName + " init[] send 1");
			plannerRequest[1].send();
			TestLog.info(mainClassName + " init[] send 2");
			plannerRequest[2].send();
			TestLog.info(mainClassName + " init[] send 3");
			stall(URCMConstantFields.STALL_TIME_BC_CONFLICT_BOOK);
			TestLog.info(mainClassName
					+ " init[] Planner Request Sent for creating conflict ");
		} catch (PlannerException e) {
			TestLog.info(mainClassName + " init[] PlannerException "
					+ e.getMessageId());
			status = false;
		}

		return status;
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

			bookingCount++;
			TestLog.info(mainClassName
					+ "[onPlannerResponse] Booking count :  " + bookingCount);
			/*
			 * if (bookingCount == 2) setRebootStatus(true);
			 */

		} else if (responseEvent.getRequestStatus() == PlannerRequestStatus.FAILED
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(mainClassName + "[onPlannerResponse] Booking FAIL :  ");

		} else if (responseEvent.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.CANCEL_BOOKING) {
			TestLog.info(mainClassName + "[onPlannerResponse] CANCEL SUCCESS ");

		} else if (responseEvent.getRequestStatus() == PlannerRequestStatus.RESOURCE_CONFLICT
				&& responseEvent.getPlannerRequest().getRequestInfo()
						.getRequestType() == PlannerRequestType.BOOK) {
			ppmConflictResponse = true;
			setRebootStatus(true);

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

	public void execute() {

		TestLog.info(mainClassName + " execute[] Called ");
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
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);
		dvrFilters[0]
				.setEventStatus(ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK
						| ContentFilterConstants.EVENT_STATUS_DOWNLOAD_IN_PROGRESS_MASK
						| ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK);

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

	public void unInit() {
		TestLog.info(mainClassName + " unInit[] Entry ");
		TestLog.info(mainClassName + " unInit[] ppmConflictResponse "
				+ ppmConflictResponse);
		TestLog.info(mainClassName + " unInit[] bookingCount " + bookingCount);
		TestLog.info(mainClassName + " unInit[] testCase " + testCase);

		if (pPMHelper1 != null) {
			boolean status = pPMHelper1.destroyInstances(this);
			TestLog.info(mainClassName + " unInit[] PPM destroyInstances "
					+ status);
		}
		if (conflictHelper != null) {
			boolean status = conflictHelper.destroyInstances(this);
			TestLog.info(mainClassName + " unInit[] URCM destroyInstances "
					+ status);
		}

		if (testCase) {
			TestLog.info(mainClassName + " unInit() Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(mainClassName + " unInit() Test case FAIL");
			setResult(FAIL);
		}

		recordHelper = null;
		plannerRequest = null;
		recordHelper = null;
		eventList1 = null;
		eventList2 = null;
		eventList3 = null;
		event2 = null;
		event3 = null;
		conflictHelper = null;
		pPMHelper1 = null;

		System.gc();
		TestLog.info(mainClassName + " unInit() Exit");

	}

	public void onPlannerEvent(PlannerEvent plannerEvent) {
		TestLog.info(mainClassName + " onPlannerEvent[] Called ");

	}

	public void onConflictNotification(ConflictEvent event) {
		TestLog.info(mainClassName + " onConflictNotification[] Called ");

	}

	public void resume(String sequenceId, TestCaseParam param) {

		TestLog.info(mainClassName + " resume[] Called ");
		pPMHelper1 = PPMHelper1.getInstance(this);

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
			TestLog.info(mainClassName + " " + "gsResult size:"
					+ gsResult.size());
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
				Content content = gsResultsOne.getContent();
				TestLog.info(mainClassName + " " + " sourceOfResults "
						+ sourceOfResults);
				XTVEvent event = (XTVEvent) content;
				try {
					if (event.getServiceLocator().compareLocator(
							URCMSuite.serviceThree.getServiceLocator())) {
						TestLog.info(mainClassName + " "
								+ " Initiator Booked! Test case Fail");
						testCase = false;

					} else {

						testCase = true;
					}
				} catch (Exception e) {

					TestLog.info(mainClassName + " " + " Exception "
							+ e.getMessage());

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

}