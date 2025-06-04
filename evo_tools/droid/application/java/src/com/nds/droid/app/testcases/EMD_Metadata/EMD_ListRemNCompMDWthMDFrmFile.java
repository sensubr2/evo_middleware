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
 * 	 File Name			:	 EMD_ListRemNCompMDWthMDFrmFile.java            
 * 	 Author				:	 Basawaraj B                  
 * 	 Date				:	 Aug 14, 2015           
 *****************************************************************************/
package com.nds.droid.app.testcases.EMD_Metadata;

import java.util.Hashtable;
import java.util.NoSuchElementException;

import com.nds.core.content.ContentOriginType;
import com.nds.core.epg.droid.MetadataProperties;
import com.nds.droid.app.helper.Constants;
import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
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
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchFilter;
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
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.RemindStatus;
import com.nds.epg.xtvsi.XTVEvent;


/*
 * Title:
 * Compare reminder event metadata read from file and from reminder listing(XTVEvent).
 * (metadata is event_name, event_channel_name, start_time, duration,
 * rating, resolution_type, channel_number, type)  
 * 
 * Steps:
 * please refer comments written over methods init(), execute() and uninit() 		
 * 
 * Validation:
 * 1) reminder listing should be success
 * 2) reading reminder metadata from file should be success
 * 3) Compare reminder event metadata read from file and from reminder listing(XTVEvent) should be success   
 *
 * Note: 1) please refer comments added in "EMD_BookNListRemNWriteMDToFile" test case at the beginning.
 * 		 2) first run "EMD_BookNListRemNWriteMDToFile" test case before running "EMD_ListRemNCompMDWthMDFrmFile" test case.  
 *       
 */

public class EMD_ListRemNCompMDWthMDFrmFile
		extends TestCase implements GlobalSearchListener, MetadataRequestListener {

	private String TN = "EMD_ListRemNCompMDWthMDFrmFile, ";	
	
	// global search fields
	private ContentOriginFilter[] originFilters = null;
	private GlobalSearchFilter gsFilter;
	private SortCriteria sortCriteria;
	private GlobalSearchManager gsManager;
	private GlobalSearchProvider gsProvider;
	private GlobalSearchResultList gsResultList;
	private DVRFilter[] dvrFilterArray = null;
	private int PAGE_SIZE = 5;

	// metadata request fields for offer id
	private MetadataManager mMgr = null;
	private RequestInfo requestInfo;
	private Hashtable hashtable;
	private ParamBag paramBag;
	private MetadataRequest metadataRequest;
	private MetadataDescriptor metadataDescriptor;
	
	MetadataProperties fileRemMetadataProp = null;

	// validation fields
	private String gRemindrListEvtName = null;
	private boolean gRemindrListEvtAvailable = false;
	private boolean gReadRemindrMetadataFromFileSuccess = false;
	private boolean gRemMetadataCompare = false;	

	private String gRmdEventName = null;
	private long gRmdStartTime = -1;
	private long gRmdDuration = -1;
	private String gRmdChannelName = null;
	private int gRmdChannelNumber = -1;
	private int gRmdParentalRating = -1;	
	private int gRmdReminderStatus = -1;
	private String gRmdSynopsis = null;

	

	// perform search to list reminder event(XTVEvent)
	// cleanup/stop reminder list
	// read reminder metadata from file
	// perfrom rmd query from planner db for reminder event
	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = false;
		log(TN + "init, start");
		
        // perform search to list reminder event
		log(TN + "init, performSearchToListReminders called");
        performSearchToListReminders();
		
		// this wait time includes
		// perform search to list reminder event
		// cleanup/stop reminder list
        // perfrom rmd query from planner db for reminder event
        // read reminder metadata from file
		stall(1 * 10 * 1000);		
		
		log(TN + "init, end");
		status = true;
		return status;
	}
	
	// compare reminder metadata from rmd query from planner db against read from file 
	public void execute() {
		log(TN + "execute, start");		
		
		if((gRemindrListEvtAvailable == true) && (gReadRemindrMetadataFromFileSuccess == true)){
			// compare metadata read from file with metadata got from rmd query from planner db
			log(TN + "execute, comprRemMDReadFrmFileWthRemList called");	
			gRemMetadataCompare = comprRemMDReadFrmFileWthRemList();
			log(TN + "execute, comprRemMDReadFrmFileWthRemList gRemMetadataCompare = " + gRemMetadataCompare);	
		}else{
			log(TN + "execute, reminder list or file read failed !!!!!");
		}
			
		// this wait time includes
		// compare metadata read from file with metadata rmd query from planner db
		//stall(1 * 3 * 1000);		
		log(TN + "execute, end");
	}
	
	
	// delete all reminders
	// cleanup reminder search
	// cleanup rmd query from planner db
	// perform validation
	public void unInit() {
		TestLog.info(TN + "unInit, start");
		
		cleanUp();
		validation();					
		
		TestLog.info(TN + "unInit, end");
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
		log(TN + "setOriginFilterToListEvtsFrmGrid, start");		

		int[] origins = new int[1];

		// set origin filters to list pdl assets
		originFilters[0] = ContentOriginFilter
				.getContentOriginFilter(SourceType.RECORDED);
		origins[0] = ContentOriginType.LOCAL;
		originFilters[0].setOrigin(origins);
        
		log(TN + "setOriginFilterToListEvtsFrmGrid, end");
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

		// set search filters
		gsFilter.setContentOriginFilters(originFilters);
		gsFilter.setDVRFilters(dvrFilters);
		gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL);				
		gsFilter.setSource(SourceType.RECORDED);		
		gsFilter.setSearchLanguage("eng");		
		gsFilter.setTimeLimit(Constants.WAIT_TIME_6_SEC);
		
		log(TN + "setGsFilterToListReminders, end");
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
			gsProvider = gsManager.getGlobalSearchProvider(gsFilter, sortCriteria, this);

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
	
    	log(TN + "readReminderMetadataFromFile, end, fReadStatus = " + fReadStatus);
    	return (fReadStatus);
    }
	
	private boolean comprRemMDReadFrmFileWthRemList(){
		boolean compStatus = true;
		log(TN + "comprRemMDReadFrmFileWthRemList, start");
		
		if(fileRemMetadataProp != null){
			// event name
			log(TN + "comprRemMDReadFrmFileWthRemList, gRmdEventName = " + gRmdEventName);
			log(TN + "comprRemMDReadFrmFileWthRemList, file.getEventName = " + fileRemMetadataProp.getEventName());
			if(gRmdEventName == fileRemMetadataProp.getEventName()){
				log(TN + "comprRemMDReadFrmFileWthRemList, <<<< event name match >>>>");
			}else{
				compStatus = false;
				log(TN + "comprRemMDReadFrmFileWthRemList, event name miss match !!!!!");
			}
			
			// event synopsis
/*			
			log(TN + "comprRemMDReadFrmFileWthRemList, gRmdSynopsis = " + gRmdSynopsis);
			log(TN + "comprRemMDReadFrmFileWthRemList, file.getEventSynopsis = " + fileRemMetadataProp.getEventSynopsis());
			if(gRmdSynopsis == fileRemMetadataProp.getEventSynopsis()){
				log(TN + "comprRemMDReadFrmFileWthRemList, <<<< event synopsis name match >>>>");
			}else{
				compStatus = false;
				log(TN + "comprRemMDReadFrmFileWthRemList, event synopsis name miss match !!!!!");
			}
*/
			// event channel name
			log(TN + "comprRemMDReadFrmFileWthRemList, gRmdChannelName = " + gRmdChannelName);
			log(TN + "comprRemMDReadFrmFileWthRemList, file.getChannelName = " + fileRemMetadataProp.getChannelName());
			if(gRmdChannelName == fileRemMetadataProp.getChannelName()){
				log(TN + "comprRemMDReadFrmFileWthRemList, <<<< event channel name match >>>>");
			}else{
				compStatus = false;
				log(TN + "comprRemMDReadFrmFileWthRemList, event channel name miss match !!!!!");
			}
			
			// start time
			log(TN + "comprRemMDReadFrmFileWthRemList, gRmdStartTime = " + gRmdStartTime);
			log(TN + "comprRemMDReadFrmFileWthRemList, file.getStartTime = " + fileRemMetadataProp.getStartTime());
			if(gRmdStartTime == fileRemMetadataProp.getStartTime()){
				log(TN + "comprRemMDReadFrmFileWthRemList, <<<< event start time match >>>>");
			}else{
				compStatus = false;
				log(TN + "comprRemMDReadFrmFileWthRemList, event start time miss match !!!!!");
			}
			
			// duration
			log(TN + "comprRemMDReadFrmFileWthRemList, gRmdDuration = " + gRmdDuration);
			log(TN + "comprRemMDReadFrmFileWthRemList, file.getDuration = " + fileRemMetadataProp.getDuration());
			if(gRmdDuration == fileRemMetadataProp.getDuration()){
				log(TN + "comprRemMDReadFrmFileWthRemList, <<<< event duration match >>>>");
			}else{
				compStatus = false;
				log(TN + "comprRemMDReadFrmFileWthRemList, event duration miss match !!!!!");
			}			
			
			// rating
			log(TN + "comprRemMDReadFrmFileWthRemList, gRmdParentalRating = " + gRmdParentalRating);
			log(TN + "comprRemMDReadFrmFileWthRemList, file.getRating = " + fileRemMetadataProp.getRating());
			if(gRmdParentalRating == fileRemMetadataProp.getRating()){
				log(TN + "comprRemMDReadFrmFileWthRemList, <<<< event parental rating match >>>>");
			}else{
				compStatus = false;
				log(TN + "comprRemMDReadFrmFileWthRemList, event parental rating miss match !!!!!");
			}			
			
			// channel number
			log(TN + "comprRemMDReadFrmFileWthRemList, gRmdChannelNumber = " + gRmdChannelNumber);
			log(TN + "comprRemMDReadFrmFileWthRemList, file.getChannelNumber = " + fileRemMetadataProp.getChannelNumber());
			if(gRmdChannelNumber == fileRemMetadataProp.getChannelNumber()){
				log(TN + "comprRemMDReadFrmFileWthRemList, <<<< event channel number match >>>>");
			}else{
				compStatus = false;
				log(TN + "comprRemMDReadFrmFileWthRemList, event channel number miss match !!!!!");
			}			
			
			// reminder status
			log(TN + "comprRemMDReadFrmFileWthRemList, gRmdReminderStatus = " + gRmdReminderStatus);
			log(TN + "comprRemMDReadFrmFileWthRemList, file.getReminderStatus = " + fileRemMetadataProp.getReminderStatus());
			if(gRmdReminderStatus == fileRemMetadataProp.getReminderStatus()){
				log(TN + "comprRemMDReadFrmFileWthRemList, <<<< reminder status match >>>>");
			}else{
				compStatus = false;
				log(TN + "comprRemMDReadFrmFileWthRemList, reminder status miss match !!!!!");
			}			
			
		}else{
			log(TN + "comprRemMDReadFrmFileWthRemList, fileRemMetadataProp is null !!!!!");
		}
		
		log(TN + "comprRemMDReadFrmFileWthRemList, start compStatus = " + compStatus);
		
		return compStatus;
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		log(TN + "onGlobalSearchClose, start status = " + status);
		
		if(status == SearchStatus.DISPOSE_SUCCESS) {
			log(TN + "onGlobalSearchClose: Search DISPOSE_SUCCESS");			
		}
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		log(TN + "onGlobalSearchError, start status = " + status);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		log(TN + "onGlobalSearchExpand, start status = " + status);
	}
	
	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {

		log(TN + "onGlobalSearchStop, start status = " + status);
		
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
		log(TN + "onGlobalSearchStart, start, status = " + status);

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
					
					// search results for reminders
					log(TN + "onGlobalSearchStart, Reminder listing <<<<<<<<<<<<<<<<<<<<");									
					
					RetrievalConfig retrievalConfig = new RetrievalConfig();
					retrievalConfig.setSize(PAGE_SIZE);
					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);
					
					log(TN + "onGlobalSearchStart, retrievePage called");	
					globalSearchProvider.retrievePage(retrievalConfig);		
								
				} else {
					log(TN + "onGlobalSearchStart, globalSearchProvider, ZERO result count = "
									+ gsResultCount);
					
					// stop the search				
					log(TN + "onGlobalSearchStart, cleanupRemindrEvtListingSearch called");					
					cleanupRemindrEvtListingSearch();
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
			} 
		}
	
		log(TN + "onGlobalSearchStart, end");		
	}
	
	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		log(TN + "onGlobalSearchRetrieval, start, status = " + status);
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
						log(TN + "onGlobalSearchRetrieval, gRemindrListEvtName = " + gRemindrListEvtName);										
					}
					
					// set synopsis
					log(TN + "onGlobalSearchRetrieval, getEventDescription = " + xtvEvent.getEventDescription());
					
					

					// cleanup/stop_search for listing reminders
					log(TN + "onGlobalSearchRetrieval, cleanupRemindrEvtListingSearch called");
					cleanupRemindrEvtListingSearch();
					
					// perform RMD query to get event metadata(evt name, start time, duration, ..etc)
					log(TN + "onGlobalSearchRetrieval, performRmdQueryFromPlannerDb called");
					performRmdQueryFromPlannerDb(xtvEvent);					
					
				}
			}
		} catch (GlobalSearchException e) {
			log(TN + "onGlobalSearchRetrieval, GlobalSearchException !!!!! = "
					+ e.getMessageId());
		}
		
		log(TN + "onGlobalSearchRetrieval, end");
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
										
										// read reminder metadata from file
										fileRemMetadataProp = new MetadataProperties();
										log(TN + "notifyMetadataResponse, readReminderMetadataFromFile called");
										int fRStatus = readReminderMetadataFromFile(fileRemMetadataProp);										
										if(fRStatus == 0){
											log(TN + "notifyMetadataResponse, readReminderMetadataFromFile SUCCESS fRStatus = " + fRStatus);
											gReadRemindrMetadataFromFileSuccess = true;											
										}else{
											log(TN + "notifyMetadataResponse, readReminderMetadataFromFile failed !!!!! fRStatus = " + fRStatus);
										}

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
	
	private void cleanupRemindrEvtListingSearch(){
		log(TN + "cleanupRemindrEvtListingSearch, start");
		
		try {			
			if(gsProvider != null){
				log(TN + "cleanupRemindrEvtListingSearch, gsProvider.stopSearch called");
				gsProvider.stopSearch();
				
				log(TN + "cleanupRemindrEvtListingSearch, gsProvider.dispose called");
				gsProvider.dispose();
			}

		} catch (GlobalSearchException e) {
			log(TN + "cleanupRemindrEvtListingSearch, GlobalSearchException for gsProvider.stopSearch = "
					+ e.getMessage());
			e.printStackTrace();
		}
		
		originFilters = null;
		gsFilter = null;
		sortCriteria = null;
		gsManager = null;
		gsProvider = null;
		gsResultList = null;
		dvrFilterArray = null;
		
		log(TN + "cleanupRemindrEvtListingSearch, end");
	}
	
	private void cleanUp(){
		log(TN + "cleanUp, start");
		
		// delete all existing reminders
		try {
			log(TN + "cleanUp, ReminderOperartion.deleteAllReminders called");
			ReminderOperartion.deleteAllReminders();
		} catch (InvalidParameterException e) {
			log(TN + "cleanUp, InvalidParameterException is occured !!!!! "
					+ e.getMessage());
			e.printStackTrace();
		} catch (BookingException e) {
			log(TN + "cleanUp, BookingException is occured !!!!! "
					+ e.getMessage());
			e.printStackTrace();
		}
		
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
		
		log(TN + "validation, gRemindrListEvtAvailable = " + gRemindrListEvtAvailable);
		log(TN + "validation, gRemindrListEvtName  = " + gRemindrListEvtName);
		log(TN + "validation, gReadRemindrMetadataFromFileSuccess = " + gReadRemindrMetadataFromFileSuccess);
		log(TN + "validation, gRemMetadataCompare  = " + gRemMetadataCompare);
				
		if((gRemindrListEvtAvailable == true) &&
			(gRemindrListEvtName != null) &&
			(gReadRemindrMetadataFromFileSuccess == true) &&
			(gRemMetadataCompare == true)){
			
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
