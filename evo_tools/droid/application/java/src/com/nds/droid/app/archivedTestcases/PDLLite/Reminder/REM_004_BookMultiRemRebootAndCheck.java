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
 * 	 Project Name   	:	 PDLLite         
 * 	 Task/Module Name 	:	 Reminder
 * 	 File Name			:	 REM_004_BookMultiRemRebootAndCheck.java            
 * 	 Author				:	 Basawaraj B                  
 * 	 Date				:	 March 13, 2015           
 *****************************************************************************/
package com.nds.droid.app.testcases.PDLLite.Reminder;

import java.util.Hashtable;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.content.Content;
import com.nds.core.content.ContentOriginType;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.app.testcases.PDLLite.PDLLiteConstantFields;
import com.nds.droid.app.testcases.PDLLite.PDLLiteHelper;
import com.nds.droid.app.testcases.PDLLite.PDLLiteSuite;
import com.nds.droid.framework.testapp.TestCaseEx;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.ContentOriginFilter;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.ppm.PlannerEvent;
import com.nds.epg.ppm.PlannerEventListener;
import com.nds.epg.ppm.PlannerException;
import com.nds.epg.ppm.PlannerManager;
import com.nds.epg.ppm.PlannerParam;
import com.nds.epg.ppm.PlannerRequest;
import com.nds.epg.ppm.PlannerRequestInfo;
import com.nds.epg.ppm.PlannerRequestListener;
import com.nds.epg.ppm.PlannerRequestParamType;
import com.nds.epg.ppm.PlannerRequestStatus;
import com.nds.epg.ppm.PlannerRequestType;
import com.nds.epg.ppm.PlannerResponseEvent;
import com.nds.epg.ppm.PlannerParam.BookingStrategy;
import com.nds.epg.ppm.PlannerParam.BookingType;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.SIQueryException;
import com.nds.epg.si.SIQueryFilter;
import com.nds.epg.si.SIQueryListener;
import com.nds.epg.si.SIQueryRequest;
import com.nds.epg.si.SIQueryStatus;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventFilter;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.GridSIData;
import com.nds.epg.si.event.GridSIQueryResponse;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceFilter;

/*
 * Title: Book multiple future events to reminder, check for booking, Reboot and again check for booking.
 * Steps: 
 * 1) Get future events(around 4 events) from a service
 * 2) Book them for reminder
 * 3) perform global search with reminder filter to check booked events
 * 4) Reboot the box
 * 5) after reboot perform global search with reminder filter to check booked events
 * 
 * validation:
 * 1) booking should be success
 * 2) global search result should be booked events before reboot
 * 3) global search result should be booked events after reboot
 */
public class REM_004_BookMultiRemRebootAndCheck
		extends TestCaseEx implements SIQueryListener, PlannerEventListener, PlannerRequestListener, GlobalSearchListener {

	private String TN = "REM_004_BookMultiRemRebootAndCheck, ";
        private int MAX_EVENT_TO_BOOK_FOR_REM = 4;

	private SIManager siManager = null;
	private EventList eventList = null;
	private ServiceFilter serviceFilter = null;
	private ServiceListFactory serviceListFactory = null;
	private CompositeServiceFilter compositeServiceFilter = null;
	private SIQueryFilter siQueryFilter = null;
	private EventFilter eventFilter = null;
	private EPGServiceList epgServiceList = null;
	private SIQueryRequest siQueryRequest = null;
	
	private PlannerManager plannerManager;
	private PDLLiteHelper pDLLiteHelper;
	private Hashtable reqTable;
	private PlannerRequest plannerRequest;
	private PlannerRequestInfo plannerRequestInfo;	

	private SearchResultItem gsResults;
	private GlobalSearchFilter gsFilter;
	private SortCriteria sortCriteria;
	private GlobalSearchManager gsManager;
	private GlobalSearchProvider gsProvider;
	private GlobalSearchResultList gsResultList;
	
	private int eventListIndex = MAX_EVENT_TO_BOOK_FOR_REM;
	private boolean bookingSucess;
	private boolean searchCompleteSuccess;
	private boolean nonZeroResultCountSuccess;
	private boolean retrievePageSuccess;
	private int numEventsBooked = 0;
	private int gsResultCount = 0;	
	private boolean resultCountMatchSuccess;
        private String[] eventsToBeBooked = new String[MAX_EVENT_TO_BOOK_FOR_REM];
	private String[] gsResultEvents;
        private boolean cleanupBeforeRebootFlag = true;

	/*
	 * Get future events from a service
	 */
	public boolean init(String sequenceId, TestCaseParam param) {
	
		TestLog.info(TN + "init, start");
			
		siManager = SIManager.getInstance();
		siManager.registerSIQueryListener(this);
		eventFilter = DVBEventFilter.getDVBEventFilter();
		serviceFilter = EPGServiceListFilter.getEPGServiceListFilter();
		serviceListFactory = ServiceListFactory.getInstance();
		compositeServiceFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		siQueryFilter = SIQueryFilter
				.getSIQueryFilter(SIQueryFilter.QUERY_TYPE_GRID);
		
		setFilterAndGetEventData(PDLLiteSuite.normalChNum1);		
		
		stall(PDLLiteConstantFields.WAIT_TIME_30_SEC);
		
		TestLog.info(TN + "init, end");
		return true;
	}

	/*
	 * Book future events for reminder
	 */
	public void execute() {
		TestLog.info(TN + "execute start");		
		bookForReminder();
		TestLog.info(TN + "execute end");
	}

	/*
	 * perform the cleanup and validation
	 */
	public void unInit() {
		TestLog.info(TN + "unInit start");				
		validationAfterReboot();
                cleanUpAfterReboot();		
		TestLog.info(TN + "unInit end");
	}

	private void bookForReminder(){		
			TestLog.info(TN + "bookForReminder, start");			

			plannerManager = PlannerManager.getInstance();
			plannerManager.addPlannerEventListener(
					PlannerManager.PLANNER_EVENT_NOTIFY_ALL_MASK, this);
			pDLLiteHelper = new PDLLiteHelper();

			reqTable = new Hashtable();
			
			Event event = (Event)eventList.elementAt(eventListIndex);			
			TestLog.info(TN + "bookForReminder, book for reminder eventListIndex = " + eventListIndex + ", event name = " + event.getEventName());
			eventsToBeBooked[numEventsBooked] = event.getEventName();
			
			if (event.getEventLocator() != null) {
				// set the Locator
				reqTable.put(new Integer(PlannerRequestParamType.LOCATOR),
						event.getEventLocator());
				// set the Event info
				reqTable.put(new Integer(
						PlannerRequestParamType.DVB_EVENT_INFORMATION),
						(DVBEvent) event);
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

				plannerRequestInfo = plannerManager
						.createPlannerRequestInfo(PlannerRequestType.BOOK);
				TestLog.info(TN + "bookForReminder, created PlannerRequestInfo");

				plannerRequestInfo.setRequestParams(reqTable);

				try {
					plannerRequest = plannerManager
							.createPlannerRequest(plannerRequestInfo);
					TestLog.info(TN + "bookForReminder, created PlannerRequest");

					plannerRequest.registerPlannerRequestListener(this);

					TestLog.info(TN + "bookForReminder, plannerRequest.send called");
					plannerRequest.send();
					stall(PDLLiteConstantFields.WAIT_TIME_20_SEC);
				} catch (PlannerException e1) {
					TestLog
							.info(TN
									+ "bookForReminder, PlannerException for createPlannerRequest/plannerRequest.send: "
									+ e1.getMessage());
					e1.printStackTrace();
				}

			} else {
				TestLog.info(TN + "bookForReminder, event locator is null ");
			}			
			
			TestLog.info(TN + "bookForReminder, end");	
	}
	
	private void setFilterAndGetEventData(int chNumber) {
		TestLog.info(TN
				+ "setFilterAndGetPFData start, chNumber = " + chNumber);

		int currentTime = 0;
		byte windowStartIndex = 0;
		
		currentTime = EPGTime.getUTCCurrentTime();
		TestLog.info(TN + "setFilterAndGetEventData" + ", current Time in second = "
				+ currentTime);

		try {
			eventFilter.setEventFilterStartTime(currentTime);
			eventFilter.setEventFilterDuration(2 * 60 * 60 * 1000);

			siQueryFilter.setGridEventFilter(eventFilter);

			TestLog.info(TN + "setFilterAndGetEventData"
					+ ", service list factory is got");

			serviceFilter.setServiceFilterStartChannelNumber(chNumber);
			serviceFilter.setServiceFilterEndChannelNumber(chNumber);
			compositeServiceFilter.add(serviceFilter);	

			epgServiceList = serviceListFactory
					.getEPGServiceList(compositeServiceFilter);
			TestLog.info(TN + "setFilterAndGetEventData"
					+ ", EpgServiceList size = " + epgServiceList.size());

			siQueryFilter.setGridServiceList(epgServiceList, windowStartIndex,
					1);

			siQueryRequest = SIQueryRequest
					.getSIQueryRequest(siQueryFilter);
			TestLog.info(TN + "setFilterAndGetEventData"
					+ ", sendSIQuery called");

			SIQueryStatus siQueryStatus = siManager.sendSIQuery(siQueryRequest);

			TestLog.info(TN + "setFilterAndGetEventData" + "siQueryStatus status = " + siQueryStatus.status
					+ ", queryHandle handle = " + siQueryStatus.queryHandle);

			if (SIQueryStatus.OK == siQueryStatus.status) {
				getEvents(siQueryStatus);				
			} else if (SIQueryStatus.PENDING == siQueryStatus.status) {
				TestLog.info(TN + "setFilterAndGetEventData"
						+ ", Waiting for callback");

				stall(PDLLiteConstantFields.WAIT_TIME_30_SEC);
			}

		} catch (InvalidParameterException e) {
	
			TestLog.info(TN + "setFilterAndGetEventData"
					+ ", InvalidParameterException is occured !!!!!"
					+ e.getMessageId());
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {

			TestLog.info(TN
					+ "setFilterAndGetEventData"
					+ ", ObjectNotCreatedException is occured !!!!! message Id = "
					+ e.getExceptionID());
			e.printStackTrace();
		} catch (DataNotAvailableException e) {
	
			TestLog.info(TN
					+ "setFilterAndGetEventData"
					+ ", DataNotAvailableException is occured !!!!! message Id = "
					+ e.getMessageId());
			e.printStackTrace();
		}

		TestLog.info(TN + "setFilterAndGetEventData end");
	}

	private void getEvents(SIQueryStatus siQueryStatus) {
		
		TestLog.info(TN + "getEvents start");

		try {
			GridSIQueryResponse siQueryResponse = (GridSIQueryResponse) siManager
					.getSIQueryResponse(SIQueryFilter.QUERY_TYPE_GRID,
							siQueryStatus.queryHandle);
			GridSIData gridSiData = ((GridSIQueryResponse) siQueryResponse)
					.getGridData();
			Service[] service = gridSiData.getServiceArray();			
			
			eventList = gridSiData.getServiceEventList(service[0]);
			try {
				TestLog.info(TN + "getEvents" + "size of eventlist for service = "
						+ service[0].getServiceName() + ", is  = "
						+ eventList.size());
			} catch (InvalidServiceException e) {
				TestLog.info(TN + "getEvents" + ", InvalidServiceException is occured !!!!!" + e.getMessageId());
				e.printStackTrace();				
			}
		} catch (SIQueryException e) {
	
			TestLog.info(TN + "getEvents" + ", SIQueryException is occured !!!!!" + e.getMessageId());
			e.printStackTrace();
		} catch (DataNotAvailableException e) {
		
			TestLog.info(TN + "getEvents" + ", test cases failed because event is not found !!!!!");
			TestLog.info(TN + "getEvents" + ", DataNotAvailableException is occured !!!!!"
					+ e.getMessageId());
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
		
			TestLog.info(TN + "getEvents" + ", InvalidLocatorException is occured !!!!!"
					+ e.getMessageId());
			e.printStackTrace();
		}
		
		TestLog.info(TN + "getEvents end");
	}

	public void notifySIQueryResponseAvailable(SIQueryStatus siQueryStatus) {
		
		TestLog.info(TN
				+ "notifySIQueryResponseAvailable start, status = "
				+ siQueryStatus.status + ", handle = "
				+ siQueryStatus.queryHandle);
		getEvents(siQueryStatus);
		
		TestLog.info(TN + "notifySIQueryResponseAvailable, end");
	}

	
	public void onPlannerEvent(PlannerEvent plannerEvent) {
		TestLog.info(TN + "onPlannerEvent, start");
		TestLog.info(TN + "onPlannerEvent, end");		
	}


	public void onPlannerResponse(PlannerResponseEvent event) {
		TestLog.info(TN + "onPlannerResponse, start");

		TestLog.info(TN + "onPlannerResponse, getRequestStatus: "
				+ event.getRequestStatus());
		TestLog.info(TN + "onPlannerResponse, getRequestType: "
				+ event.getPlannerRequest().getRequestInfo().getRequestType());

		if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.BOOK) {			
			numEventsBooked++;
			TestLog.info(TN + "onPlannerResponse, Booking is success for eventListIndex = " + eventListIndex);
			TestLog.info(TN + "onPlannerResponse, numEventsBooked = " + numEventsBooked);

			 boolean isDestroyed = pDLLiteHelper.destroyPlannerRequest(event
					  .getPlannerRequest()); 
					 TestLog.info(TN +
					  "onPlannerResponse, is planner request destroyed: " +
					  isDestroyed);
					 
			if(numEventsBooked <= 3) {
				eventListIndex++;
				bookForReminder();
			}else{
				// this case will be entered only after all events are booked for reminder successfully
				bookingSucess = true;				

				TestLog.info(TN + "onPlannerResponse, performSearch called before reboot");
				
				// perform search once all the events are booked successfully
				performSearch();
			}		 
		} else if (event.getRequestStatus() == PlannerRequestStatus.SUCCESS
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.CANCEL_BOOKING) {
			TestLog.info(TN + "onPlannerResponse, cancle booking is success");
			
			boolean isDestroyed = pDLLiteHelper.destroyPlannerRequest(event
					.getPlannerRequest());
			TestLog.info(TN
					+ "onPlannerResponse, is planner request destroyed: "
					+ isDestroyed);

		} else if (event.getRequestStatus() == PlannerRequestStatus.FAILED
				&& event.getPlannerRequest().getRequestInfo().getRequestType() == PlannerRequestType.BOOK) {

			TestLog.info(TN + "onPlannerResponse, Booking Failed");

			boolean isDestroyed = pDLLiteHelper.destroyPlannerRequest(event
					.getPlannerRequest());
			TestLog.info(TN
					+ "onPlannerResponse, is planner request destroyed: "
					+ isDestroyed);
		} else {
			TestLog.info(TN + "onPlannerResponse, Booking is failed");
		}

		TestLog.info(TN + "onPlannerResponse, end");
	}

	private void performSearch() {
		TestLog.info(TN + "performSearch, start");
		try {
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();

			ContentOriginFilter[] originFilters = new ContentOriginFilter[1];
			int[] origins = new int[1];
			DVRFilter[] dvrFilterArray = new DVRFilter[1];

			originFilters[0] = ContentOriginFilter
					.getContentOriginFilter(SourceType.RECORDED);
			origins[0] = ContentOriginType.LOCAL;
			originFilters[0].setOrigin(origins);

			dvrFilterArray[0] = DVRFilter.getDVRFilter();
			dvrFilterArray[0]
					.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_REMINDER);
			dvrFilterArray[0]
					.setEventStatus(ContentFilterConstants.EVENT_STATUS_REMINDED_MASK
							| ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_REMINDER_MASK); 

			gsFilter.setContentOriginFilters(originFilters);
			gsFilter.setDVRFilters(dvrFilterArray);
			gsFilter
					.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL);
			gsFilter.setSource(SourceType.ALL);
			gsFilter.setSearchLanguage("eng");
			gsFilter.setTimeLimit(PDLLiteConstantFields.WAIT_TIME_3_SEC);
			gsFilter.setMaxResults(10);
			gsFilter.setThreshold(5);

			sortCriteria = new SortCriteria();
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
			sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);

			gsManager = GlobalSearchManager.getInstance();
			gsProvider = gsManager.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);

			TestLog.info(TN + "performSearch, startSearch called");
			gsProvider.startSearch();

			stall(PDLLiteConstantFields.WAIT_TIME_20_SEC);
		} catch (GlobalSearchException e) {
			TestLog
					.info(TN
							+ "performSearch, GlobalSearchException while starting search: "
							+ e.getMessage());
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			TestLog.info(TN + "performSearch, IllegalArgumentException: "
					+ e.getMessage());
			e.printStackTrace();
		}

		TestLog.info(TN + "performSearch, end");
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {

		TestLog.info(TN + "onGlobalSearchRetrieval start, status: " + status);
		try {
			gsResultList = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog
					.info(TN
							+ "onGlobalSearchRetrieval, GlobalSearchException while getSearchResultList : "
							+ e.getMessageId());
		}
		TestLog.info(TN + "onGlobalSearchRetrieval, gsResultList.size: "
				+ gsResultList.size());
		if ((gsResultList != null) && (gsResultList.size() > 0)) {
			retrievePageSuccess = true;
			gsResultEvents = new String[gsResultList.size()];

			for (int i = 0; i < gsResultList.size(); i++) {
				gsResults = (SearchResultItem) gsResultList.elementAt(i);

				printSearchResultAndCompare(gsResults, i);					
			}
			TestLog.info(TN + "onGlobalSearchRetrieval, cleanUp getting called");
			// before reboot cleanup
			if(cleanupBeforeRebootFlag == true){
				System.out.println(TN + "onGlobalSearchRetrieval, validationBeforeReboot called");
				TestLog.info(TN + "onGlobalSearchRetrieval, validationBeforeReboot called");
				validationBeforeReboot();

				System.out.println(TN + "onGlobalSearchRetrieval, cleanUpBeforeReboot called");
				TestLog.info(TN + "onGlobalSearchRetrieval, cleanUpBeforeReboot called");
				cleanUpBeforeReboot();
						
				System.out.println(TN + "onGlobalSearchRetrieval, stb is going to reboot");
				TestLog.info(TN + "onGlobalSearchRetrieval, stb is going to reboot");
				setReboot();		
			}else{
				// after reboot cleanup done here i,e in unInit method
				TestLog.info(TN + "onGlobalSearchRetrieval, else case of cleanupBeforeRebootFlag");
			}
		}
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(TN + "onGlobalSearchStart start status: " + status);

		if (status == SearchStatus.COMPLETED) {
			TestLog.info(TN + "onGlobalSearchStart: Search COMPLETED");
			searchCompleteSuccess = true;

			try {
				gsResultCount = globalSearchProvider.getResultCount();
				TestLog
						.info(TN
								+ "onGlobalSearchStart: globalSearchProvider, gsResuntCount: "
								+ gsResultCount);

				if (gsResultCount > 0) {
					nonZeroResultCountSuccess = true;

					RetrievalConfig retrievalConfig = new RetrievalConfig();
					retrievalConfig.setSize(gsResultCount);
					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

					globalSearchProvider.retrievePage(retrievalConfig);
					
				} else {
					TestLog
							.info(TN
									+ "onGlobalSearchStart: globalSearchProvider, ZERO result count = "
									+ gsResultCount);
					
				}
			} catch (GlobalSearchException e) {
				TestLog
						.info(TN
								+ "onGlobalSearchStart: GlobalSearchException : while getResultCount/retrievePage: "
								+ e.getMessageId() + " message "
								+ e.getMessage());
				e.printStackTrace();
			} catch (IllegalArgumentException e) {
				TestLog
						.info(TN
								+ "onGlobalSearchStart: IllegalArgumentException : while retrievePage "
								+ e.getMessage());
			}
		}
		TestLog.info(TN + "onGlobalSearchStart end");
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(TN + "onGlobalSearchClose, start status: " + status);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(TN + "onGlobalSearchError, start status: " + status);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(TN + "onGlobalSearchExpand, start status: " + status);
	}
	
	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.info(TN + "onGlobalSearchStop, start status: " + status);
	}

	private void printSearchResultAndCompare(SearchResultItem gsResult, int index) {

		TestLog.info(TN + "printSearchResultAndCompare, start");

		if (gsResult != null) {

			Content content = gsResult.getContent();
			if (content != null) {
				TestLog.info(TN + "printSearchResultAndCompare, content.getSource: "
						+ content.getSource());

				switch (content.getSource()) {

					case ContentSourceType.TYPE_RECORDED:
						Event event = (Event) content;
						TestLog.info(TN + "printSearchResultAndCompare, event name: "
								+ event.getEventName());
						TestLog.info(TN + "printSearchResultAndCompare, event starttime: "
								+ event.getEventStartTime());
						TestLog.info(TN + "printSearchResultAndCompare, event duration: "
								+ event.getEventDuration());
						gsResultEvents[index] = event.getEventName();
						
						break;
	
					default:
						TestLog.info(TN + "printSearchResultAndCompare, "
								+ "Invalid ContentSourceType");
						break;
				}
			}
		} else {
			TestLog.info(TN + "printSearchResultAndCompare, " + "gsResult is null");
		}
		TestLog.info(TN + "printSearchResultAndCompare, end");
	}
	
	private void cleanUpBeforeReboot(){
		TestLog.info(TN + "cleanUpBeforeReboot, start");
		
		siManager.deRegisterSIQueryListener(this);
		TestLog.info(TN + "cleanUpBeforeReboot, SIQuery Deregistered");

		if(epgServiceList != null){
			epgServiceList.destroy();
		}

		siManager = null;
		eventList = null;
		serviceFilter = null;
		serviceListFactory = null;
		compositeServiceFilter = null;
		siQueryFilter = null;
		eventFilter = null;
		epgServiceList = null;
		siQueryRequest = null;		
		plannerManager = null;
		pDLLiteHelper = null;
		reqTable = null;
		plannerRequest = null;
		plannerRequestInfo = null;
		
		try {
			gsProvider.dispose();
		} catch (GlobalSearchException e) {
			TestLog.info(TN
					+ "cleanUpBeforeReboot, GlobalSearchException for gsProvider.dispose: "
					+ e.getMessage());
			e.printStackTrace();
		}

		gsResults = null;
		gsFilter = null;
		sortCriteria = null;
		gsManager = null;
		gsProvider = null;
		gsResultList = null;

		System.gc();
		
		TestLog.info(TN + "cleanUpBeforeReboot, end");
	}
	
	private void validationBeforeReboot(){
		boolean resultNameMatchSuccess = false;
		int eventNameMatchCount = 0;

		TestLog.info(TN + "validationBeforeReboot start");
		
		TestLog.info(TN + "validationBeforeReboot, bookingSucess = "
				+ bookingSucess);
		TestLog.info(TN + "validationBeforeReboot, searchCompleteSuccess = "
				+ searchCompleteSuccess);
		TestLog.info(TN + "validationBeforeReboot, nonZeroResultCountSuccess = "
				+ nonZeroResultCountSuccess);
		TestLog
				.info(TN + "validationBeforeReboot, retrievePageSuccess = "
						+ retrievePageSuccess);
		
		// compare number of events booked against gsa search result
		TestLog
		.info(TN + "validationBeforeReboot, numEventsBooked = "
				+ numEventsBooked);
		TestLog
		.info(TN + "validationBeforeReboot, gsResultCount = "
				+ gsResultCount);
		if(numEventsBooked == gsResultCount){
			resultCountMatchSuccess = true;
		}

		// compare booked event names against gsa search results		
		for(byte i = 0; i < gsResultCount; i++)	{
			if(eventsToBeBooked[i] != null){
				TestLog
				.info(TN + "validationBeforeReboot, eventsToBeBooked[" + i + "] = " 
						+ eventsToBeBooked[i]);
			}else{
				TestLog
				.info(TN + "validationBeforeReboot, eventsToBeBooked[" + i + "] is null !!!!");
			}
			
			if(gsResultEvents[i] != null) {
				TestLog
				.info(TN + "validationBeforeReboot,   gsResultEvents[" + i + "] = " 
						+ gsResultEvents[i]);
			}else{
				TestLog
				.info(TN + "validationBeforeReboot,   gsResultEvents[" + i + "] is null !!!!!");
			}
			
			if(eventsToBeBooked[i] == gsResultEvents[i]){
				TestLog.info(TN + "validationBeforeReboot, booked and search event name match");
				eventNameMatchCount++;
			}else{
				TestLog.info(TN + "validationBeforeReboot, booked and search event name miss match !!!!!");
			}				
		}		
		TestLog.info(TN + "validationBeforeReboot, eventNameMatchCount = " + eventNameMatchCount);
		if(eventNameMatchCount == numEventsBooked){			
			resultNameMatchSuccess = true;
		}
		
		if (	(bookingSucess == true) && 
				(searchCompleteSuccess == true) && 
				(nonZeroResultCountSuccess == true) && 
				(retrievePageSuccess == true) && 
				(resultCountMatchSuccess == true) &&
				(resultNameMatchSuccess == true)) {
			TestLog.info(TN + "validationBeforeReboot, validation before reboot success");		
		} else {
			TestLog.info(TN + "validationBeforeReboot, validation before reboot fail");			
		}		

		TestLog.info(TN + "validationBeforeReboot end");	
	}

	private void cleanUpAfterReboot(){
		TestLog.info(TN + "cleanUpAfterReboot, start");
		
		try {
			gsProvider.dispose();
		} catch (GlobalSearchException e) {
			TestLog.info(TN
					+ "cleanUpAfterReboot, GlobalSearchException for gsProvider.dispose: "
					+ e.getMessage());
			e.printStackTrace();
		}

		gsResults = null;
		gsFilter = null;
		sortCriteria = null;
		gsManager = null;
		gsProvider = null;
		gsResultList = null;

		System.gc();
		
		TestLog.info(TN + "cleanUpAfterReboot, end");
	}

	private void validationAfterReboot(){
		TestLog.info(TN + "validationAfterReboot, start");
		
		TestLog.info(TN + "validationAfterReboot, searchCompleteSuccess = "
				+ searchCompleteSuccess);
		TestLog.info(TN + "validationAfterReboot, nonZeroResultCountSuccess = "
				+ nonZeroResultCountSuccess);
		TestLog
				.info(TN + "validationAfterReboot, retrievePageSuccess = "
						+ retrievePageSuccess);
		TestLog
		.info(TN + "validationAfterReboot, gsResultCount = "
				+ gsResultCount);
		
		if (	(searchCompleteSuccess == true) && 
				(nonZeroResultCountSuccess == true) && 
				(retrievePageSuccess == true) && 
				(gsResultCount > 0) && 
				(gsResultCount == MAX_EVENT_TO_BOOK_FOR_REM)) {
			TestLog.info(TN + "validationAfterReboot, validation after reboot, Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(TN + "validationAfterReboot, validation after reboot, Test case FAIL");
			setResult(FAIL);
		}

		TestLog.info(TN + "validationAfterReboot, end");	
	}
	
	public void resume(String sequenceId, TestCaseParam param) {
		TestLog.info(TN + "resume, start");		
		TestLog.info(TN + "resume, performSearch called after reboot");
		cleanupBeforeRebootFlag = false; // flag is set to false so that cleanup is done in unInit method
		performSearch();		

		stall(PDLLiteConstantFields.WAIT_TIME_20_SEC);
		TestLog.info(TN + "resume, end");
	}
	
}
