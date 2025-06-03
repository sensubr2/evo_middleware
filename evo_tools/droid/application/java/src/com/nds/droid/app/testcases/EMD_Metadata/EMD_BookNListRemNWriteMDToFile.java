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
 * 	 Project Name   	:	 Metadata Service         
 * 	 Task/Module Name 	:	 EMD Metadata
 * 	 File Name			:	 EMD_BookNListRemNWriteMDToFile.java            
 * 	 Author				:	 Basawaraj B                  
 * 	 Date				:	 Aug 14, 2015           
 *****************************************************************************/
package com.nds.droid.app.testcases.EMD_Metadata;

import java.util.Hashtable;
import java.util.NoSuchElementException;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.content.ContentOriginType;
import com.nds.core.epg.droid.MetadataProperties;
import com.nds.core.util.InvalidLocatorException;
import com.nds.droid.app.helper.Constants;
import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.droid.Metadata;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.ContentOriginFilter;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.ResultItem;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SearchResultGridItem;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.metadata.BaseContent;
import com.nds.epg.metadata.MetadataDescriptor;
import com.nds.epg.metadata.MetadataDescriptorList;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataFilterTypes;
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.MetadataRequest;
import com.nds.epg.metadata.MetadataRequestListener;
import com.nds.epg.metadata.MetadataRequestStatus;
import com.nds.epg.metadata.MetadataResponseEvent;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceFilter;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.xtvsi.BookingCommitOptions;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.RemindStatus;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVManager;


/*
 * Title:
 * Write metadata of reminder event to file.
 * (metadata is event_name, event_channel_name, start_time, duration,
 * rating, resolution_type, channel_number, type)  
 * 
 * Steps:
 * please refer comments written over methods init(), execute() and uninit() 		
 * 
 * Validation:
 * 1) grid listing should be success
 * 2) reminder booking should be success
 * 3) reminder listing should be success
 * 4) writing reminder metadata to file should be success 
 * 
 * Sequence of running this test case
 * 1) first run "EMD_BookNListRemNWriteMDToFile" test case.
 * 2) reboot box and than run "EMD_ListRemNCompMDWthMDFrmFile" test case.
 * 3) "EMD_BookNListRemNWriteMDToFile" and "EMD_ListRemNCompMDWthMDFrmFile" test cases are 
 *    used to test reboot and software upgrade use cases. 
 *
 * Note: 1) this metadata written to file is later read by "EMD_ListRemNCompMDWthMDFrmFile" test case
 *       2) reminder booking should not be deleted in cleanup part of this test, its deleted in "EMD_ListRemNCompMDWthMDFrmFile" test case
 * 
 * How to run "EMD_BookNListRemNWriteMDToFile" and "EMD_ListRemNCompMDWthMDFrmFile" test cases
 * 1) mounting image should be from nfs
 * 2) after running normal mount commands(except running image)
 * 3) run below commands and than run image
 * 		mkdir test
 * 		chmod 777 test
 * 		mount -t nfs -o nolock 10.126.62.132:/vol/home/basawarajb/evoinfra/test test
 * for eg
 * 		root
 * 		mount -t nfs -o nolock 10.126.62.132:/vol/home/basawarajb/evoinfra/viasat/droid/NDS_fr /NDS/
 *		mkdir -p /mnt/ram
 *		mount -t tmpfs -o size=10m tmpfs /mnt/ram
 *		cd /NDS/bin
 * 		chmod -R 777 /NDS
 * 		ulimit -c unlimited
 * 		klogd -c 1
 *
 * 		mkdir test
 * 		chmod 777 test
 *		mount -t nfs -o nolock 10.126.62.132:/vol/home/basawarajb/evoinfra/test test
 *   	./mor_droid_ViasatZapper
 */

public class EMD_BookNListRemNWriteMDToFile
		extends TestCase implements GlobalSearchListener, MetadataRequestListener {

	private String TN = "EMD_BookNListRemNWriteMDToFile, ";	
	
	// getting service locator fields
	private ServiceFilter serviceFilter = null;
	private ServiceListFactory serviceListFactory = null;
	private CompositeServiceFilter compositeServiceFilter = null;
	private EPGServiceList epgServiceList = null;	
	
	// global search fields
	private ContentOriginFilter[] originFilters = null;
	private GlobalSearchFilter gsFilter;
	private SortCriteria sortCriteria;
	private GlobalSearchManager gsManager;
	private GlobalSearchProvider gsProvider;
	private GlobalSearchResultList gsResultList;
	private SearchResultGridItem gsResultGridItem;
	private DVRFilter[] dvrFilterArray = null;
	private int PAGE_SIZE = 5;

	// metadata request fields for offer id
	private MetadataManager mMgr = null;
	private RequestInfo requestInfo;
	private Hashtable hashtable;
	private ParamBag paramBag;
	private MetadataRequest metadataRequest;
	private MetadataDescriptor metadataDescriptor;
	
	// global fields for validation
	private ServiceLocator[] gServiceLocator = new ServiceLocator[1];
	private boolean gGridListEvtAvailableToBook = false;
	private String gGridListEvtNameToBook = null;
	private String gRemindrListEvtName = null;
	private boolean gRemindrListEvtAvailable = false;
	private boolean gBookStatus = false;
	private boolean gWriteRemindrMetadataToFileSuccess = false;
	
	private String gRmdEventName = null;
	private int gRmdStartTime = -1;
	private int gRmdDuration = -1;
	private String gRmdChannelName = null;
	private int gRmdChannelNumber = -1;
	private int gRmdParentalRating = -1;	
	private int gRmdReminderStatus = -1;
	private String gRmdSynopsis = null;



	// delete all existing reminders
	// get service locator of configured service from droid.cfg file
	// cleanup/destroy epg service list
	// perform search to list events of a service from grid
	// get future event
	// book future event for reminder	
	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = false;
		log(TN + "init, start");
		
		// delete all existing reminders
		try {
			log(TN + "init, ReminderOperartion.deleteAllReminders called");
			ReminderOperartion.deleteAllReminders();
		} catch (InvalidParameterException e) {
			log(TN + "init, InvalidParameterException is occured !!!!! "
					+ e.getMessage());
			e.printStackTrace();
		} catch (BookingException e) {
			log(TN + "init, BookingException is occured !!!!! "
					+ e.getMessage());
			e.printStackTrace();
		}
		
		// get service locator of configured service from droid.cfg file		
		log(TN + "init, findServiceLocator called");
		findServiceLocator(EMD_MetadataSuite.Service_live);
		
		// cleanup/destroy epg service list
		log(TN + "init, cleanupEpgServiceList called");
		cleanupEpgServiceList();
	
		// perform search to list events of a service from grid
		// get future event
		// book future event for reminder
		log(TN + "init, performSearchToListEvtsFrmGrid called");
		performSearchToListEvtsFrmGrid();
		
		// this wait time includes
		// find a service/service locator from epg service list
		// perform search from grid to get future events of service locator
		// book future event for reminder		
		stall(1 * 10 * 1000);		
		
		log(TN + "init, end");
		status = true;
		return status;
	}
	
	// perform search to list reminder event
	// perform rmd query to get event name, start time, duration .. etc
	// cleanup of rmd query to get event name, start time, duration .. etc
	// write reminder metadata to a file
	public void execute() {
		log(TN + "execute, start");
		
		if(gBookStatus == true){
	        // perform search to list reminder event
			log(TN + "execute, performSearchToListReminders called");
	        performSearchToListReminders();
		}else{
			log(TN + "execute, booking failed !!!!! gBookStatus = " + gBookStatus);
		}
		
		// wait for 10 sec to get all search callbacks
		stall(1 * 10 * 1000);		
		log(TN + "execute, end");
	}
	
	// validate results
	// cleanup epgservice list
	// cleanup/stop grid listing
	//cleanup/stop reminder listing
	public void unInit() {
		log(TN + "unInit, start");
		
		validation();
		cleanUp();			
		
		log(TN + "unInit, end");
	}

	private void findServiceLocator(int serviceNum){
		int startChannelNumber = 1;
		int endChannelNumber = 1000;
		int serviceIndex = 0;
		boolean compSerFiltrAddStatus = false;
		
		log(TN + "findServiceLocator, start");
		
		serviceFilter = EPGServiceListFilter.getEPGServiceListFilter();
		serviceListFactory = ServiceListFactory.getInstance();
		compositeServiceFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		
		try {
			log(TN + "findServiceLocator, setServiceFilterStartChannelNumber called");
			serviceFilter.setServiceFilterStartChannelNumber(startChannelNumber);			
			serviceFilter.setServiceFilterEndChannelNumber(endChannelNumber);
			
			log(TN + "findServiceLocator, compositeServiceFilter.add called");
			compSerFiltrAddStatus = compositeServiceFilter.add(serviceFilter);
			
			log(TN + "findServiceLocator, compSerFiltrAddStatus = " + compSerFiltrAddStatus);			
			if(compSerFiltrAddStatus == true){
				log(TN + "findServiceLocator, serviceListFactory.getEPGServiceList called");
				epgServiceList = serviceListFactory
						.getEPGServiceList(compositeServiceFilter);
				log(TN + "findServiceLocator, epgServiceList size = " + epgServiceList.size());
			
				serviceIndex = epgServiceList.findService(serviceNum);	
				
				log(TN + "findServiceLocator, epgServiceList.get called");
				Service service = (Service) epgServiceList.get(serviceIndex);
				
				log(TN + "findServiceLocator, service.getServiceLocator called");
				gServiceLocator[0] = service.getServiceLocator(); // used later to perform search opr
				
				log(TN + "findServiceLocator, service.getServiceName called");						
				log(TN + "findServiceLocator, service.getServiceName = " + service.getServiceName());
				log(TN + "findServiceLocator, gServiceLocator[0] =" + gServiceLocator[0]);

			}else{
				log(TN + "findServiceLocator, compositeServiceFilter.add failed !!!!! compSerFiltrAddStatus = " + compSerFiltrAddStatus);
			}			
		} catch (IndexOutOfBoundsException e) {
			log(TN + "findServiceLocator, IndexOutOfBoundsException is occured !!!!! "
					+ e.getMessage());
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {			
			log(TN + "findServiceLocator, ObjectNotCreatedException is occured !!!!! "
					+ e.getMessage());
			e.printStackTrace();
		} catch (IllegalArgumentException e) {			
			log(TN + "findServiceLocator, IllegalArgumentException is occured !!!!! "
					+ e.getMessage());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			log(TN + "findServiceLocator, InvalidParameterException is occured !!!!! "
					+ e.getMessage());
			e.printStackTrace();
		} catch (InvalidServiceException e) {
			log(TN + "findServiceLocator, InvalidServiceException is occured !!!!! "
					+ e.getMessage());
			e.printStackTrace();
		}
		
		log(TN + "findServiceLocator, end");
	}
	
	private void performSearchToListEvtsFrmGrid(){
		log(TN + "performSearchToListEvtsFrmGrid, start");		
		
		// set origin filters
		originFilters = new ContentOriginFilter[1];
		setOriginFilterToListEvtsFrmGrid(originFilters);

		// set global search filters
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setGsFilterToListEvtsFrmGrid(gsFilter, originFilters);

		// set sort filters
		sortCriteria = new SortCriteria();
		setSortCriteria(sortCriteria);
		
		// perform search for listing PDL assets		
		performSearch(gsFilter, sortCriteria);
		
		log(TN + "performSearchToListEvtsFrmGrid, end");
	}
	
	private void setOriginFilterToListEvtsFrmGrid(ContentOriginFilter[] originFilters) {
		log(TN + "setOriginFilterToListEvtsFrmGrid, start");		

		int[] origins = new int[1];

		// set origin filters to list pdl assets
		originFilters[0] = ContentOriginFilter
				.getContentOriginFilter(SourceType.BROADCAST);
		origins[0] = ContentOriginType.LOCAL;
		originFilters[0].setOrigin(origins);
        
		log(TN + "setOriginFilterToListEvtsFrmGrid, end");
	}
	
	private void setGsFilterToListEvtsFrmGrid(GlobalSearchFilter gsFilter,
			ContentOriginFilter[] originFilters) {
		log(TN + "setGsFilterToListEvtsFrmGrid, start");
		
        int startEventQueryTime = EPGTime.getUTCCurrentTime() + (3 * 60 * 60); // after 3 hrs
        int endEventQueryTime = EPGTime.getUTCCurrentTime() + (24 * 60 * 60);

		// set search filters
		gsFilter.setContentOriginFilters(originFilters);		
		gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_GRID_ITEM);
		gsFilter.setResultElementGridItemType(SearchFilter.RESULT_ELEMENT_GRID_ITEM_TYPE_SERVICE);		
		gsFilter.setSource(SourceType.BROADCAST);
        gsFilter.setStartTime(startEventQueryTime);
        gsFilter.setEndTime(endEventQueryTime);        
		gsFilter.setSearchLanguage("eng");		
		gsFilter.setTimeLimit(Constants.WAIT_TIME_6_SEC);
		
		try{
			log(TN + "setGsFilterToListEvtsFrmGrid, gsFilter.setLocators called");
			gsFilter.setLocators(gServiceLocator);
		} catch (IllegalArgumentException e) {			
			log(TN + "setGsFilterToListEvtsFrmGrid, IllegalArgumentException is occured !!!!! "
					+ e.getMessage());
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			log(TN + "setGsFilterToListEvtsFrmGrid, InvalidLocatorException is occured !!!!! "
					+ e.getMessage());
			e.printStackTrace();
		}	
		
		log(TN + "setGsFilterToListEvtsFrmGrid, end");
	}

	private void setSortCriteria(SortCriteria sortCriteria) {
		log(TN + "setSortCriteria, start");

		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);

		log(TN + "setSortCriteria, end");
	}
	
	private void performSearch(GlobalSearchFilter gsFilter,
			SortCriteria sortCriteria) {
		log(TN + "performSearch, start");

		try {
			gsManager = GlobalSearchManager.getInstance();
			gsProvider = gsManager.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);

			log(TN + "performSearch, startSearch called >>>>>>>>>>>>>>>>>>>>>>>>>>>");
			gsProvider.startSearch();

		} catch (GlobalSearchException e) {
			log(TN + "performSearch, !!!!! GlobalSearchException on startSearch = "
					+ e.getMessageId() + "e.getMessage = " + e.getMessage());
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			log(TN + "performSearch, !!!!! IllegalArgumentException on getGlobalSearchProvider = "
					+ e.getMessage());
			e.printStackTrace();
		}

		log(TN + "performSearch, end");
	}
	
	private Event getFutureEvent(SearchResultGridItem gsResult){
		log(TN + "getFutureEvent, start");
		
		ContentIterator contentIterator =  gsResult.getGridItemContents();
		contentIterator.next();
		contentIterator.next();
		Event evt = (Event) contentIterator.next();	
		
		log(TN + "getFutureEvent, future event name to be booked = " + evt.getEventName());
	
		log(TN + "getFutureEvent, end");
		return (evt);
	}
	
	private boolean bookForReminder(Event evt){
		boolean status = false;
		log(TN + "bookForReminder, start");
		
    	XTVManager xtvManager = XTVManager.getInstance();
    	BookingOptions bookingOptions = null;
    	XTVEventLocator xtvEvtLoc = null;
    	
    	// book an event for reminder and commit
		bookingOptions = BookingOptions.getBookingOptions(BookingType.REMIND);
    	try {
    		log(TN + "bookForReminder, xtvManager.addEventBooking called");
    		xtvEvtLoc = (XTVEventLocator)xtvManager.addEventBooking(evt, bookingOptions);
    		
    		log(TN + "bookForReminder, xtvManager.commitEventBooking called");
    		xtvManager.commitEventBooking(xtvEvtLoc, BookingCommitOptions.IGNORE_ALL_CONFLICT);
		} catch (InvalidParameterException e1) {
			log(TN + "bookForReminder, InvalidParameterException = " + e1.getMessageId());
			e1.printStackTrace();
		} catch (BookingException e1) {
			log(TN + "bookForReminder, BookingException = " + e1.getMessageId());
			e1.printStackTrace();
		}				
         
        status = true;
		log(TN + "bookForReminder, end status = " + status);
		
		return status;
	}
	
	private void performSearchToListReminders(){
		log(TN + "performSearchToListReminders, start");		
		
		// set origin filters
		originFilters = new ContentOriginFilter[1];
		setOriginFilterToListReminders(originFilters);

		// set dvr filters
		dvrFilterArray = new DVRFilter[1];
		setDvrFilterToListReminders(dvrFilterArray);
		
		// set global search filters
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setGsFilterToListReminders(gsFilter, originFilters, dvrFilterArray);

		// set sort filters
		sortCriteria = new SortCriteria();
		setSortCriteria(sortCriteria);
		
		// perform search for listing booked for reminders		
		performSearch(gsFilter, sortCriteria);
		
		log(TN + "performSearchToListReminders, end");		
	}
	
	private void setOriginFilterToListReminders(ContentOriginFilter[] originFilters) {
		log(TN + "setOriginFilterToListReminders, start");		

		int[] origins = new int[1];

		// set origin filters to list pdl assets
		originFilters[0] = ContentOriginFilter
				.getContentOriginFilter(SourceType.RECORDED);
		origins[0] = ContentOriginType.LOCAL;
		originFilters[0].setOrigin(origins);
        
		log(TN + "setOriginFilterToListReminders, end");
	}
	
	private void setDvrFilterToListReminders(DVRFilter[] dvrFilterArray){
		log(TN + "setDvrFilterToListReminders, start");
				
		dvrFilterArray[0] = DVRFilter.getDVRFilter();
		dvrFilterArray[0]
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_REMINDER);
		
		log(TN + "setDvrFilterToListReminders, end");
	}
	
	private void setGsFilterToListReminders(GlobalSearchFilter gsFilter,
			ContentOriginFilter[] originFilters, DVRFilter[] dvrFilters) {
		log(TN + "setGsFilterToListReminders, start");

		try{
			// set search filters
			gsFilter.setContentOriginFilters(originFilters);
			gsFilter.setDVRFilters(dvrFilters);
			gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL);				
			gsFilter.setSource(SourceType.RECORDED);		
			gsFilter.setSearchLanguage("eng");		
			gsFilter.setTimeLimit(Constants.WAIT_TIME_6_SEC);
		
		} catch (IllegalArgumentException e) {			
			log(TN + "setGsFilterToListReminders, IllegalArgumentException is occured !!!!! "
					+ e.getMessage());
			e.printStackTrace();
		} 
		
		log(TN + "setGsFilterToListReminders, end");
	}
	

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		log(TN + "onGlobalSearchClose, start status: " + status);
		
		if(status == SearchStatus.DISPOSE_SUCCESS) {
			log(TN + "onGlobalSearchClose: Search DISPOSE_SUCCESS");			
		}
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		log(TN + "onGlobalSearchError, start status: " + status);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		log(TN + "onGlobalSearchExpand, start status: " + status);
	}
	
	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {

		log(TN + "onGlobalSearchStop, start status: " + status);
		
		if(status == SearchStatus.STOP_SUCCESS) {
			log(TN + "onGlobalSearchStop: Search STOP_SUCCESS");			
		}
		
		if(status == SearchStatus.STOP_FAILED) {
			log(TN + "onGlobalSearchStop: Search STOP_FAILED");
		}

		log(TN + "onGlobalSearchStop, end");
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		log(TN + "onGlobalSearchStart, start, status: " + status);

		if(status == SearchStatus.INITIATED) {
			log(TN + "onGlobalSearchStart, Search INITIATED");
		}
		
		if(status == SearchStatus.IN_PROGRESS) {
			log(TN + "onGlobalSearchStart, Search IN_PROGRESS");
		}

		if (status == SearchStatus.COMPLETED) {
			log(TN + "onGlobalSearchStart, Search COMPLETED");
			
			try {
				log(TN + "onGlobalSearchStart, globalSearchProvider.getResultCount called");
				int gsResultCount = globalSearchProvider.getResultCount();
				log(TN + "onGlobalSearchStart: globalSearchProvider, gsResuntCount = "
								+ gsResultCount);
				
				if (gsResultCount > 0) {
					
					if(gGridListEvtAvailableToBook == false){
						log(TN + "onGlobalSearchStart, Grid listing <<<<<<<<<<<<<<<<<<<<");
						
						log(TN + "onGlobalSearchStart, globalSearchProvider.getSearchResultList called");
						gsResultList = globalSearchProvider.getSearchResultList();
						
						log(TN + "onGlobalSearchStart, gsResultList.size = "
								+ gsResultList.size());
						if ((gsResultList != null) && (gsResultList.size() > 0)) {						

							for (int i = 0; i < gsResultList.size(); i++) {								
								
								log(TN + "onGlobalSearchStart, gsResultList.elementAt called");
								gsResultGridItem = (SearchResultGridItem) gsResultList.elementAt(i);
								
								log(TN + "onGlobalSearchStart, gsResultGridItem.getType = " + gsResultGridItem.getType());
								if(gsResultGridItem.getType() == ResultItem.TYPE_GRID_ITEM){
									
									Service service = gsResultGridItem.getGridItem();
									
									if(service != null){								
										// know service name
										log(TN + "onGlobalSearchStart, service.getServiceName called");
										log(TN + "onGlobalSearchStart, getServiceName = " + service.getServiceName());						
																	
										// know delivery type
										if(service.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_SATELLITE){
											log(TN + "onGlobalSearchStart, DELIVERY_TYPE_SATELLITE = " + service.getAssociatedDeliveryType());
										}else if(service.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_IP){
											log(TN + "onGlobalSearchStart, DELIVERY_TYPE_IP = " + service.getAssociatedDeliveryType());
										}										
										
										// get future event
										log(TN + "onGlobalSearchStart, getFutureEvent called");
										Event evt = getFutureEvent(gsResultGridItem);										
										gGridListEvtAvailableToBook = true;
										gGridListEvtNameToBook = evt.getEventName();
										log(TN + "onGlobalSearchStart, gGridListEvtNameToBook = " + gGridListEvtNameToBook);
										
										// stop_search/cleanup for grid listing search
										log(TN + "onGlobalSearchStart, cleanupGridEvtListingSearch called");
										cleanupGridEvtListingSearch();
										
										// book an event for reminder
										log(TN + "onGlobalSearchStart, bookForReminder called");
										gBookStatus = bookForReminder(evt);				
																
									}else{
										log(TN + "onGlobalSearchStart, service name is null !!!!!");
									}
								}								
							}// for()
						}// list size
					}else{
						// search results for reminders
						log(TN + "onGlobalSearchStart, Reminder listing <<<<<<<<<<<<<<<<<<<<");									
						
						RetrievalConfig retrievalConfig = new RetrievalConfig();
						retrievalConfig.setSize(PAGE_SIZE);
						retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);
						
						log(TN + "onGlobalSearchStart, retrievePage called");	
						globalSearchProvider.retrievePage(retrievalConfig);					
					}
				
				} else {
					log(TN + "onGlobalSearchStart, globalSearchProvider, ZERO result count = "
									+ gsResultCount);
					
					// stop the search				
					log(TN + "onGlobalSearchStart, cleanupGridEvtListingSearch called");
					cleanupGridEvtListingSearch();	
				}						
				
			} catch (GlobalSearchException e) {
				log(TN + "onGlobalSearchStart, GlobalSearchException = "
								+ e.getMessageId() + " message "
								+ e.getMessage());
				e.printStackTrace();
			} catch (IllegalArgumentException e) {
				log(TN + "onGlobalSearchStart, IllegalArgumentException : while retrievePage = "
								+ e.getMessage());
			} catch (NoSuchElementException e) {
				log(TN + "onGlobalSearchStart, NoSuchElementException = "
						+ e.getMessage());
				e.printStackTrace();
			} catch (InvalidServiceException e) {
				log(TN + "onGlobalSearchStart, InvalidServiceException = "
						+ e.getMessage());
				e.printStackTrace();
			}
		}
	
		log(TN + "onGlobalSearchStart, end");		
	}
	
	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		log(TN + "onGlobalSearchRetrieval, start, status: " + status);
		SearchResultItem gsRemResults = null;
		
		try {
			gsResultList = globalSearchProvider.getSearchResultList();		
		
			log(TN + "onGlobalSearchRetrieval, gsResultList.size = "
					+ gsResultList.size());
			if ((gsResultList != null) && (gsResultList.size() > 0)) {
				
				for (int i = 0; i < gsResultList.size(); i++) {
					
					gsRemResults = (SearchResultItem) gsResultList.elementAt(i);
					
					XTVEvent xtvEvent = (XTVEvent) gsRemResults.getContent();
					
					if(xtvEvent.getName() != null){
						gRemindrListEvtAvailable = true;
						gRemindrListEvtName = xtvEvent.getName();
						//log(TN + "onGlobalSearchRetrieval, xtvEvent name = " + xtvEvent.getName());										
					}
					
					//log(TN + "onGlobalSearchRetrieval, gGridListEvtNameToBook = " + gGridListEvtNameToBook);
					log(TN + "onGlobalSearchRetrieval, gRemindrListEvtName = " + gRemindrListEvtName);
					if(gGridListEvtNameToBook == gRemindrListEvtName){
						log(TN + "onGlobalSearchRetrieval, <<<<<<< booked and reminder gs list event match >>>>>>>>");
					}else{
						log(TN + "onGlobalSearchRetrieval, booked and reminder gs list event miss match !!!!!");
					}
						
					// cleanup/stop_search for listing reminders
					log(TN + "onGlobalSearchRetrieval, cleanupRemindrEvtListingSearch called");
					cleanupRemindrEvtListingSearch();
					
					// print xtv event params
					log(TN + "onGlobalSearchRetrieval, printXtvEventParams called");
					printXtvEventParams(xtvEvent);
					
					// perform RMD query to get event metadata(evt name, start time, duration, ..etc)
					performRmdQueryFromPlannerDb(xtvEvent);				
				}
			}
		} catch (GlobalSearchException e) {
			log(TN + "onGlobalSearchRetrieval, GlobalSearchException !!!!! = "
					+ e.getMessageId());
		}
		
		log(TN + "onGlobalSearchRetrieval, end");
	}
	
    private void printXtvEventParams(XTVEvent xtvEvent) {
    	log(TN + "printXtvEventParams, start");
    	
    	if(xtvEvent != null){
            log(TN + "printXtvEventParams, event name = " + xtvEvent.getName());
            log(TN + "printXtvEventParams, event start time = " + xtvEvent.getEventStartTime());
            log(TN + "printXtvEventParams, event duration = " + xtvEvent.getEventDuration());
            log(TN + "printXtvEventParams, event description = " + xtvEvent.getEventDescription());
            log(TN + "printXtvEventParams, event rating = " + xtvEvent.getEventRating());          
            log(TN + "printXtvEventParams, event channel name = " + xtvEvent.getEventChannelName());
            log(TN + "printXtvEventParams, event channel number = " + xtvEvent.getEventChannelNumber());           
    	}else{
    		log(TN + "printXtvEventParams, xtvEvent is null !!!!!");
    	}
    	log(TN + "printXtvEventParams, end");
    }
    
	private void performRmdQueryFromPlannerDb(XTVEvent xtvEvent){
		log(TN + "performRmdQueryFromPlannerDb, start");		
		log(TN + "performRmdQueryFromPlannerDb, getEventLocator = " + xtvEvent.getEventLocator());
		
		if (xtvEvent.getEventLocator() != null)	{
			mMgr = MetadataManager.getInstance();
			requestInfo = mMgr.createRequestInfo();
			int[] paramArr = new int[6];

			hashtable = new Hashtable();

			hashtable.put(new Integer(MetadataFilterTypes.LOCATOR),
					xtvEvent.getEventLocator());
			hashtable.put(new Integer(MetadataFilterTypes.LANGUAGE),
					"swe");

			try {
				
				log(TN + "performRmdQueryFromPlannerDb, setRequestData called");
				requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL, hashtable);
				
				paramArr[0] = MetadataPropertyType.PROPERTY_BASE_CONTENT;
				paramArr[1] = MetadataPropertyType.PROPERTY_BOOKING_TYPE;
				paramArr[2] = MetadataPropertyType.PROPERTY_CHANNEL_NUMBER;
				paramArr[3] = MetadataPropertyType.PROPERTY_CHANNEL_NAME;
				paramArr[4] = MetadataPropertyType.PROPERTY_REMIND_STATUS;
				paramArr[5] = MetadataPropertyType.PROPERTY_SYNOPSIS;
				
				log(TN + "performRmdQueryFromPlannerDb, createParamBag called");
				paramBag = mMgr.createParamBag(paramArr);
				
				log(TN + "performRmdQueryFromPlannerDb, createMetadataRequest called");
				metadataRequest = mMgr.createMetadataRequest(
						requestInfo, paramBag);
				
				log(TN + "performRmdQueryFromPlannerDb, registerMetadataRequestListener called");
				metadataRequest.registerMetadataRequestListener(this);
				
				log(TN + "performRmdQueryFromPlannerDb, metadataRequest.send called >>>>>>>>>>>>>>>>>>>>>>>");
				metadataRequest.send();

			} catch (IllegalArgumentException e) {
				log(TN + "performRmdQueryFromPlannerDb, !!!!! IllegalArgumentException = "
						+ e.getMessage());
			} catch (MetadataException e) {
				log(TN + "performRmdQueryFromPlannerDb, !!!!! MetadataException = " + e.getMessageId());
			}			

		} else {
			log(TN + "performRmdQueryFromPlannerDb, xtvEvent.getEventLocator() is null !!!!!");
		}

		log(TN + "performRmdQueryFromPlannerDb, end");
	}
	
	public void notifyMetadataResponse(MetadataResponseEvent responseEvent) {
		MetadataRequestStatus reqStatus = null;
		MetadataDescriptorList mdList = null;	
		
		log(TN + "notifyMetadataResponse, start <<<<<<<<<<<<<<<<<<<<<<<<");

		if (responseEvent != null) {
			reqStatus = responseEvent.getRequestStatus();

			if (reqStatus != null) {
				log(TN + "notifyMetadataResponse, reqStatus.getStatus = "
						+ reqStatus.getStatus());
				
				switch (reqStatus.getStatus()) {
					case MetadataRequestStatus.SUCCESS:					
						// Get the metadatadescriptor list.
						mdList = responseEvent.getDescriptorList();
						if (mdList != null) {
							log(TN
									+ "notifyMetadataResponse, mdList.Size = "
									+ mdList.size());
							if (mdList.size() > 0) {
								
								try {	
										metadataDescriptor = (MetadataDescriptor) mdList.elementAt(0);

										log(TN + "notifyMetadataResponse, <<<<<< for content detail request >>>>>>");											
										
										// reminder metadata/content details metadata										
										getContentDetailMetadata(metadataDescriptor);
										
										// call rmd query dispose here
										log(TN + "notifyMetadataResponse, cleanupRmdContentDetailQuery called");
										cleanupRmdContentDetailQuery();	
										
										// write metadata to a file			
										log(TN + "notifyMetadataResponse, writeReminderMetadataToFile called");
										int fWStatus = writeReminderMetadataToFile();
										log(TN + "notifyMetadataResponse, writeReminderMetadataToFile fWStatus = " + fWStatus);
										if(fWStatus == -1){
											log(TN + "notifyMetadataResponse, writeReminderMetadataToFile failed !!!!!");
										}else{
											log(TN + "notifyMetadataResponse, writeReminderMetadataToFile SUCCESS");
											gWriteRemindrMetadataToFileSuccess = true;
										}
										
										// enable for debugging - reading from file
/*										
										MetadataProperties outMetadataProperties = new MetadataProperties();
										log(TN + "notifyMetadataResponse, readReminderMetadataFromFile called");
										int fRStatus = readReminderMetadataFromFile(outMetadataProperties);
										log(TN + "notifyMetadataResponse, readReminderMetadataFromFile fRStatus = " + fRStatus);									
*/
								} catch (IllegalArgumentException e) {
									log(TN + "notifyMetadataResponse, !!!!! IllegalArgumentException = "
											+ e.getMessage());
								} 
							} else{
								log(TN + "notifyMetadataResponse, mdList.size() ise ZERO !!!!!");
							}
						}else {
							log(TN + "notifyMetadataResponse, mdList is null !!!!!");
						}
						break;
						
					case MetadataRequestStatus.FAILURE:
						log(TN + "notifyMetadataResponse, FAILURE mdReqSt.getStatus = "
										+ reqStatus.getStatus());
						break;
						
					case MetadataRequestStatus.PARTIAL:
						log(TN + "notifyMetadataResponse, PARTIAL mdReqSt.getStatus = "
										+ reqStatus.getStatus());
						break;
						
					case MetadataRequestStatus.TIMEDOUT:
						log(TN+ "notifyMetadataResponse, TIMEDOUT mdReqSt.getStatus = "
										+ reqStatus.getStatus());
						break;
						
					default:
						log(TN+ "notifyMetadataResponse, !!!!! default mdReqSt.getStatus = "
										+ reqStatus.getStatus());
						break;
				}
			} else {
				log(TN + "notifyMetadataResponse, reqStatus is null !!!!!");
			}
		} else {
			log(TN + "notifyMetadataResponse, responseEvent is null !!!!!");
		}
		
		log(TN + "notifyMetadataResponse, end");		
	}
    
	private void getContentDetailMetadata(MetadataDescriptor metadataDescriptor){
		BaseContent baseContent;
		
		log(TN + "getContentDetailMetadata, start");		
		log(TN + "getContentDetailMetadata, <<<<<< for content detail request >>>>>>");
	
		try {
			baseContent = (BaseContent) metadataDescriptor
					.getProperty(MetadataPropertyType.PROPERTY_BASE_CONTENT);
			
			if(baseContent != null) {
				// event name
				if(baseContent.getTitle() != null){
					gRmdEventName = baseContent.getTitle();
					log(TN + "getContentDetailMetadata, gRmdEventName = " + gRmdEventName);					
				}
				
				// event start time
				gRmdStartTime = (int)baseContent.getStartTime();
				log(TN + "getContentDetailMetadata, gRmdStartTime = " + gRmdStartTime);
				
				// event duration
				gRmdDuration = (int)baseContent.getDuration();
				log(TN + "getContentDetailMetadata, gRmdDuration = " + gRmdDuration);
				 
				// event parental rating
				gRmdParentalRating = baseContent.getParentalRating();
				log(TN + "getContentDetailMetadata, gRmdParentalRating = " + gRmdParentalRating);				
			}else{
				log(TN + "getContentDetailMetadata, baseContent is null !!!!!");
			}
			
			// event channel name
			gRmdChannelName = (String) metadataDescriptor
					.getProperty(MetadataPropertyType.PROPERTY_CHANNEL_NAME);
			if(gRmdChannelName != null){
				log(TN + "getContentDetailMetadata, gRmdChannelName = " + gRmdChannelName);
			}else{
				log(TN + "getContentDetailMetadata, gRmdChannelName is null !!!!!");
			}
		
			// event channel number
			gRmdChannelNumber = ((Integer) metadataDescriptor
					.getProperty(MetadataPropertyType.PROPERTY_CHANNEL_NUMBER)).intValue();			
			log(TN + "getContentDetailMetadata, gRmdChannelNumber = " + gRmdChannelNumber);

			// event reminder status
			gRmdReminderStatus = ((Integer) metadataDescriptor
					.getProperty(MetadataPropertyType.PROPERTY_REMIND_STATUS)).intValue();
			if(gRmdReminderStatus == RemindStatus.REMIND){
				log(TN + "getContentDetailMetadata, RemindStatus.REMIND, gRmdReminderStatus = " + gRmdReminderStatus);
			}else{
				log(TN + "getContentDetailMetadata, !!!!! wrong gRmdReminderStatus = " + gRmdReminderStatus);
			}
			
			// event synopsis
			gRmdSynopsis = (String) metadataDescriptor
					.getProperty(MetadataPropertyType.PROPERTY_SYNOPSIS);
			if(gRmdSynopsis != null){
				log(TN + "getContentDetailMetadata, gRmdSynopsis = " + gRmdSynopsis);
			}else{
				log(TN + "getContentDetailMetadata, gRmdSynopsis is null !!!!!");
			}
			
		} catch (IllegalArgumentException e) {
			log(TN + "getContentDetailMetadata, IllegalArgumentException !!!!! = " + e.getMessage());
			e.printStackTrace();
		} catch (MetadataException e) {
			log(TN + "getContentDetailMetadata, MetadataException !!!!! = " + e.getMessageId());
			e.printStackTrace();
		}
		
		log(TN + "getContentDetailMetadata, end");
	}
	
	
    private int writeReminderMetadataToFile(){
    	log(TN + "writeReminderMetadataToFile, start");
    	int fWriteStatus = -1;
    	Metadata mData = Metadata.getInstance();
    	MetadataProperties remMetadata = new MetadataProperties();
    	
    	remMetadata.setEventName(gRmdEventName);
    	remMetadata.setStartTime(gRmdStartTime);
    	remMetadata.setDuration(gRmdDuration);
    	remMetadata.setRating(gRmdParentalRating);
    	remMetadata.setChannelName(gRmdChannelName);
    	remMetadata.setChannelNumber(gRmdChannelNumber);
    	remMetadata.setReminderStatus(gRmdReminderStatus);
    	remMetadata.setEventSynopsis(gRmdSynopsis);    	

    	try {
    		log(TN + "writeReminderMetadataToFile, mData.writeReminderMetadataToFile called");
			fWriteStatus = mData.writeReminderMetadataToFile(EMD_MetadataSuite.filePath,
															remMetadata);
		} catch (InvalidParameterException e) {
			log(TN + "writeReminderMetadataToFile, InvalidParameterException");
			e.printStackTrace();
		}
    	
	
    	log(TN + "writeReminderMetadataToFile, end, fWriteStatus = " + fWriteStatus);
    	
    	return (fWriteStatus);
    }
 
/*
    // enable for debugging    
    private int readReminderMetadataFromFile(MetadataProperties outMetadataProperties){
    	int fReadStatus = -1;
    	Metadata mData = Metadata.getInstance();
    	
    	log(TN + "readReminderMetadataFromFile, start");
    	
    	try {
    		log(TN + "readReminderMetadataFromFile, mData.writeReminderMetadataToFile called");
    		fReadStatus = mData.readReminderMetadataFromFile(EMD_MetadataSuite.filePath,
    														outMetadataProperties);
    		
    		log(TN + "readReminderMetadataFromFile, event name = " + outMetadataProperties.getEventName());
    		log(TN + "readReminderMetadataFromFile, event synopsis = " + outMetadataProperties.getEventSynopsis());
    		log(TN + "readReminderMetadataFromFile, channel name = " + outMetadataProperties.getChannelName());
    		log(TN + "readReminderMetadataFromFile, start time = " + outMetadataProperties.getStartTime());    	
    		log(TN + "readReminderMetadataFromFile, duration = " + outMetadataProperties.getDuration());
    		log(TN + "readReminderMetadataFromFile, rating = " + outMetadataProperties.getRating());
    		log(TN + "readReminderMetadataFromFile, channel number = " + outMetadataProperties.getChannelNumber());
    		log(TN + "readReminderMetadataFromFile, reminder status = " + outMetadataProperties.getReminderStatus());
    		
		} catch (InvalidParameterException e) {
			log(TN + "readReminderMetadataFromFile, InvalidParameterException");
			e.printStackTrace();
		}    	
	
    	log(TN + "readReminderMetadataFromFile, end, fWriteStatus = " + fReadStatus);
    	return (fReadStatus);
    }
*/   
	private void cleanupEpgServiceList(){
		log(TN + "cleanupEpgServiceList, start");
		
		if(epgServiceList != null){
			log(TN + "cleanupEpgServiceList, epgServiceList.destroy called");
			epgServiceList.destroy();					
		}

		serviceFilter = null;
		serviceListFactory = null;
		compositeServiceFilter = null;
		epgServiceList = null;
		
		log(TN + "cleanupEpgServiceList, end");
	}
	
	private void cleanupGridEvtListingSearch(){
		log(TN + "cleanupGridEvtListingSearch, start");
		
		try {			
			if(gsProvider != null){
				log(TN + "cleanupGridEvtListingSearch, gsProvider.stopSearch called");
				gsProvider.stopSearch();
				
				log(TN + "cleanupGridEvtListingSearch, gsProvider.dispose called");
				gsProvider.dispose();
			}

		} catch (GlobalSearchException e) {
			log(TN + "cleanupGridEvtListingSearch, GlobalSearchException for gsProvider.stopSearch = "
					+ e.getMessage());
			e.printStackTrace();
		}
		
		originFilters = null;
		gsFilter = null;
		sortCriteria = null;
		gsManager = null;
		gsProvider = null;
		gsResultList = null;
		gsResultGridItem = null;		
		
		log(TN + "cleanupGridEvtListingSearch, end");	
	}
	
	private void cleanupRemindrEvtListingSearch(){
		log(TN + "cleanupRemindrEvtListingSearch, start");
		
		cleanupGridEvtListingSearch();
		dvrFilterArray = null;
		
		log(TN + "cleanupRemindrEvtListingSearch, end");
	}
	
	private void cleanUp(){
		log(TN + "cleanUp, start");

		cleanupEpgServiceList();
		
		cleanupGridEvtListingSearch();
		
		cleanupRemindrEvtListingSearch();
		
		cleanupRmdContentDetailQuery();
		
		System.gc();
	
		log(TN + "cleanUp, end");
	}

	private void cleanupRmdQuery(){
		log(TN + "cleanupRmdQuery, start");

		if (metadataRequest != null) {
			try {
				log(TN + "cleanupRmdQuery, metadataRequest.destroy called");
				metadataRequest.destroy();
			} catch (MetadataException e) {
				log(TN + "cleanupRmdQuery, !!!!! MetadataException on destroy = " + e.getMessageId());
				e.printStackTrace();
			}			
		}
		
		if (paramBag != null) {
			log(TN + "cleanupRmdQuery, parambag.destroy called");
			paramBag.destroy();
		}
						
		mMgr = null;
		metadataRequest = null;
		requestInfo = null;
		hashtable = null;
		paramBag = null;
		metadataDescriptor = null;
		
		log(TN + "cleanupRmdQuery, end");		
	}
	
	private void cleanupRmdContentDetailQuery() {
		log(TN + "cleanupRmdContentDetailQuery, start");

		cleanupRmdQuery();
		
		log(TN + "cleanupRmdContentDetailQuery, end");
	}
	
	private void validation(){
		log(TN + "validation, start");
		
		log(TN + "validation, gGridListEvtAvailableToBook = " + gGridListEvtAvailableToBook);
		log(TN + "validation, gGridListEvtNameToBook = " + gGridListEvtNameToBook);
		log(TN + "validation, gRemindrListEvtAvailable = " + gRemindrListEvtAvailable);
		log(TN + "validation, gRemindrListEvtName = " + gRemindrListEvtName);
		
		if(gGridListEvtNameToBook == gRemindrListEvtName){
			log(TN + "validation, event to book and booked event name match");
		}else{
			log(TN + "validation, event to book and booked event name miss match !!!!!");
		}
		
		log(TN + "validation, gWriteRemindrMetadataToFileSuccess = " + gWriteRemindrMetadataToFileSuccess);
				
		if((gGridListEvtAvailableToBook == true) &&
			(gRemindrListEvtAvailable == true) &&
			(gGridListEvtNameToBook == gRemindrListEvtName) &&
			(gWriteRemindrMetadataToFileSuccess == true)){
			
			log(TN + "validation, Test case PASS");
			setResult(PASS);
		}else{
			log(TN + "validation, Test case FAIL");
			setResult(FAIL);
		}
		
		log(TN + "validation, end");		
	}
	
	private void log(String msg){
		//System.out.println(msg);
		TestLog.info(msg);
	}


}
