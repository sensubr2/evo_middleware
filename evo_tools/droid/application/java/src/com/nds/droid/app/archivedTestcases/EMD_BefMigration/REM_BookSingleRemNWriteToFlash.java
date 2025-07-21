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
 * 	 Task/Module Name 	:	 Reminders(migration)
 * 	 File Name			:	 REM_BookSingleRemNWriteToFlash.java            
 * 	 Author				:	 Basawaraj                  
 * 	 Date				:	 Jan 12, 2016           
 *****************************************************************************/
package com.nds.droid.app.testcases.EMD_BefMigration;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.content.Content;
import com.nds.core.content.ContentOriginType;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.app.helper.Constants;
import com.nds.droid.app.helper.ReminderOperartion;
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
import com.nds.epg.globalsearch.SearchFilter;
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
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceFilter;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.ReminderListener;
import com.nds.epg.xtvsi.ReminderNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.rcm.ConflictException;

/**
 * Title: Test case to Book future event for reminder, list reminder booked events from planner,
 * 			and write reminder event name from planner db to flash.		
 * 
 * Note: This test case is for EMD_off to EMD_on migration use case
 * 	- This test to be run with EMD_OFF build tree
 *  - after running this test, run REM_ListSingleRemNValiAgnstFlashData.java test 
 *  	with EMD_ON build tree from EMD_AftMigration suite
 */

public class REM_BookSingleRemNWriteToFlash extends TestCase implements SIQueryListener, GlobalSearchListener, XTVEventListener, ReminderListener {

	private String TN = "REM_BookSingleRemNWriteToFlash, ";
	
	private int MAX_EVENT_TO_BOOK_FOR_REM = 1;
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

	private String gDvbServiceName = null;
	private int gDvbServiceIndex;
	private EventList gEventList = null;	
	private String gEventToBeBookedForRem = null;
	private String[] gPlannerEvents;
	private boolean gFlashWrite = false;
	private int gBookedEventCount = 0;

	private XTVManager xtvManager;
	private boolean isEventBooked;
	private Event bookedRmdrEvent;	

	// validation fields
	private boolean isDvbServiceAvailable;
	private boolean isEventsAvailableForBooking;
	private int gPlannerEventCount;
	

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = false;
		log("init, start");
		
		log("init, registering for registerXTVListener & reminderEventListener");

		try {
			xtvManager = XTVManager.getInstance();	
			
			xtvManager.registerXTVListener(XTVManager.XTV_NOTIFY_ALL_MASK, this);
			xtvManager.registerReminderListener(this);
		} catch (InvalidParameterException e) {
			log("init, InvalidParameterException occured !!!!! " + e.getMessageId());
			e.printStackTrace();
		}
		
		// delete all reminders
		log("init, deleteBookedReminders() called");
		deleteBookedReminders();
		
		// get DVB service, get index of dvb service from epg service list
		log("init, getDvbService() called");
		getDvbService();
		
		if(isDvbServiceAvailable == true){	
			// get future events
			log("init, sendSiQueryForFutureEvents() called");
			sendSiQueryForFutureEvents(gDvbServiceIndex);
			
			if(gEventList != null){
				if(gEventList.size() >= MAX_EVENT_TO_BOOK_FOR_REM){
					isEventsAvailableForBooking = true;
					status = true;
				}else{
					log("init, gEventList.size is ZERO or less than required !!!!! = " + gEventList.size() + ", required events size = " + MAX_EVENT_TO_BOOK_FOR_REM);
				}
			}else{
				log("init, gEventList is NULL !!!!!");
			}			
		}else{
			log("init, DVB sercie not found !!!!!");
		}		
		
		stall(10 * 1000);
		log("init, end, status = " + status);
		return status;
	}

	public void execute() {
		log("execute, start");
		
		if(isEventsAvailableForBooking == true){
			// book future events for reminder
			log("execute, bookForReminder() called");
			bookForReminder();
			
			stall(40 * 1000);
		}else{
			log("execute, event not available for booking !!!!!");
		}
		
		log("execute, end");
	}

	public void unInit() {
		log("unInit, start");
		
		validation();
		cleanup();
		
		log("unInit, end");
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
		log("validation, gEventList.size = " + gEventList.size());
		log("validation, gEventToBeBookedForRem = " + gEventToBeBookedForRem);
		log("validation, bookedRmdrEvent = " + bookedRmdrEvent.getEventName());
		log("validation, isEventBooked = " + isEventBooked);
		log("validation, gBookedEventCount = " + gBookedEventCount);
		log("validation, gPlannerEventCount = " + gPlannerEventCount);		
		log("validation, gFlashWrite = " + gFlashWrite);
		

		if((isDvbServiceAvailable == true) &&
			(isEventsAvailableForBooking == true) &&
			(gEventToBeBookedForRem.equals(bookedRmdrEvent.getEventName())) &&
			(isEventBooked == true) &&
			(gBookedEventCount == gPlannerEventCount) &&
			(gFlashWrite == true)){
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
			
			log("cleanUp, deRegisterReminderListener called");
			xtvManager.deRegisterReminderListener(this);			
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

	private void deleteBookedReminders(){
		log("deleteBookedReminders, start");
		
		// delete all reminders
		try {
			log("deleteBookedReminders, ReminderOperartion.deleteAllReminders called");
			ReminderOperartion.deleteAllReminders();
		} catch (InvalidParameterException e) {
			log("deleteBookedReminders, InvalidParameterException is occured !!!!! "
					+ e.getMessage());
			e.printStackTrace();
		} catch (BookingException e) {
			log("deleteBookedReminders, BookingException is occured !!!!! "
					+ e.getMessage());
			e.printStackTrace();
		}		
		
		log("deleteBookedReminders, end");
	}
	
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
				Service service = (Service) epgServiceList.get(serviceIndex);
				
				log("getDvbService, service name[" + serviceIndex + "] = " + service.getServiceName() + ", DeliveryType = " + service.getAssociatedDeliveryType());					
			
				if(service.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_SATELLITE){								
					gDvbServiceIndex = serviceIndex;
					isDvbServiceAvailable = true;
					gDvbServiceName = service.getServiceName();
					log("getDvbService, <<< DVB service Found >>>, service name[" + serviceIndex + "] = " + service.getServiceName());
					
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
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime() + (10 * 60 * 60)); // 10hrs from current time
			eventFilter.setEventFilterDuration(24 * 60 * 60 * 1000); // 24 hrs duration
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

	
	private void bookForReminder(){
		log("bookForReminder, start");		
		
		for(int i = 0; i < MAX_EVENT_TO_BOOK_FOR_REM; i++){
			try {
				Event event = (Event)gEventList.elementAt(i);
				if(event != null){					
					gEventToBeBookedForRem = event.getEventName();
					log("bookForReminder, booking event name[" + i + "] = " + event.getEventName());
					ReminderOperartion.addXTVBooking(event, BookingType.REMIND);					
					
					int bookingType = xtvManager.isEventBooked(event.getEventLocator());
					if (bookingType == BookingType.REMIND) {						
						log("bookForReminder, event booked for REMIND >>>>>>>>>>>>>" + event.getEventName());
					}
				}else{
					log("bookForReminder, booking event name is null !!!!! for index i = " + i);
				}
				
			} catch (InvalidParameterException e) {
				log("bookForReminder, InvalidParameterException !!!!!" + e.getMessageId());
			} catch (BookingException e) {
				log("bookForReminder, BookingException !!!!!" + e.getMessageId());
			} catch (ConflictException e) {
				log("bookForReminder, ConflictException !!!!!" + e.getMessageId());
			}
		}
		
		log("bookForReminder, end");
	}



	public void notifySIQueryResponseAvailable(SIQueryStatus siQueryStatus) {
		log("notifySIQueryResponseAvailable, start, status = "
				+ siQueryStatus.status + ", handle = "
				+ siQueryStatus.queryHandle);
		getEventList(siQueryStatus);
		
		log("notifySIQueryResponseAvailable, end");		
	}

	
	private void performSearchToListBookedRem(){
		log("performSearchToListBookedRem, start");

		// set origin filters
		originFilters = new ContentOriginFilter[1];
		setOriginFilterToListBookedRem(originFilters);

		// set dvr filters
		dvrFilterArray = new DVRFilter[1];
		setDvrFilterToListBookedRem(dvrFilterArray);
		
		// set global search filters
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setGsFilterToListBookedRem(gsFilter, originFilters, dvrFilterArray);

		// set sort filters
		sortCriteria = new SortCriteria();
		setSortCriteria(sortCriteria);

		// perform search for listing booked reminders
		performSearch(gsFilter, sortCriteria);

		log("performSearchToListBookedRem, end");
	}
	
	private void setOriginFilterToListBookedRem(ContentOriginFilter[] originFilters) {
		log("setOriginFilterToListBookedRem, start");

		int[] origins = new int[1];

		// set origin filters to list booked reminders
		originFilters[0] = ContentOriginFilter
				.getContentOriginFilter(SourceType.RECORDED);
		origins[0] = ContentOriginType.LOCAL;
		originFilters[0].setOrigin(origins);

		log("setOriginFilterToListBookedRem, end");
	}

	private void setDvrFilterToListBookedRem(DVRFilter[] dvrFilterArray){
		log("setDvrFilterToListBookedRem, start");

		dvrFilterArray[0] = DVRFilter.getDVRFilter();
		dvrFilterArray[0]
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_REMINDER);
		dvrFilterArray[0]
				.setEventStatus(ContentFilterConstants.EVENT_STATUS_REMINDED_MASK
						| ContentFilterConstants.EVENT_STATUS_BOOKED_FOR_REMINDER_MASK);

		log("setDvrFilterToListBookedRem, end");
	}
	
	private void setGsFilterToListBookedRem(GlobalSearchFilter gsFilter,
			ContentOriginFilter[] originFilters, DVRFilter[] dvrFilters) {
		log("setGsFilterToListBookedRem, start");

		// set search filters
		gsFilter.setContentOriginFilters(originFilters);
		gsFilter.setDVRFilters(dvrFilters);
		gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL);
		gsFilter.setSource(SourceType.ALL);
		gsFilter.setSearchLanguage("eng");
		gsFilter.setTimeLimit(Constants.WAIT_TIME_3_SEC);
		//gsFilter.setMaxResults(MAX_RESULTS);
		//gsFilter.setThreshold(MAX_RESULTS);

		log("setGsFilterToListBookedRem, end");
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
		if ((gsResultList != null) && (gsResultList.size() == MAX_EVENT_TO_BOOK_FOR_REM)) {
			gPlannerEvents = new String[gsResultList.size()];

			for (int i = 0; i < gsResultList.size(); i++) {
				gsResult = (SearchResultItem) gsResultList.elementAt(i);

				if (gsResult != null) {

					Content content = gsResult.getContent();
					if (content != null) {
						//log("onGlobalSearchRetrieval, content.getSource = "
							//	+ content.getSource());

						switch (content.getSource()) {

							case ContentSourceType.TYPE_RECORDED:
								XTVEvent event = (XTVEvent) content;
								log("onGlobalSearchRetrieval, Booked XTV event name[" + i + "] = "
										+ event.getName());
								gPlannerEvents[i] = event.getName();
								
								// write reminders event list to flash
								log("onGlobalSearchRetrieval, writeToFlash() called");
								writeToFlash();

								/*
								// commented as its was added for testing purpose
								if(gFlashWrite == true){
									log("onGlobalSearchRetrieval, readFromFlash() called");
									readFromFlash();				
								}			
								*/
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
	 * Reminder Notification
	 */
	public void reminderNotification(EventLocator eventLocator, int notificationType) {
		log("reminderNotification, callback received, notificationType = " + notificationType);
		
		if(ReminderNotificationType.REMINDER == notificationType){
			log("reminderNotification, ReminderNotificationType.REMINDER");
		}

		if (ReminderNotificationType.TUNE == notificationType) {
			log("reminderNotification, ReminderNotificationType.TUNE");
		}

	}

	/**
	 * notification of XTV Events
	 */
	public void xtvEventNotification(EventLocator eventLocator, int type, int eventPropertyType) {
			log(" xtvEventNotification, callback received " + " type = " + type + " eventPropertyType = " + eventPropertyType);

		if ((type == XTVEventNotificationType.BOOKED) && 
				(eventPropertyType == BookingType.REMIND)) {
			Event xtvEvent = getEventFromEventLocator(eventLocator);
			log("xtvEventNotification, XTVEvent = " + xtvEvent.getEventName());
			log("xtvEventNotification, gEventToBeBookedForRem = " + gEventToBeBookedForRem);
			
			if (xtvEvent != null && gEventToBeBookedForRem.equals(xtvEvent.getEventName())) {				
				log("xtvEventNotification, XTVEventNotificationType.BOOKED >>>>>>>>>>>>>>>");
				bookedRmdrEvent = xtvEvent;
				isEventBooked = true;
				gBookedEventCount++;
				log("xtvEventNotification, performSearchToListBookedRem() called to list reminder events");
				performSearchToListBookedRem();				
			}
		}
		if (type == XTVEventNotificationType.UPDATED) {
			log("xtvEventNotification, XTVEventNotificationType.UPDATED");
		}
		if ((type == XTVEventNotificationType.CANCELED) && 
				(eventPropertyType == BookingType.REMIND)) {
			log("xtvEventNotification, XTVEventNotificationType.CANCELED");	
		}
	}

	private void writeToFlash(){
		log("writeToFlash, start");
				
		FFSManager ffsManager = FFSManager.getInstance();
		String fileName = "DroidSingleReminderList.bin";
		int fileSize = 1024;		
		
		try {
			// open/create file in read and write mode
			log("writeToFlash, ffsManager.getFile() called");
			FFSFile ffsFile = ffsManager.getFile(fileName, ffsManager.FILE_MODE_READ_WRITE, fileSize);
			if(ffsFile != null){
				// write to flash
				log("writeToFlash, Booked Reminder events to be written to flash are:");
				log("writeToFlash, gPlannerEvents[0] = " + gPlannerEvents[0]);
				
				log("writeToFlash, ffsFile.write() called");
				ffsFile.write(gPlannerEvents[0].getBytes(), gPlannerEvents[0].length(), 0);				
								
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
		String fileName = "DroidSingleReminderList.bin";
		int fileSize = 0; // fileSize is ZERO as mode is read only		
		
		try {
			// open/create file in read mode
			log("readFromFlash, ffsManager.getFile() called");
			FFSFile ffsFile = ffsManager.getFile(fileName, ffsManager.FILE_MODE_READ, fileSize);
			if(ffsFile != null){
				// read from flash
				byte eventName1[] = new byte[gPlannerEvents[0].length()];
				
				log("readFromFlash, ffsFile.read() called");
				ffsFile.read(eventName1, gPlannerEvents[0].length(), 0);
			
				String gBookedEventNameReadFrmFlash[] = new String[1];
				gBookedEventNameReadFrmFlash[0] = new String(eventName1);
				
				log("readFromFlash, read, gBookedEventNameReadFrmFlash[0] = " + gBookedEventNameReadFrmFlash[0]);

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
