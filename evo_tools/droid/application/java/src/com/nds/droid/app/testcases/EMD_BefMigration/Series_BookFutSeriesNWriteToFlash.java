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
 * 	 Project Name   	:	 EMD         
 * 	 Task/Module Name 	:	 Series(migration)
 * 	 File Name			:	 Series_BookFutSeriesNWriteToFlash.java            
 * 	 Author				:	 Basawaraj                  
 * 	 Date				:	 Jan 12, 2016           
 *****************************************************************************/
package com.nds.droid.app.testcases.EMD_BefMigration;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.content.Content;
import com.nds.core.content.ContentOriginType;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.app.helper.Constants;
import com.nds.droid.app.helper.RecordHelper;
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
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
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
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventFilter;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.GridSIData;
import com.nds.epg.si.event.GridSIQueryResponse;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceFilter;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;

/**
 * Title: Test case to Book series for record, list series booked for record events from planner,
 * 			and write first 2 series events name from planner db to flash.		
 * 
 * Note: This test case is for EMD_off to EMD_on migration use case
 * 	- This test to be run with EMD_OFF build tree
 *  - after running this test, run Series_ListFutSeriesNValiAgnstFlashData.java test 
 *  	with EMD_ON build tree from EMD_AftMigration suite
 */

public class Series_BookFutSeriesNWriteToFlash extends TestCase implements SIQueryListener, GlobalSearchListener, XTVEventListener {

	private String TN = "Series_BookFutSeriesNWriteToFlash, ";
	
	private int SERIES_SERVICE_NUMBER = 400;
	private int NUM_SERIES_EVENTS_FOR_VALIDATION = 2;
	private SIManager siManager = null;
	private ServiceFilter serviceFilter = null;
	private ServiceListFactory serviceListFactory = null;
	private CompositeServiceFilter compositeServiceFilter = null;
	private SIQueryFilter siQueryFilter = null;
	private EventFilter eventFilter = null;
	private EPGServiceList epgServiceList = null;
	private SIQueryRequest siQueryRequest = null;
	
	// global search fields
	private ContentOriginFilter[] originFilters = null;
	private GlobalSearchFilter gsFilter;
	private SortCriteria sortCriteria;
	private GlobalSearchManager gsManger;
	private GlobalSearchProvider gsProvider;
	private GlobalSearchResultList gsResultList;
	private DVRFilter[] dvrFilterArray = null;

	private int gDvbServiceIndex;
	private EventList gEventList = null;	

	private XTVManager xtvManager;		

	// validation fields
	private boolean isDvbServiceAvailable;
	private String gDvbServiceName = null;
	private String gEventToBeBookedForRec = null;
	private boolean isEventsAvailableForBooking;	
	private boolean isEventBooked;
	private Event bookedRecEvent[] = new Event[NUM_SERIES_EVENTS_FOR_VALIDATION + 1];
	private int gPlannerEventCount;
	private String gPlannerEvents[] = new String[NUM_SERIES_EVENTS_FOR_VALIDATION];	
	private int gBookedEventCount = 0;
	private boolean gFlashWrite = false;
	private int plannerEvtCount;
	private boolean isBookingNPlannerEvtNameMatch;
	

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = false;
		log("init, start");
		
		log("init, registering for registerXTVListener");

		try {
			xtvManager = XTVManager.getInstance();	
			
			xtvManager.registerXTVListener(XTVManager.XTV_NOTIFY_ALL_MASK, this);

		} catch (InvalidParameterException e) {
			log("init, InvalidParameterException occured !!!!! " + e.getMessageId());
			e.printStackTrace();
		}
		
		/*
		// delete all booked for record
		log("init, deleteAllRecords() called");
		deleteAllRecords();
		*/
		
		// get DVB service, get index of dvb service from epg service list
		log("init, getDvbService() called");
		getDvbService();
		
		if(isDvbServiceAvailable == true){	
			// get future events
			log("init, sendSiQueryForFutureEvents() called");
			sendSiQueryForFutureEvents(gDvbServiceIndex);
			
			if(gEventList != null){
				if(gEventList.size() > 0){
					isEventsAvailableForBooking = true;
					status = true;
					
					// book future events for record
					log("init, bookForRecord() called");
					bookForRecord();
				}else{
					log("init, gEventList.size is ZERO or less than required !!!!! = " + gEventList.size());
				}
			}else{
				log("init, gEventList is NULL !!!!!");
			}			
		}else{
			log("init, DVB sercie not found !!!!!");
		}		
		
		stall(90 * 1000);
		log("init, end, status = " + status);
		return status;
	}

	public void execute() {
		log("execute, start");
		
		if((isEventsAvailableForBooking == true) &&
				(isEventBooked == true))
		{
			// list booking from planner 
			log("execute, performSearchToListBookedSeries() called");
			performSearchToListBookedSeries();
			
			stall(20 * 1000);
		}else{
			log("execute, event not available for booking !!!!!");
		}
		
		log("execute, end");
	}

	public void unInit() {
		log("unInit, start");
		
		cleanup();
		validation();		
		
		log("unInit, end");
	}
	
	private boolean validateEvtName(){
		log("validateEvtName, start");
		boolean status = true;
		
		log("validateEvtName, bookedRecEvent[1] = " + bookedRecEvent[1].getEventName() + ", gPlannerEvents[0] = " + gPlannerEvents[0]);
		if(bookedRecEvent[1].getEventName().equals(gPlannerEvents[0])){
			log("validateEvtName, 1st event name matched");
		}else{
			log("validateEvtName, 1st event name miss matched !!!!!");
			status = false;
		}
		
		log("validateEvtName, bookedRecEvent[2] = " + bookedRecEvent[2].getEventName() + ", gPlannerEvents[1] = " + gPlannerEvents[1]);
		if(bookedRecEvent[2].getEventName().equals(gPlannerEvents[1])){
			log("validateEvtName, 2nd event name matched");
		}else{
			log("validateEvtName, 2nd event name miss matched !!!!!");
			status = false;
		}
		
		/*
		log("validateEvtName, bookedRecEvent[3] = " + bookedRecEvent[3].getEventName() + ", gPlannerEvents[2] = " + gPlannerEvents[2]);
		if(bookedRecEvent[3].getEventName().equals(gPlannerEvents[2])){
			log("validateEvtName, 3rd event name matched");
		}else{
			log("validateEvtName, 3rd event name miss matched !!!!!");
			status = false;
		}
		*/

		if(status == true){
			isBookingNPlannerEvtNameMatch = true;
		}

		log("validateEvtName, end status = " + status);
		
		return status;
	}
	private void validation(){
		log("validation, start");
		
		
		log("validation, isDvbServiceAvailable = " + isDvbServiceAvailable);
		if(gDvbServiceName != null){
			log("validation, gDvbServiceName = " + gDvbServiceName);
		}else{
			log("validation, gDvbServiceName is NULL");
		}
		log("validation, isEventsAvailableForBooking = " + isEventsAvailableForBooking);
		
		log("validation, validateEvtName called");
		validateEvtName();
		
		log("validation, isBookingNPlannerEvtNameMatch = " + isBookingNPlannerEvtNameMatch);
		log("validation, gFlashWrite = " + gFlashWrite);
		

		if((isDvbServiceAvailable == true) &&
			(isEventsAvailableForBooking == true) &&			
			(isBookingNPlannerEvtNameMatch == true) &&
			(gFlashWrite == true))
		{
			setResult(PASS);
			log("validation, test case PASS");
		}else{
			setResult(FAIL);
			log("validation, test case FAIL");
		}
		
		log("validation, end");
	}
	
	private void cleanupSearch(){
		log("cleanupSearch, start");

		if (gsProvider != null) {
			try {
				log("cleanupSearch, gsProvider.dispose() called");
				gsProvider.dispose();

			} catch (GlobalSearchException e) {
				log("cleanupSearch, !!!!! GlobalSearchException occured = "
						+ e.getMessageId());
			}
		}

		gsFilter = null;
		sortCriteria = null;
		gsManger = null;	
		gsResultList = null;
		originFilters = null;
		dvrFilterArray = null;

		System.gc();

		log("cleanupSearch, end");
	}

	private void cleanup(){
		log("cleanup, start");

		
		log("cleanup, deRegisterSIQueryListener() called");
		siManager.deRegisterSIQueryListener(this);		

		if(epgServiceList != null){
			log("cleanup, epgServiceList.destroy() called");
			epgServiceList.destroy();
		}
		
		try {
			log("cleanUp, deRegisterXTVListener called");
			xtvManager.deRegisterXTVListener(XTVManager.XTV_NOTIFY_ALL_MASK, this);
		
		} catch (InvalidParameterException e) {
			log("cleanUp, InvalidParameterException is occured !!!!!" + e.getMessageId());
			e.printStackTrace();
		}
		
		siManager = null;		
		serviceFilter = null;
		serviceListFactory = null;
		compositeServiceFilter = null;
		siQueryFilter = null;
		eventFilter = null;
		epgServiceList = null;
		siQueryRequest = null;		

		log("cleanup, end");
	}

	
	/**
	 * deleting all records
	 */
/*	
	private void deleteAllRecords() {
		log("deleteAllRecords, start");
		try {
			 new RecordHelper().deleteAllRecords();
		} catch (InvalidParameterException e) {
			log("deleteAllRecords, InvalidParameterException " + e.getMessageId());
			e.printStackTrace();
		} catch (BookingException e) {
			log("deleteAllRecords, BookingException " + e.getMessageId());
			e.printStackTrace();
		}
		log("deleteAllRecords, end");
	}
*/
	
	private void getDvbService(){
		log("getDvbService, start");
		
		int startChannelNumber = 1;
		int endChannelNumber = 1000;		

		siManager = SIManager.getInstance();
		siManager.registerSIQueryListener(this);
		eventFilter = DVBEventFilter.getDVBEventFilter();
		siQueryFilter = SIQueryFilter.getSIQueryFilter(SIQueryFilter.QUERY_TYPE_GRID);
		
		serviceFilter = EPGServiceListFilter.getEPGServiceListFilter();
		serviceListFactory = ServiceListFactory.getInstance();
		compositeServiceFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		
		try {
			log("getDvbService, setServiceFilterStartChannelNumber() called");
			serviceFilter.setServiceFilterStartChannelNumber(startChannelNumber);
			log("getDvbService, setServiceFilterEndChannelNumber() called");
			serviceFilter.setServiceFilterEndChannelNumber(endChannelNumber);
			compositeServiceFilter.add(serviceFilter);

			log("getDvbService, getEPGServiceList() called");
			epgServiceList = serviceListFactory
					.getEPGServiceList(compositeServiceFilter);
			log("getDvbService, epgServiceList size = " + epgServiceList.size());			
			
			// get one DVB service indexes from epgServiceList,
			// these indexes are later used to get future events 
			for(int serviceIndex = 0; serviceIndex < epgServiceList.size(); serviceIndex++){						
				//log("getDvbService, epgServiceList.get() called");
				DVBService service = (DVBService) epgServiceList.get(serviceIndex);
				
				log("getDvbService, service name[" + serviceIndex + "] = " + service.getServiceName() + ", service Num = " + service.getServiceChannelNumber() + ", DeliveryType = " + service.getAssociatedDeliveryType());					
			
				if((service.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_SATELLITE) &&
						(service.getServiceChannelNumber() == SERIES_SERVICE_NUMBER)){								
					gDvbServiceIndex = serviceIndex;
					isDvbServiceAvailable = true;
					gDvbServiceName = service.getServiceName();
					log("getDvbService, <<< DVB series service Found >>>, service name[" + serviceIndex + "] = " + service.getServiceName() + ", service Num = " + service.getServiceChannelNumber());
					
					break;
				}				
			}
			
		} catch (InvalidParameterException e) {
			log("getDvbService, InvalidParameterException is occured !!!!! "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {			
			log("getDvbService, ObjectNotCreatedException is occured !!!!! "
					+ e.getMessage());
			e.printStackTrace();
		} catch (InvalidServiceException e) {
			log("getDvbService, InvalidServiceException is occured !!!!!"
					+ e.getMessageId());
			e.printStackTrace();
		} catch (IndexOutOfBoundsException e) {
			log("getDvbService, IndexOutOfBoundsException is occured !!!!!"
					+ e.getMessage());
			e.printStackTrace();
		}
		
		log("getDvbService, end");
	}
	
	private void sendSiQueryForFutureEvents(int index) {
		log("sendSiQueryForFutureEvents, start, index = " + index);
		
		int windowStartIndex = 0;
		int windowEndIndex = 0;

		try {
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime() + (12 * 60 * 60)); // 12hrs from current time
			eventFilter.setEventFilterDuration(3 * 60 * 60 * 1000); // 3 hrs duration
			siQueryFilter.setGridEventFilter(eventFilter);

			windowStartIndex = index;
			windowEndIndex = index + 1;
			siQueryFilter.setGridServiceList(epgServiceList, windowStartIndex,
					windowEndIndex);

			siQueryRequest = SIQueryRequest
					.getSIQueryRequest(siQueryFilter);
			
			log("sendSiQueryForFutureEvents, sendSIQuery() called");
			SIQueryStatus siQueryStatus = siManager.sendSIQuery(siQueryRequest);

			log("sendSiQueryForFutureEvents, siQueryStatus status = " + siQueryStatus.status
					+ ", queryHandle handle = " + siQueryStatus.queryHandle);

			if (SIQueryStatus.OK == siQueryStatus.status) {
				getEventList(siQueryStatus);				
			} else if (SIQueryStatus.PENDING == siQueryStatus.status) {
				log("sendSiQueryForFutureEvents, asynchronous call");
				/**
				 * wait for 10 sec for asynchronous response
				 */
				stall(10 * 1000);				
			}

		} catch (InvalidParameterException e) {
			log("sendSiQueryForFutureEvents, InvalidParameterException is occured !!!!! = "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (DataNotAvailableException e) {
			log("sendSiQueryForFutureEvents, DataNotAvailableException is occured !!!!! = "
					+ e.getMessageId());
			e.printStackTrace();
		}

		log("sendSiQueryForFutureEvents, end");
	}

	private void getEventList(SIQueryStatus siQueryStatus) {
		
		log("getEventList, start");

		try {
			GridSIQueryResponse siQueryResponse = (GridSIQueryResponse) siManager
					.getSIQueryResponse(SIQueryFilter.QUERY_TYPE_GRID,
							siQueryStatus.queryHandle);
			GridSIData gridSiData = ((GridSIQueryResponse) siQueryResponse)
					.getGridData();
			Service[] service = gridSiData.getServiceArray();			
			
			gEventList = gridSiData.getServiceEventList(service[0]);
			
			log("getEventList, size of eventlist for service = "
						+ service[0].getServiceName() + ", is = "
						+ gEventList.size());

		} catch (SIQueryException e) {	
			log("getEventList, SIQueryException is occured !!!!!" + e.getMessageId());
			e.printStackTrace();
		} catch (DataNotAvailableException e) {			
			log("getEventList, DataNotAvailableException is occured !!!!!"
					+ e.getMessageId());
			e.printStackTrace();
		} catch (InvalidLocatorException e) {		
			log("getEventList, InvalidLocatorException is occured !!!!!"
					+ e.getMessageId());
			e.printStackTrace();
		}catch (InvalidServiceException e) {
			log("getEventList, InvalidServiceException is occured !!!!!" + e.getMessageId());
			e.printStackTrace();				
		}
		
		log("getEventList, end");
	}

	
	private void bookForRecord(){
		log("bookForRecord, start");		
		
		for(int i = 0; i < gEventList.size(); i++){
			try {
				Event event = (Event)gEventList.elementAt(i);
				if((event != null) &&
					(event.isSeriesEvent()))
				{					
					gEventToBeBookedForRec = event.getEventName();
					log("bookForRecord, booking event name[" + i + "] = " + event.getEventName() + ", isSeriesEvent = " + event.isSeriesEvent());
					
					RecordHelper recordHelper = new RecordHelper();
					recordHelper.addXTVBooking(event, BookingType.SERIES_RECORD);
					
					int bookingType = xtvManager.isEventBooked(event.getEventLocator());
					if (bookingType == BookingType.SERIES_RECORD) {						
						log("bookForRecord, event booked for SERIES_RECORD >>>>>>>>>>>>>");
					}
					
					break;
				}else{
					log("bookForRecord, booking event name is null or its not series event !!!!! for index i = " + i);
				}
				
			} catch (InvalidParameterException e) {
				log("bookForRecord, InvalidParameterException !!!!!" + e.getMessageId());
			} catch (BookingException e) {
				log("bookForRecord, BookingException !!!!!" + e.getMessageId());
			} catch (ConflictException e) {
				log("bookForRecord, ConflictException !!!!!" + e.getMessageId());
			}
		}
		
		log("bookForRecord, end");
	}


	public void notifySIQueryResponseAvailable(SIQueryStatus siQueryStatus) {
		log("notifySIQueryResponseAvailable, start, status = "
				+ siQueryStatus.status + ", handle = "
				+ siQueryStatus.queryHandle);
		getEventList(siQueryStatus);
		
		log("notifySIQueryResponseAvailable, end");		
	}

	
	private void performSearchToListBookedSeries(){
		log("performSearchToListBookedSeries, start");

		// set origin filters
		originFilters = new ContentOriginFilter[1];
		setOriginFilterToListBookedSeries(originFilters);

		// set dvr filters
		dvrFilterArray = new DVRFilter[1];
		setDvrFilterToListBookedSeries(dvrFilterArray);
		
		// set global search filters
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setGsFilterToListBookedSeries(gsFilter, originFilters, dvrFilterArray);

		// set sort filters
		sortCriteria = new SortCriteria();
		setSortCriteria(sortCriteria);

		// perform search for listing booked reminders
		performSearch(gsFilter, sortCriteria);

		log("performSearchToListBookedSeries, end");
	}
	
	private void setOriginFilterToListBookedSeries(ContentOriginFilter[] originFilters) {
		log("setOriginFilterToListBookedSeries, start");

		int[] origins = new int[1];

		// set origin filters to list booked reminders
		originFilters[0] = ContentOriginFilter
				.getContentOriginFilter(SourceType.RECORDED);
		origins[0] = ContentOriginType.LOCAL;
		originFilters[0].setOrigin(origins);

		log("setOriginFilterToListBookedSeries, end");
	}

	private void setDvrFilterToListBookedSeries(DVRFilter[] dvrFilterArray){
		log("setDvrFilterToListBookedSeries, start");

		dvrFilterArray[0] = DVRFilter.getDVRFilter();
		dvrFilterArray[0]
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_SERIES);
		dvrFilterArray[0]
				.setEventStatus(ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_RECORDING_MASK);

		log("setDvrFilterToListBookedSeries, end");
	}
	
	private void setGsFilterToListBookedSeries(GlobalSearchFilter gsFilter,
			ContentOriginFilter[] originFilters, DVRFilter[] dvrFilters) {
		log("setGsFilterToListBookedSeries, start");

		// set search filters
		gsFilter.setContentOriginFilters(originFilters);
		gsFilter.setDVRFilters(dvrFilters);
		gsFilter.setSource(SourceType.ALL);
		gsFilter.setSearchLanguage("eng");
		gsFilter.setTimeLimit(Constants.WAIT_TIME_3_SEC);

		log("setGsFilterToListBookedSeries, end");
	}

	private void setSortCriteria(SortCriteria sortCriteria) {
		log("setSortCriteria, start");

		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);

		log("setSortCriteria, end");
	}

	private void performSearch(GlobalSearchFilter gsFilter,
			SortCriteria sortCriteria) {
		log("performSearch, start");

		try {
			gsManger = GlobalSearchManager.getInstance();
			gsProvider = gsManger.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);

			log("performSearch, startSearch called >>>>>>>>>>>>>>>>>>>>>>>>>>>");
			gsProvider.startSearch();

		} catch (GlobalSearchException e) {
			log("performSearch, !!!!! GlobalSearchException on startSearch = "
					+ e.getMessageId() + "e.getMessage = " + e.getMessage());
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			log("performSearch, !!!!! IllegalArgumentException on getGlobalSearchProvider = "
					+ e.getMessage());
			e.printStackTrace();
		}

		log("performSearch, end");
	}



	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		log("onGlobalSearchStart, start status = " + status);

		if(status == SearchStatus.INITIATED) {
			log("onGlobalSearchStart, Search INITIATED");
		}

		if(status == SearchStatus.IN_PROGRESS) {
			log("onGlobalSearchStart, Search IN_PROGRESS");
		}
		
		if (status == SearchStatus.COMPLETED) {			
			log("onGlobalSearchStart, Search COMPLETED <<<<<<<<<<<<<<<<<<<<<<<<<<");

			try {
				int totalResultCount = 0;
				totalResultCount = globalSearchProvider.getResultCount();
				log("onGlobalSearchStart, globalSearchProvider, totalResultCount = "
								+ totalResultCount);

				if (totalResultCount > 0) {
					RetrievalConfig retrievalConfig = new RetrievalConfig();
					retrievalConfig.setSize(totalResultCount);
					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

					globalSearchProvider.retrievePage(retrievalConfig);					
				} else {
					log("onGlobalSearchStart, cleanupSearch() on called ZERO result count = " + totalResultCount);
					cleanupSearch();					
				}
			} catch (GlobalSearchException e) {
				log("onGlobalSearchStart, GlobalSearchException !!!!!, while getResultCount/retrievePage: "
								+ e.getMessageId() + " message "
								+ e.getMessage());
				e.printStackTrace();
			} catch (IllegalArgumentException e) {
				log("onGlobalSearchStart, IllegalArgumentException !!!!!, while retrievePage "
								+ e.getMessage());
			}
		}
		log("onGlobalSearchStart, end");
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		SearchResultItem gsResult;
		
		log("onGlobalSearchRetrieval, start, status = " + status);
		try {
			gsResultList = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			log("onGlobalSearchRetrieval, GlobalSearchException !!!!! while getSearchResultList = "
							+ e.getMessageId());
		}
		
		log("onGlobalSearchRetrieval, gsResultList.size = "
				+ gsResultList.size());
		gPlannerEventCount = gsResultList.size();
		if ((gsResultList != null) && (gsResultList.size() > 0)) {			

			for (int i = 0; i < gsResultList.size(); i++) {
				gsResult = (SearchResultItem) gsResultList.elementAt(i);

				if (gsResult != null) {

					Content content = gsResult.getContent();
					if (content != null) {
						log("onGlobalSearchRetrieval, content.getSource = "
								+ content.getSource());

						switch (content.getSource()) {
						
							case ContentSourceType.TYPE_RECORDED:
								XTVEvent event = (XTVEvent) content;
								log("onGlobalSearchRetrieval, Booked XTV event name[" + i + "] = "
										+ event.getName());
								if(plannerEvtCount < NUM_SERIES_EVENTS_FOR_VALIDATION){
									gPlannerEvents[plannerEvtCount] = event.getName();
									log("onGlobalSearchRetrieval, gPlannerEvents[" + plannerEvtCount + "] = "
											+ gPlannerEvents[plannerEvtCount]);
									plannerEvtCount++;
								}

								break;
			
							default:
								log("onGlobalSearchRetrieval, "
										+ "Invalid ContentSourceType !!!!!");
								break;
						}
					}else{
						log("onGlobalSearchRetrieval, content is null");
					}
				} else {
					log("onGlobalSearchRetrieval, gsResult is null");
				}			
			}
			
			/*
			// delete series booking
			log("onGlobalSearchRetrieval, deleteAllRecords() called");
			deleteAllRecords();
			*/
			
			// write reminders event list to flash
			if(plannerEvtCount == NUM_SERIES_EVENTS_FOR_VALIDATION){
				log("onGlobalSearchRetrieval, writeToFlash() called");
				writeToFlash();
				
				/*
				if(gFlashWrite == true){
					log("onGlobalSearchRetrieval, readFromFlash() called");
					readFromFlash();
				}
				*/
				
			}else{
				log("onGlobalSearchRetrieval, writeToFlash() not called !!!!!");
			}
			
			// stop & destroy search
			log("onGlobalSearchRetrieval, cleanupSearch() called after result retrieval");
			cleanupSearch();			
		}else{
			log("onGlobalSearchRetrieval, !!!!! gsResultList is NULL OR gsResultList.size not as expected");
		}
		
		log("onGlobalSearchRetrieval, end");
	}
	
	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		log("onGlobalSearchClose, start, status = " + status);

		if(status == SearchStatus.DISPOSE_SUCCESS) {
			log("onGlobalSearchClose, Search DISPOSE_SUCCESS");
		}

		log("onGlobalSearchClose, end");
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		log("onGlobalSearchError, start, status = " + status);		
		log("onGlobalSearchError, end");
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		log("onGlobalSearchExpand, start, status = " + status);
		log("onGlobalSearchExpand, end");
	}
	
	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {

		log("onGlobalSearchStop, start status = " + status);

		if(status == SearchStatus.STOP_SUCCESS) {
			log("onGlobalSearchStop, Search STOP_SUCCESS");
		}

		if(status == SearchStatus.STOP_FAILED) {
			log("onGlobalSearchStop, Search STOP_FAILED");
		}

		try {
			log("onGlobalSearchStop, gsProvider.dispose called");
			gsProvider.dispose();
		} catch (GlobalSearchException e) {
			log("onGlobalSearchStop, GlobalSearchException !!!!! for gsProvider.dispose = "
					+ e.getMessage());
			e.printStackTrace();
		}

		gsProvider = null;
		log("onGlobalSearchStop, end");
	}
	
	/**
	 * get event from event locator.
	 * @param eventLocator
	 * @return
	 */
	private Event getEventFromEventLocator(EventLocator eventLocator) {
		log("getEventFromEventLocator, start");
		Event xtvEvent = null;
		try {
			xtvEvent = xtvManager.getXTVEvent((XTVEventLocator) eventLocator);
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
	
	
	/**
	 * notification of XTV Events
	 */
	public void xtvEventNotification(EventLocator eventLocator, int type, int eventPropertyType) {
			log("xtvEventNotification, callback received " + " type = " + type + " eventPropertyType = " + eventPropertyType);

		if ((type == XTVEventNotificationType.BOOKED) && 
				(eventPropertyType == BookingType.SERIES_RECORD)) {
			Event xtvEvent = getEventFromEventLocator(eventLocator);
			log("xtvEventNotification, XTVEvent = " + xtvEvent.getEventName() + ", isSeriesEvent = " + xtvEvent.isSeriesEvent());
			isEventBooked = true;
			
			if ((xtvEvent != null) && 
					(xtvEvent.isSeriesEvent() == true) &&
					(gBookedEventCount < (NUM_SERIES_EVENTS_FOR_VALIDATION + 1))) 
			{
				bookedRecEvent[gBookedEventCount] = xtvEvent;
				log("xtvEventNotification, bookedRecEvent[" + gBookedEventCount + "] = " + bookedRecEvent[gBookedEventCount].getEventName());
				gBookedEventCount++;
			}
		}
		
		if (type == XTVEventNotificationType.UPDATED) {
			log("xtvEventNotification, XTVEventNotificationType.UPDATED");
		}
		
		if ((type == XTVEventNotificationType.CANCELED) && 
				(eventPropertyType == BookingType.SERIES_RECORD)) {
			log("xtvEventNotification, XTVEventNotificationType.CANCELED");	
		}
	}

	private void writeToFlash(){
		log("writeToFlash, start");
				
		FFSManager ffsManager = FFSManager.getInstance();
		String fileName = "DroidSeriesBookList.bin";
		int fileSize = 1024;		
		
		try {
			// open/create file in read and write mode
			log("writeToFlash, ffsManager.getFile() called");
			FFSFile ffsFile = ffsManager.getFile(fileName, ffsManager.FILE_MODE_READ_WRITE, fileSize);
			if(ffsFile != null){
				// write to flash
				log("writeToFlash, Booked Record events to be written to flash are:");
				
				log("writeToFlash, ffsFile.write() called");
				
				log("writeToFlash, gPlannerEvents[0] = " + gPlannerEvents[0]);
				ffsFile.write(gPlannerEvents[0].getBytes(), gPlannerEvents[0].length(), 0);
				
				log("writeToFlash, gPlannerEvents[1] = " + gPlannerEvents[1]);
				ffsFile.write(gPlannerEvents[1].getBytes(), gPlannerEvents[1].length(), gPlannerEvents[0].length());
				
				/*
				log("writeToFlash, gPlannerEvents[2] = " + gPlannerEvents[2]);
				ffsFile.write(gPlannerEvents[2].getBytes(), gPlannerEvents[2].length(), (gPlannerEvents[0].length() + gPlannerEvents[1].length()));
				*/
				
				gFlashWrite = true;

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
		String fileName = "DroidSeriesBookList.bin";
		int fileSize = 0; // fileSize is ZERO as mode is read only		
		
		try {
			// open/create file in read mode
			log("readFromFlash, ffsManager.getFile() called");
			FFSFile ffsFile = ffsManager.getFile(fileName, ffsManager.FILE_MODE_READ, fileSize);
			if(ffsFile != null){
				// read from flash
				byte eventName1[] = new byte[gPlannerEvents[0].length()];
				byte eventName2[] = new byte[gPlannerEvents[1].length()];
				byte eventName3[] = new byte[gPlannerEvents[2].length()];
				
				log("readFromFlash, ffsFile.read() called");
				ffsFile.read(eventName1, gPlannerEvents[0].length(), 0);
				ffsFile.read(eventName2, gPlannerEvents[1].length(), gPlannerEvents[0].length());
				ffsFile.read(eventName3, gPlannerEvents[2].length(), (gPlannerEvents[0].length() + gPlannerEvents[1].length()));
			
				String locEventName1 = null;
				String locEventName2 = null;
				String locEventName3 = null;
				
				locEventName1 = new String(eventName1);
				locEventName2 = new String(eventName2);
				locEventName3 = new String(eventName3);
				
				log("readFromFlash, read, locEventName1 = " + locEventName1);
				log("readFromFlash, read, locEventName2 = " + locEventName2);
				log("readFromFlash, read, locEventName3 = " + locEventName3);
				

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
	
	private void log(String msg) {
		//System.out.println(TN + msg);
		TestLog.debug(TN + msg);
	}



}
