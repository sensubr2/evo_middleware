/*****************************************************************************
 *  Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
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
 * 	 File Name			:	 REC_015_LockorKeepRecordedEvent.java            
 * 	 Author				:	 silambarasanm          
 * 	 Date				:	 June 3, 2013          
 *****************************************************************************
 */
package com.nds.droid.app.testcases.PPM.Recording;

import java.util.Hashtable;

import com.nds.core.content.Content;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMContantFields;
import com.nds.droid.app.testcases.PPM.PPMHelper.PPMHelper1;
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
import com.nds.epg.ppm.PlannerException;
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
import com.nds.epg.ppm.PlannerResponseExtraData;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.DiskEvent;
import com.nds.epg.xtvsi.DiskStoreType;

/**
 * Book an event and lock it using update. Do gsa search and check whether the
 * event property is set or not
 * 
 */
public class REC_015_LockorKeepRecordedEvent extends TestCase implements
		PlannerRequestListener, GlobalSearchListener, PlannerEventListener {
	private String mainClassName = "REC_015_LockorKeepRecordedEvent ";
	private PPMHelper1 pPMHelper1;

	private PlannerRequest plannerRequest;
	private Hashtable reqTable;
	private PlannerRequestInfo plannerRequestInfo;
	private EventLocator dvbEventLocator;
	private ServiceList serList;
	private int indexOfService;
	private Service service;
	private boolean bookingSucess;
	private int targetType;
	private boolean eventDeletedSucess = false;
	private String languageCode;
	private int searchField;
	private int sourceType;
	private GlobalSearchFilter globalSearchFilter;
	private GlobalSearchProvider globalSearchProvider;
	private GlobalSearchResultList gsResult;

	private String gsaClassName;
	private boolean retrieveStatus;
	private SearchResultItem gsResultsOne;
	private int sourceOfResults;
	private boolean lockOptionSet;
	private boolean updateRequestDone;

	/**
	 * <li>Get service list</li> <li>get required service</li> <li>get an future
	 * event locator</li>
	 * 
	 * */
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(mainClassName + " init() entry");
		boolean status = false;
		RecordHelper recordHelper = null;
		recordHelper = new RecordHelper();
		try {
			recordHelper.deleteAllRecords();
		} catch (InvalidParameterException e1) {
			TestLog.info(mainClassName
					+ " init() Delete Record Invalid Parameter exception"
					+ e1.getMessage());
		} catch (BookingException e1) {
			TestLog.info(mainClassName
					+ " init() Delete Record Booking exception"
					+ e1.getMessage());
		}
		Event event = null;
		gsaClassName = "GlobalSearchListenerImpl ";
		ServiceSelector serviceSelector = new ServiceSelector();
		serList = serviceSelector.getServiceList();
		try {
			indexOfService = serList
					.findService(PPMContantFields.SERVICE_NUMBER_102);
			service = (Service) serList.elementAt(indexOfService);
			TestLog.info(mainClassName + " init()  Service name = "
					+ service.getServiceName());
			boolean isFutureEvent = true;
			boolean isSeriesEvent = false;

			pPMHelper1 = PPMHelper1.getInstance(this);
			event = pPMHelper1.getEvent(service, isFutureEvent, isSeriesEvent);
			event.getEventName();
			dvbEventLocator = event.getEventLocator();
			TestLog.info(mainClassName + " init() dvbEventLocator "
					+ dvbEventLocator);
			status = true;
		} catch (Exception e) {
			TestLog.info(mainClassName + " init() Exception");
			PPMHelper1.PrintException(e, mainClassName);
		}

		// targetType = ParameterExtractor.getIntParamValue(tcp, "targetType");
		TestLog.info(mainClassName + " execute()  : targetType " + targetType);

		reqTable = new Hashtable();
		if (dvbEventLocator != null)
			// set the Locator
			reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
					dvbEventLocator);

		// set the Locator
		reqTable.put(
				new Integer(PlannerRequestParamType.DVB_EVENT_INFORMATION),
				event);

		// set the target type
		reqTable.put(new Integer(PlannerRequestParamType.TARGET_TYPE),
				new Integer(PlannerParam.TargetType.LOCAL_PVR));
		// set the booking strategy
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_STRATEGY),
				new Integer(BookingStrategy.SCHEDULE));
		// set the booking type
		reqTable.put(new Integer(PlannerRequestParamType.BOOKING_TYPE),
				new Integer(BookingType.RECORD));

		// get planner request info from helper class
		plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
				PlannerRequestType.BOOK, reqTable);
		// get planner request from helper class
		plannerRequest = pPMHelper1.getPlannerRequestInstance(this,
				plannerRequestInfo);
		try {
			plannerRequest.send();
			stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);
		} catch (PlannerException e) {
			TestLog.info(mainClassName
					+ " execute() PlannerException while sending request  "
					+ e.getMessageId());
		}

		return status;
	}

	/**
	 * <li>if tune is success get current locator</li> <li>check user
	 * subscription status</li> <li>create Planner Request info object with
	 * target Network PVR and request type BOOK</li> <li>create Planner Request
	 * object</li> <li>send a query</li>
	 * */

	public void execute() {
		TestLog.info(mainClassName + " execute() entry ");

		if (bookingSucess) {
			sourceType = SourceType.RECORDED;// "BROADCAST";//ParameterExtractor.getIntParamValue(tcp,
												// "sourceType");
			searchField = 1; // title;ParameterExtractor.getIntParamValue(tcp,"searchField");
			languageCode = "eng";// ParameterExtractor.getIntParamValue(tcp,
			// "languageCode");

			globalSearchFilter = pPMHelper1.getGSFilter(sourceType,
					searchField, languageCode);
			/**
			 * DVR Filter to get Record in progress event
			 * */
			DVRFilter dvrFilters[] = new DVRFilter[1];
			dvrFilters[0] = DVRFilter.getDVRFilter();
			dvrFilters[0]
					.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);
			dvrFilters[0]
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK);

			globalSearchFilter.setDVRFilters(dvrFilters);

			// gloabalSearchListener = new GlobalSearchListenerImpl();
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
		} else {
			TestLog.info(mainClassName + " execute() booking is not sucess ");
		}

	}

	/**
	 * <li>destroy all instance which is used in test case</li> <li>set the
	 * result</li> <li>initialize all object which is used in test cases to NULL
	 * </li> <li>create Planner Request object</li>
	 * 
	 * */

	public void unInit() {
		TestLog.info(mainClassName + " unInit() Entry");
		TestLog.info(mainClassName + " unInit() bookingSucess " + bookingSucess);
		TestLog.info(mainClassName + " unInit() updateRequestDone "
				+ updateRequestDone);
		TestLog.info(mainClassName + " unInit() lockOptionSet " + lockOptionSet);
		TestLog.info(mainClassName + " unInit() eventDeletedSucess "
				+ eventDeletedSucess);
		boolean status = pPMHelper1.destroyInstances(this);
		TestLog.info(mainClassName + " unInit() status " + status);
		if (lockOptionSet) {
			TestLog.info(mainClassName + " unInit() Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(mainClassName + " unInit() Test case FAIL");
			setResult(FAIL);
		}

		globalSearchProvider = null;
		globalSearchFilter = null;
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
				+ "onPlannerResponse() planner response Event status"
				+ event.getRequestStatus());
		TestLog.info(mainClassName + " notifyPlannerResponse() Event locator: "
				+ event.getExtraData().getValue(PlannerResponseExtraData.DESTINATION_LOCATOR));
		
		TestLog.info(mainClassName
				+ "onPlannerResponse() planner response Event request type"
				+ event.getPlannerRequest().getRequestInfo().getRequestType());

		if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.BOOK) {
			TestLog.info(mainClassName + "onPlannerResponse Booking is success");
			bookingSucess = true;
			boolean isDestroyed = pPMHelper1
					.destroyPlannerRequest(plannerRequest);
			TestLog.info(mainClassName
					+ "onPlannerResponse() is planner request destroyed "
					+ isDestroyed);

		} else if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.CANCEL_BOOKING) {
			stall(2000);
			this.eventDeletedSucess = true;

			TestLog.info(mainClassName
					+ "onPlannerResponse deleteing an event is sucess "
					+ this.eventDeletedSucess);

			boolean isDestroyed = pPMHelper1
					.destroyPlannerRequest(plannerRequest);
			TestLog.info(mainClassName
					+ "onPlannerResponse() is planner request destroyed "
					+ isDestroyed);

			try {
				globalSearchProvider.dispose();
				stall(PPMContantFields.GSA_WIATING_TIME);
			} catch (GlobalSearchException e) {
				TestLog.info(mainClassName
						+ "onPlannerResponse():GlobalSearchException "
						+ e.getMessageId());
			}

		} else if ((event.getRequestStatus() == PlannerRequestStatus.SUCCESS && event
				.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.UPDATE)) {

			this.updateRequestDone = true;
			boolean isDestroyed = pPMHelper1
					.destroyPlannerRequest(plannerRequest);
			TestLog.info(mainClassName
					+ "onPlannerResponse() is planner request destroyed "
					+ isDestroyed);

			try {

				globalSearchProvider.dispose();
				stall(PPMContantFields.GSA_WIATING_TIME);
			} catch (GlobalSearchException e) {
				TestLog.info(mainClassName
						+ "onPlannerResponse():GlobalSearchException "
						+ e.getMessageId());
			}

			/*
			 * sourceType = SourceType.RECORDED
			 * ;//"BROADCAST";//ParameterExtractor.getIntParamValue(tcp,
			 * "sourceType"); searchField = 1;
			 * //title;ParameterExtractor.getIntParamValue(tcp,"searchField");
			 * languageCode ="eng";// ParameterExtractor.getIntParamValue(tcp,
			 * //"languageCode");
			 */
			globalSearchFilter = pPMHelper1.getGSFilter(sourceType,
					searchField, languageCode);
			/**
			 * DVR Filter to get Record in progress event
			 * */
			DVRFilter dvrFilters[] = new DVRFilter[1];
			dvrFilters[0] = DVRFilter.getDVRFilter();
			dvrFilters[0]
					.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);
			dvrFilters[0]
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK);

			globalSearchFilter.setDVRFilters(dvrFilters);

			// gloabalSearchListener = new GlobalSearchListenerImpl();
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

		} else {

			TestLog.info(mainClassName
					+ "onPlannerResponse() PLANNER RESPONSE ERROR ");
			if (plannerRequest != null) {
				boolean isDestroyed = pPMHelper1
						.destroyPlannerRequest(plannerRequest);
				TestLog.info(mainClassName
						+ "onPlannerResponse() planner request destroyed "
						+ isDestroyed);
			}
		}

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
	// private class GlobalSearchListenerImpl implements GlobalSearchListener {
	/*
	 * private String curentClassName = "GlobalSearchListenerImpl "; private
	 * boolean retrieveStatus; private SearchResultItem gsResultsOne; private
	 * int sourceOfResults;
	 */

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
			}
		}

		if (gsResult.size() > 0) {
			gsResultsOne = (SearchResultItem) gsResult.elementAt(0);
			Content content = (Content) gsResultsOne.getContent();
			TestLog.info(mainClassName + " " + gsaClassName
					+ ":onGlobalSearchRetrieval (): Content Source: "
					+ content.getSource());
			DiskEvent event = (DiskEvent) content;
			EventLocator eventLocator = event.getEventLocator();

			if (updateRequestDone) {
				try {
					if (event.getEventDiskStoreType() == DiskStoreType.RESIDENT) {

						lockOptionSet = true;
					}
				} catch (BookingException e1) {
					TestLog.info(mainClassName + " " + gsaClassName
							+ ":onGlobalSearchRetrieval ():BookingException: "
							+ e1.getMessageId());
				}

			}

			if (updateRequestDone) {
				try {

					reqTable.clear();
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
						TestLog.info(mainClassName
								+ " "
								+ gsaClassName
								+ " onGlobalSearchRetrieval() : event locator is null ");
					}

				} catch (Exception e) {
					TestLog.info(mainClassName + " " + gsaClassName
							+ " onGlobalSearchRetrieval() : Exception ");
					PPMHelper1.PrintException(e, mainClassName + " :"
							+ gsaClassName);

				}
			} else {

				try {

					reqTable.clear();
					if (eventLocator != null) {
						// set the Locator
						reqTable.put(new Integer(
								PlannerRequestParamType.LOCATOR), eventLocator);
						// set the target type
						reqTable.put(new Integer(
								PlannerRequestParamType.TARGET_TYPE),
								new Integer(PlannerParam.TargetType.LOCAL_PVR));

						// set the booking type
						reqTable.put(new Integer(
								PlannerRequestParamType.LOCK_OPTION),
								new Boolean(true));

						// get planner request info from helper class
						plannerRequestInfo = pPMHelper1.getPlannerRequestInfo(
								PlannerRequestType.UPDATE, reqTable);

						// get planner request from helper class
						plannerRequest = pPMHelper1.getPlannerRequestInstance(
								this, plannerRequestInfo);
						plannerRequest.send();
						stall(PPMContantFields.WAIT_TIME_FOR_EVENT_BOOK);

					} else {
						TestLog.info(mainClassName
								+ " "
								+ gsaClassName
								+ " onGlobalSearchRetrieval() : event locator is null ");
					}

				} catch (Exception e) {
					TestLog.info(mainClassName + " " + gsaClassName
							+ " onGlobalSearchRetrieval() : Exception ");
					PPMHelper1.PrintException(e, mainClassName + " :"
							+ gsaClassName);

				}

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

	public void onPlannerEvent(PlannerEvent plannerEvent) {
		TestLog.info(mainClassName + "onPlannerEvent() Entry ");

	}

}
