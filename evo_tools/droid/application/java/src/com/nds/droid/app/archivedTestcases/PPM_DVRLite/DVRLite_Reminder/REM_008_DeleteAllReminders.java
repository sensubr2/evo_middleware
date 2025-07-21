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
 * 	 File Name			:	 REM_008_DeleteAllReminders.java            
 * 	 Author				:	 silambarasanm                  
 * 	 Date				:	 June 3, 2013           
 *****************************************************************************
 */
package com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_Reminder;

import java.util.Hashtable;

import com.nds.core.content.Content;
import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM_DVRLite.DVRLite_PPMHelper.PPMHelper1;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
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
import com.nds.epg.ppm.PlannerParam;
import com.nds.epg.ppm.PlannerParam.BookingCancellationType;
import com.nds.epg.ppm.PlannerParam.BookingStrategy;
import com.nds.epg.ppm.PlannerParam.BookingType;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestInfo;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestParamType;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEvent;

/**
 * Book a series of events for reminder. Do a gsa search and delete all the
 * reminders.
 * 
 */
public class REM_008_DeleteAllReminders extends TestCase implements
		PlannerRequestListener, GlobalSearchListener, PlannerEventListener {
	private String mainClassName = "REM_008_DeleteAllReminders ";
	private PPMHelper1 pPMHelper1;
	private PlannerRequest plannerRequest;
	private Hashtable reqTable;
	private PlannerRequestInfo plannerRequestInfo;
	private EventLocator dvbEventLocator;
	private ServiceList serList;
	private int indexOfService;
	private Service service;
	private boolean bookingSucess;
	private EventList eventList;
	private Event event;
	private GlobalSearchFilter globalSearchFilter;
	private GlobalSearchProvider globalSearchProvider;
	private GlobalSearchResultList gsResult;
	private String languageCode;
	private int searchField;
	private int sourceType;
	private int bookingSucessCount;
	private int deleteSuccessCount;
	private int requestSent;

	private boolean retrieveStatus;
	private SearchResultItem gsResultsOne;
	private int sourceOfResults;

	/**
	 * <li>Get service list</li> <li>Get service and event list of that service</li>
	 * <li>book an event for reminder</li>
	 * */
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(mainClassName + " init() entry");
		boolean status = false;
		try {
			ReminderOperartion.deleteAllReminders();
		} catch (InvalidParameterException e1) {
			TestLog.info(mainClassName
					+ " init() Delete Reminder Invalid Parameter exception"
					+ e1.getMessage());
		} catch (BookingException e1) {
			TestLog.info(mainClassName
					+ " init() Delete Reminder Booking exception"
					+ e1.getMessage());
		}
		requestSent = 2;

		ServiceSelector serviceSelector = new ServiceSelector();
		serList = serviceSelector.getServiceList();
		TestLog.info(mainClassName + " init() serList size " + serList.size());
		try {
			indexOfService = serList
					.findService(PPMContantFields.SERVICE_NUMBER_101);
			service = (Service) serList.elementAt(indexOfService);
			TestLog.info(mainClassName + " init()  Service name = "
					+ service.getServiceName());

			pPMHelper1 = PPMHelper1.getInstance(this);

			eventList = pPMHelper1.getEventList(service);
			if (eventList == null && eventList.size() < 1) {
				TestLog.info(mainClassName + " init(): Tets case fail");
				return false;
			}
			event = (Event) eventList.elementAt(requestSent++);
			TestLog.info(mainClassName + " init(): event name "
					+ event.getEventName());
			dvbEventLocator = event.getEventLocator();

			reqTable = new Hashtable();
			if (dvbEventLocator != null) {
				TestLog.info(mainClassName + " dvbEventLocator is not null ");
				// set the Locator
				reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
						dvbEventLocator);
				// set the target type
				reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
						new Integer((PlannerParam.TargetType.LOCAL_PVR)));
				// set the booking strategy
				reqTable.put(new Integer(
						PlannerRequestParamType.BOOKING_STRATEGY), new Integer(
						BookingStrategy.SCHEDULE));

				// set the booking strategy
				reqTable.put(new Integer(
						PlannerRequestParamType.AUTO_TUNE_OPTION), new Boolean(
						false));
				// set the booking type
				reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
						new Integer(BookingType.REMIND));
				// get planner request info from helper class
				plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
						PlannerRequestType.BOOK, reqTable);
				// get planner request from helper class
				plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
						plannerRequestInfo);
				plannerRequest.send();

				TestLog.info(mainClassName
						+ " Planner request for booking an eent sent");
				stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);

			} else {
				TestLog.info(mainClassName + " init() : event locator is null ");
			}

			status = true;
		} catch (Exception e) {
			PPMHelper1.PrintException(e, mainClassName);
		}
		return status;
	}

	/**
	 * <li>if booking is success</li> <li>delete all booked reminder</li> <li>
	 * wait for planner notification with Delete success</li>
	 * */

	public void execute() {
		TestLog.info(mainClassName + " execute() entry : booking sucess "
				+ bookingSucess);
		if (bookingSucess) {
			sourceType = SourceType.RECORDED;// ParameterExtractor.getIntParamValue(tcp,
												// "sourceType");
			searchField = 1; // ParameterExtractor.getIntParamValue(tcp,"searchField");
			languageCode = "eng";// ParameterExtractor.getIntParamValue(tcp,"languageCode");

			globalSearchFilter = pPMHelper1.getGSFilter(sourceType,
					searchField, languageCode);
			/**
			 * DVR Filter to get Record in progress event
			 * */
			DVRFilter dvrFilters[] = new DVRFilter[1];
			dvrFilters[0] = DVRFilter.getDVRFilter();
			dvrFilters[0]
					.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_REMINDER);
			/*
			 * dvrFilters[0] .setEventStatus(ContentFilterConstants.
			 * EVENT_STATUS_BOOKED_FOR_REMINDER_MASK);
			 */

			globalSearchFilter.setDVRFilters(dvrFilters);

			globalSearchProvider = pPMHelper1.getGSProvider(globalSearchFilter,
					this);
			try {
				globalSearchProvider.startSearch();
				TestLog.info(mainClassName
						+ " execute() start search : wait for notification");
				stall(PPMContantFields.GSA_WIATING_TIME);
			} catch (GlobalSearchException e) {
				TestLog.info(mainClassName
						+ " execute() GlobalSearchException while starting search "
						+ e.getMessageId());
				e.printStackTrace();
			}
		} else {
			TestLog.info(mainClassName + " execute() booking is not sucess ");
		}

	}

	/**
	 * <li>destroy all instance which is used in test case</li> <li>set the
	 * result</li> <li>initialize all object which is used in test cases to NULL
	 * </li> <li>set the result of the test case</li>
	 * 
	 * */

	public void unInit() {
		TestLog.info(mainClassName + " unInit() Entry");
		TestLog.info(mainClassName + " unInit() bookingSucess " + bookingSucess);
		TestLog.info(mainClassName + " unInit() bookingSucessCount "
				+ bookingSucessCount);
		TestLog.info(mainClassName + " unInit() deleteSuccessCount "
				+ deleteSuccessCount);
		boolean status = pPMHelper1.destroyInstances(this);
		TestLog.info(mainClassName + " unInit() status " + status);
		if ((bookingSucessCount - 1) == deleteSuccessCount) {
			TestLog.info(mainClassName + " unInit() Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(mainClassName + " unInit() Test case FAIL");
			setResult(FAIL);
		}

		plannerRequestInfo = null;
		reqTable = null;
		serList = null;
		service = null;
		pPMHelper1 = null;
		System.gc();
		TestLog.info(mainClassName + " unInit() Exit");
	}

	/**
	 * Call-back method that notifies application with the planner request
	 * status.
	 * 
	 * @param responseEvent
	 *            response event object i.e. {@link PlannerResponseEvent}
	 * 
	 *            On receiving the call-back, application need to get the status
	 *            object via {@link PlannerResponseEvent#getRequestStatus()}. <br>
	 *            If the request status returned by
	 *            {@link PlannerResponseEvent#getRequestStatus()} method is
	 *            {@link PlannerRequestStatus#SUCCESS}, it indicate the request
	 *            sent previously for the planner operation is completed and the
	 *            expected out data is available. <br>
	 * @see PlannerResponseEvent
	 */
	public void onPlannerResponse(PlannerResponseEvent event) {

		TestLog.info(mainClassName
				+ " onPlannerResponse() planner response Event "
				+ event.getRequestStatus());

		TestLog.info(mainClassName
				+ " onPlannerResponse() planner response Type "
				+ event.getPlannerRequest().getRequestInfo().getRequestType());
		if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(mainClassName
					+ "onPlannerResponse() Booking is sucess :  ");
			bookingSucessCount++;
			pPMHelper1.destroyPlannerRequest(event.getPlannerRequest());
			if (requestSent <= 7 && requestSent <= eventList.size()) {
				try {

					Event evenToBook = (Event) eventList
							.elementAt(requestSent++);
					bookAnEvent(evenToBook);
					stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);

				} catch (Exception e) {
					TestLog.info(mainClassName
							+ " onPlannerResponse(): exception");
					PPMHelper1.PrintException(e, mainClassName);
				}
			} else {
				bookingSucess = true;
			}

		} else if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.CANCEL_BOOKING) {
			pPMHelper1.destroyPlannerRequest(event.getPlannerRequest());
			TestLog.info(mainClassName
					+ "onPlannerResponse() deleteing an event is sucess ");
			deleteSuccessCount++;

		} else {
			TestLog.info(mainClassName
					+ "onPlannerResponse Booking is fail or delete fail :");
		}
	}

	private void bookAnEvent(Event eventToBook) throws Exception {

		TestLog.info(mainClassName + " bookAnEvent(): entry: "
				+ eventToBook.getEventName());
		dvbEventLocator = eventToBook.getEventLocator();
		reqTable = new Hashtable();
		// set the Locator
		reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
				dvbEventLocator);
		// set the target type
		reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));
		// set the booking strategy
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
				new Integer(BookingStrategy.SCHEDULE));

		// set the booking strategy
		reqTable.put(new Integer(PlannerRequestParamType.AUTO_TUNE_OPTION),
				new Boolean(false));

		// set the booking type
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
				new Integer(BookingType.REMIND));
		plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
				PlannerRequestType.BOOK, reqTable);
		plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
				plannerRequestInfo);
		plannerRequest.send();
		TestLog.info(mainClassName
				+ " bookAnEvent(): book for remind  request sent:");
		TestLog.info(mainClassName + " bookAnEvent(): exit:");
	}

	/**
	 * <p>
	 * <code>GlobalSearchListenerImpl</code> class is used to handle global
	 * search events that are triggered to indicate the status of the search.
	 * The global search status events are notification to application for: <br>
	 * <ol>
	 * <li>For the search start status through
	 * {@link #onGlobalSearchStart(GlobalSearchProvider, int)}.</li>
	 * <li>For the search stop status through
	 * {@link #onGlobalSearchStop(GlobalSearchProvider, int)}.</li>
	 * <li>For the search close status through
	 * {@link #onGlobalSearchClose(GlobalSearchProvider, int)}.</li>
	 * <li>For the session error status through
	 * {@link #onGlobalSearchError(GlobalSearchProvider, int)}.</li>
	 * <li>For the session expansion status through
	 * {@link #onGlobalSearchExpand(GlobalSearchProvider, int)}.</li>
	 * </ol>
	 * </p>
	 * 
	 * <table border="2" bordercolor="#336699" cellpadding="2" cellspacing="2" * width="100%" summary="This table gives mapping between the callback method * that would be called on the event recieved.">
	 * <CAPTION><EM>This table gives
	 * mapping between the callback method that would be called on the event
	 * recieved.</EM></CAPTION>
	 * <tr>
	 * <th bgcolor="#cccccc">Status Event</th>
	 * <th bgcolor="#cccccc">callback Method to Application</th>
	 * </tr>
	 * <tr>
	 * <td>COMPLETED<br>
	 * IN_PROGRESS<br>
	 * INITIATED<br>
	 * </td>
	 * <td>onGlobalSearchStart()</td>
	 * </tr>
	 * <tr>
	 * <td>DISPOSE_SUCCESS</td>
	 * <td>onGlobalSearchClose()</td>
	 * </tr>
	 * <tr>
	 * <td>RETRIEVAL_SUCCESS</td>
	 * <td>onGlobalSearchRetrieval()</td>
	 * </tr>
	 * <tr>
	 * <td>STOP_SUCCESS</td>
	 * <td>onGlobalSearchStop()</td>
	 * </tr>
	 * <tr>
	 * <td>EXPAND_RESULT_SUCCESS</td>
	 * <td>onGlobalSearchExpand()</td>
	 * </tr>
	 * <tr>
	 * <td>FAILED<br>
	 * INTERRUPTED<br>
	 * TIMEDOUT_STOP_FAILED<br>
	 * TIMEDOUT<br>
	 * DISPOSE_FAILED<br>
	 * RETRIEVAL_FAILED<br>
	 * RETRIEVAL_INSUFFICIENT<br>
	 * STOP_FAILED<br>
	 * EXPAND_RESULT_FAILED<br>
	 * </td>
	 * <td>onGlobalSearchError()</td>
	 * </tr>
	 * </table>
	 * 
	 * @see SearchStatus
	 */

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchClose");
		TestLog.info(mainClassName + "onGlobalSearchClose ");

	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchError");
		TestLog.info(mainClassName + "onGlobalSearchError ");
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchExpand");
		TestLog.info(mainClassName + "onGlobalSearchExpand ");
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		PPMHelper1.printGlobalSearchStatus(status, "onGlobalSearchRetrieval");
		TestLog.info(mainClassName + "onGlobalSearchRetrieval ");

		int gsResultSize = 0;

		try {
			gsResult = globalSearchProvider.getSearchResultList();
			gsResultSize = gsResult.size();
		} catch (GlobalSearchException e) {
			TestLog.info(mainClassName
					+ "GlobalSearchException : while getting results"
					+ e.getMessageId());
		}
		if (gsResult != null && gsResultSize > 0) {
			TestLog.info(mainClassName + " " + " Global search result "
					+ gsResult.size());
			EventLocator eventLocator = null;
			for (int i = 0; i < gsResultSize; i++) {

				gsResultsOne = (SearchResultItem) gsResult.elementAt(i);
				Content content = (Content) gsResultsOne.getContent();
				sourceOfResults = gsResultsOne.getContent().getSource();

				TestLog.info(mainClassName + " " + " sourceOfResults "
						+ sourceOfResults);
				TestLog.info(mainClassName + " "
						+ ":onGlobalSearchRetrieval (): Content Source: "
						+ content.getSource());
				TestLog.info(mainClassName + " " + "CurrentIndex: "
						+ gsResult.getCurrentIndex());

				pPMHelper1.printGlobalSearchResult(gsResultsOne);

				Event event = (Event) content;
				if (event instanceof XTVEvent) {
					eventLocator = (EventLocator) event.getEventLocator();
				} else {

					TestLog.info("Event is not an XTVEVENT. Continue to fetch another Event");
					continue;

				}

				try {
					pPMHelper1 = PPMHelper1.getInstance(this);
					reqTable = new Hashtable();
					if (eventLocator != null) {
						// set the Locator
						reqTable.put(new Integer(
								PlannerRequestParamType.LOCATOR), eventLocator);
						// set the target type
						reqTable.put(new Integer(
								PlannerRequestParamType.TARGET_TYPE),
								new Integer(PlannerParam.TargetType.LOCAL_PVR));

						// set the booking type
						reqTable.put(
								new Integer(
										PlannerRequestParamType.CANCELLATION_TYPE),
								new Integer(BookingCancellationType.DELETE_ITEM));

						// get planner request info from helper class
						plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
								PlannerRequestType.CANCEL_BOOKING, reqTable);

						// get planner request from helper class
						plannerRequest = pPMHelper1.getPlannerRequestInstance(
								this, plannerRequestInfo);
						plannerRequest.send();
						stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);

					} else {
						TestLog.info(mainClassName + " "

						+ " onGlobalSearchRetrieval() : event locator is null ");
					}

				} catch (Exception e) {
					TestLog.info(mainClassName + " "
							+ " onGlobalSearchRetrieval() : Exception ");
					PPMHelper1.PrintException(e, mainClassName + " :");

				}
			} // END OF FOR

		} // END OF IF
	}// END OF SEARCH RETIEVAL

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

	public void onPlannerEvent(PlannerEvent plannerEvent) {
		// TODO Auto-generated method stub

	}

}
