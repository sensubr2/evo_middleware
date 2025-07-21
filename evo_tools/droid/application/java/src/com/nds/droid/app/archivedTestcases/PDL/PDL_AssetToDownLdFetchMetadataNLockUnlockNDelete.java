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
 * 	 Task/Module Name 	:	 PDL
 * 	 File Name			:	 PDL_AssetToDownLdFetchMetadataNLockUnlockNDelete.java            
 * 	 Author				:	 Vijay R                  
 * 	 Date				:	 Aug 14, 2015           
 *****************************************************************************/
package com.nds.droid.app.testcases.PDL;


import java.util.Hashtable;

import com.nds.core.content.Content;
import com.nds.core.content.ContentOriginType;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.app.helper.Constants;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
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
import com.nds.epg.metadata.BaseContent;
import com.nds.epg.metadata.BaseOffer;
import com.nds.epg.metadata.ContentDelivery;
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
import com.nds.epg.session.PDLSettings;
import com.nds.epg.session.Session;
import com.nds.epg.session.SessionConfig;
import com.nds.epg.session.SessionException;
import com.nds.epg.session.SessionListener;
import com.nds.epg.session.SessionManager;
import com.nds.epg.session.SessionStatus;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.BookingCommitOptions;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.ContentStatus;
import com.nds.epg.xtvsi.DiskEvent;
import com.nds.epg.xtvsi.DiskStoreType;
import com.nds.epg.xtvsi.IPEvent;
import com.nds.epg.xtvsi.PDLEvent;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVManager;

/**
 * Title: 
 *  Test case to download PDL asset, fetch metadata from planner DB and delete downloaded PDL asset 
 * 
 * Steps:		
 *  1) Perform search to list PDL asset configured in droid.cfg file(asset configured as per Viasat CMDC server HE for automation)
 *  	(region_id, catalouge_id, currency and ca_system_id also configured in droid.cfg file)
 *  2) Perform RMD request to fetch offer_id
 *  3) Perform RMD request to fetch delivery_irl
 *  4) Perform RMD request to fetch synopsis
 *  5) Book pdl asset to be downloaded
 *  6) Perform search to list PDL downloaded asset
 *  7) Perfrom RMD request to fetch Asset_Name, Asset_Duration, Asset_Synopsis and Contant_Status from Planner DB
 *  8) Perform lock and unlock on downloaded asset
 *  9) Delete downloaded PDL asset  
 * 
 * Validation:
 *   - pdl search result should be success and should list configured pdl asset
 *   - RMD query for offer_ID should be success
 *   - RMD query for delivery_url should be success
 *   - RMD query for synopsis should be success
 *   - Booking of pdl asset and download should be success
 *   - search result for pdl downloaded shoule be success and should list pownladed pdl asset
 *   - Booked pdl asset name and downloaded asset name should match 
 *   - lock and unlock the downloaded asset   
 *   - deletion of pdl downloaded asset should be success
 *   - RMD query from planner DB of pdl downloaded  asset name, duration, synopsis and content status should be success
 *   
 */


public class PDL_AssetToDownLdFetchMetadataNLockUnlockNDelete extends TestCase implements GlobalSearchListener, SessionListener, MetadataRequestListener {

	private String TN = "PDL_AssetToDownLdFetchMetadataNLockUnlockNDelete, ";	
	
	private static final int MAX_RESULTS = 5;
	private static final int PAGE_SIZE = 5;
	
	// global search fields
	private ContentOriginFilter[] originFilters = null;
	private GlobalSearchFilter gsFilter;
	private SortCriteria sortCriteria;
	private GlobalSearchManager gsManger;
	private GlobalSearchProvider gsProvider;
	private GlobalSearchResultList gsResultList;	
	private DVRFilter[] dvrFilterArray = null;
	
	// metadata request fields for offer id
	private MetadataManager mMgr = null;
	private RequestInfo requestInfo;
	private Hashtable hashtable;
	private ParamBag paramBag;
	private MetadataRequest metadataRequest;
	private MetadataDescriptor metadataDescriptor;

	// pdl event booking fields
	private SessionManager sessionMangr = null;
	private BookingOptions bookingOptions = null;
	private XTVManager xtvManager = null;
	private SessionConfig sessionCfg = null;
	private PDLEvent pdlEvent = null;
	
	// global and validation fields
	private EventLocator gEventLoc;
	private IPEvent gIpEvent;
	private EventLocator gPdlDownloadedEventLoc;
	
	private String gPdlListEvent = null;
	private boolean gPdlListEventSuccess = false;	
	private long gOfferId;
	private boolean gOfferIdSuccess;	
	private String gDeliveryUrl;
	private boolean gDeliveryUrlSuccess;
	private String gSynopsis;
	private boolean gSynopsisSuccess;
	private boolean gNoExceptionInBookingFlow = false;
	private String gPdlDownloadedEvent = null;	
	private boolean gPdlDownloadedEventSuccess = false;	
	private boolean gPdlBookedNDownloadedAssetMatch = false;
	private String gAssetNameFromPlannerDb;
	private long gAssetDurationFromPlannerDb;
	private String gAssetSynopsisFromPlannerDb;
	private int gContentStatusFromPlannerDb;
	private boolean gPdlDownloadedAssetLock = false;
	private boolean gPdlDownloadedAssetUnlock = false;
	
		
	
	/*
	 * Below are the steps performed in init method
	 * 1) search for particular(configured in droid.cfg) PDL assets which is to be booked for download and destroy search.
	 *   Note: this configured pdl asset in droid.cfg file is as per the Viasat CMDC HE for automation and assuming this will not change 
	 * 2) Request offer_ID of searched pdl asset and destroy RMD request.
	 * 3) Request delivery_url of searched pdl asset and destroy RMD request.
	 * 4) Request synopsis of searched pdl asset which is used later for setting while booking and destroy RMD request.
	 */
	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = false;		
		log(TN + "init, start");
		
		if(PDLSuite.pdlliteSetupReady) {		
			log(TN + "init, pdlliteSetupReady");
		}else {
			log(TN + "init, pdlliteSetupReady not ready !!!!!");
		}		
		
		// perform search for PDL assets
		performSearchToListPdlAssets();
		
		status = true;
		log(TN + "init, end, status = " + status);
		
		// this wait time includes 
		// 1) search for PDL assets 
		// 2) RMD query for Offer ID 
		// 3) RMD query for delivery URL
		// 4) RMD query for synopsis which is used for setting while booking  
		stall(1 * 30 * 1000);
		
		return status;
	}

	/*
	 * Below are the steps performed in execute method
	 * 1) Book searched pdl asset for download.
	 *   - register for session listener
	 *   - set the required metadata which will be written in planner DB
	 *   - configure booking options
	 *   - add event for booking and commit booking
	 *   - configure the session, create session and start session
	 *   - wait for session listener callback notifications for download to complete 
	 * 2) once download is done, search for pdl downloaded asset and destroy search.
	 * 3) RMD query for pdl downloaded asset name, duration, synopsis and contant status, and destroy RMD request
	 * 4) lock and unlock pdl downloaded asset
	 * 5) delete the downloaded pdl asset 
	 */
	public void execute() {
		log(TN + "execute, start");	
		
		// book PDL asset to download		
		bookPdlEventToDownload(gIpEvent);
		
		// this wait time includes
		// 1) booked pdl asset to download
		// 2) search for downloaded pdl asset
		// 3) RMD query for pdl asset name, duration and synopsis from planner DB
		stall(4 * 60 * 1000);
		
		log(TN + "execute, end");		
	}

	/*
	 * Below are the steps performed in uninit method
	 * 1) validation
	 *   - pdl search result should be success and list configured pdl asset
	 *   - RMD query for offer_ID should be success
	 *   - RMD query for delivery_url should be success
	 *   - Booking of pdl asset and download should be success
	 *   - search result for pdl downloaded shoule be success and list pownladed pdl asset
	 *   - Booked pdl asset name and downloaded asset name should match    
	 *   - deletion of pdl downloaded asset should be success
	 *   - RMD query from planner DB of pdl downloaded  asset name, duration, synopsis and contant status should be success 
	 * 2) cleanup
	 *   - all cleanup calls should be success
	 *   - deregister the session listener
	 */
	public void unInit() {
		log(TN + "unInit, Entry");		
		validation();
		cleanup();
		log(TN + "unInit, end");
	}

	private void performSearchToListPdlAssets(){
		log(TN + "performSearchToListPdlAssets, start");
		
		// set origin filters
		originFilters = new ContentOriginFilter[1];
		setOriginFilterToListPdlAssets(originFilters);

		// set global search filters
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setGsFilterToListPdlAssets(gsFilter, originFilters);

		// set sort filters
		sortCriteria = new SortCriteria();
		setSortCriteria(sortCriteria);
		
		// perform search for listing PDL assets		
		performSearch(gsFilter, sortCriteria);
		
		log(TN + "performSearchToListPdlAssets, end");
	}
		
	private void setOriginFilterToListPdlAssets(ContentOriginFilter[] originFilters) {
		log(TN + "setOriginFilterToListPdlAssets, start");		

		int[] origins = new int[1];

		// set origin filters to list pdl assets
		originFilters[0] = ContentOriginFilter
				.getContentOriginFilter(SourceType.VOD);
		origins[0] = ContentOriginType.REMOTE_NETWORK;
		originFilters[0].setOrigin(origins);

		log(TN + "setOriginFilterToListPdlAssets, end");
	}

	private void setGsFilterToListPdlAssets(GlobalSearchFilter gsFilter,
			ContentOriginFilter[] originFilters) {
		log(TN + "setGsFilterToListPdlAssets, start");

		// set search filters
		gsFilter.setContentOriginFilters(originFilters);		
		gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL);
		gsFilter.setSource(SourceType.ALL);
		gsFilter.setSearchLanguage("eng");
		gsFilter.setRegionId(PDLSuite.regionID);
		gsFilter.setCatalogueId(PDLSuite.catalogueID);
		gsFilter.setClassificationId(PDLSuite.classificationID);			
		gsFilter.setTimeLimit(Constants.WAIT_TIME_6_SEC);
		gsFilter.setMaxResults(MAX_RESULTS);
		gsFilter.setThreshold(MAX_RESULTS);
		gsFilter.setSearchString(PDLSuite.assetName);		
		
		log(TN + "setGsFilterToListPdlAssets, end");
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
			gsManger = GlobalSearchManager.getInstance();
			gsProvider = gsManger.getGlobalSearchProvider(gsFilter,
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
	
	private void performRmdQueryToGetOfferID(){
		log(TN + "performRmdQueryToGetOfferID, start");
		log(TN + "performRmdQueryToGetOfferID, gEventLoc = " + gEventLoc);
		
		if (gEventLoc != null) {
			mMgr = MetadataManager.getInstance();
			requestInfo = mMgr.createRequestInfo();
			int[] paramArr = new int[1];
			hashtable = new Hashtable();

			log(TN + "performRmdQueryToGetOfferID, regionID = " + PDLSuite.regionID);
			log(TN + "performRmdQueryToGetOfferID, catalogueID = " + PDLSuite.catalogueID);			
			log(TN + "performRmdQueryToGetOfferID, currency = " + PDLSuite.currency);
			log(TN + "performRmdQueryToGetOfferID, ca_system_id = " + PDLSuite.caSystemID);

			hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
					PDLSuite.regionID);
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					new Integer(PDLSuite.catalogueID).toString());
			hashtable.put(new Integer(MetadataFilterTypes.CURRENCY),
					new String(PDLSuite.currency));
			hashtable.put(new Integer(MetadataFilterTypes.CA_SYSTEM_ID),
					new Long(PDLSuite.caSystemID));
			hashtable.put(new Integer(MetadataFilterTypes.LOCATOR),
					gEventLoc);

			try {
				log(TN + "performRmdQueryToGetOfferID, setRequestData called");
				requestInfo.setRequestData(RequestInfo.CONTENT_OFFER_LIST, hashtable);
			
				paramArr[0] = MetadataPropertyType.PROPERTY_BASE_OFFER;

				log(TN + "performRmdQueryToGetOfferID, createParamBag called");
				paramBag = mMgr.createParamBag(paramArr);

				log(TN + "performRmdQueryToGetOfferID, createMetadataRequest called");
				metadataRequest = mMgr.createMetadataRequest(requestInfo, paramBag);
				
				log(TN + "performRmdQueryToGetOfferID, registerMetadataRequestListener called");
				metadataRequest.registerMetadataRequestListener(this);				
				
				log(TN + "performRmdQueryToGetOfferID, metadataRequest.send called >>>>>>>>>>>>>>>>>>>>>>>");
				metadataRequest.send();	
				
			} catch (IllegalArgumentException e) {
				log(TN + "performRmdQueryToGetOfferID, !!!!! IllegalArgumentException = "
						+ e.getMessage());
			} catch (MetadataException e) {
				log(TN + "performRmdQueryToGetOfferID, !!!!! MetadataException = " + e.getMessageId());
			}			

		} else {
			log(TN + "performRmdQueryToGetOfferID, event locatore is null !!!!!");
		}

		log(TN + "performRmdQueryToGetOfferID, end");		
	}
	
	private void performRmdQueryToGetContentUrl(){
		log(TN + "performRmdQueryToGetContentUrl, start");
		log(TN + "performRmdQueryToGetContentUrl, gOfferId = " + gOfferId);
		log(TN + "performRmdQueryToGetContentUrl, gEventLoc = " + gEventLoc);
		
		if (gEventLoc != null)	{
			mMgr = MetadataManager.getInstance();
			requestInfo = mMgr.createRequestInfo();
			int[] paramArr = new int[1];
			hashtable = new Hashtable();

			log(TN + "performRmdQueryToGetContentUrl, regionID = " + PDLSuite.regionID);
			log(TN + "performRmdQueryToGetContentUrl, catalogueID = " + PDLSuite.catalogueID);			
			log(TN + "performRmdQueryToGetContentUrl, currency = " + PDLSuite.currency);
			log(TN + "performRmdQueryToGetContentUrl, ca_system_id = " + PDLSuite.caSystemID);			

			hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
					PDLSuite.regionID);
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					new Integer(PDLSuite.catalogueID).toString());			
			hashtable.put(new Integer(MetadataFilterTypes.CURRENCY),
					new String(PDLSuite.currency));
			hashtable.put(new Integer(MetadataFilterTypes.CA_SYSTEM_ID),
					new Long(PDLSuite.caSystemID));
			hashtable.put(new Integer(MetadataFilterTypes.LOCATOR),
					gEventLoc);
			hashtable.put(new Integer(MetadataFilterTypes.OFFER_ID), new Long(
					gOfferId));
			
			try {
				log(TN + "performRmdQueryToGetContentUrl, setRequestData called");
				requestInfo.setRequestData(RequestInfo.CONTENT_DELIVERY, hashtable);
	
				paramArr[0] = MetadataPropertyType.PROPERTY_CONTENT_URI;

				log(TN + "performRmdQueryToGetContentUrl, createParamBag called");
				paramBag = mMgr.createParamBag(paramArr);

				log(TN + "performRmdQueryToGetContentUrl, createMetadataRequest called");
				metadataRequest = mMgr.createMetadataRequest(requestInfo, paramBag);
				
				log(TN + "performRmdQueryToGetContentUrl, registerMetadataRequestListener called");
				metadataRequest.registerMetadataRequestListener(this);
				
				log(TN + "performRmdQueryToGetContentUrl, metadataRequest.send called >>>>>>>>>>>>>>>>>>>>>>>");
				metadataRequest.send();

			} catch (IllegalArgumentException e) {
				log(TN + "performRmdQueryToGetContentUrl, !!!!! IllegalArgumentException = "
						+ e.getMessage());
			} catch (MetadataException e) {
				log(TN + "performRmdQueryToGetContentUrl, !!!!! MetadataException = " + e.getMessageId());
			}			

		} else {
			log(TN + "performRmdQueryToGetContentUrl, event locatore is null !!!!!");
		}

		log(TN + "performRmdQueryToGetContentUrl, end");
	}

	private void performRmdQueryToGetSynopsis(){
		log(TN + "performRmdQueryToGetSynopsis, start");		
		log(TN + "performRmdQueryToGetSynopsis, gEventLoc = " + gEventLoc);
		
		if (gEventLoc != null)	{
			mMgr = MetadataManager.getInstance();
			requestInfo = mMgr.createRequestInfo();
			int[] paramArr = new int[2];

			hashtable = new Hashtable();

			hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
					PDLSuite.regionID);
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					new Integer(PDLSuite.catalogueID).toString());
			hashtable.put(new Integer(MetadataFilterTypes.CURRENCY),
					new String(PDLSuite.currency));
			hashtable.put(new Integer(MetadataFilterTypes.CA_SYSTEM_ID),
					new Long(PDLSuite.caSystemID));
			hashtable.put(new Integer(MetadataFilterTypes.LOCATOR),
					gEventLoc);

			try {
				log(TN + "performRmdQueryToGetSynopsis, setRequestData called");
				requestInfo
						.setRequestData(RequestInfo.CONTENT_DETAIL, hashtable);
				
				paramArr[0] = MetadataPropertyType.PROPERTY_SYNOPSIS;
				paramArr[1] = MetadataPropertyType.PROPERTY_SHORT_SYNOPSIS;

				log(TN + "performRmdQueryToGetSynopsis, createParamBag called");
				paramBag = mMgr.createParamBag(paramArr);
				
				log(TN + "performRmdQueryToGetSynopsis, createMetadataRequest called");
				metadataRequest = mMgr.createMetadataRequest(requestInfo, paramBag);
				
				log(TN + "performRmdQueryToGetSynopsis, registerMetadataRequestListener called");
				metadataRequest.registerMetadataRequestListener(this);
				
				log(TN + "performRmdQueryToGetSynopsis, metadataRequest.send called >>>>>>>>>>>>>>>>>>>>>>>");
				metadataRequest.send();

			} catch (IllegalArgumentException e) {
				log(TN + "performRmdQueryToGetSynopsis, !!!!! IllegalArgumentException = "
						+ e.getMessage());
			} catch (MetadataException e) {
				log(TN + "performRmdQueryToGetSynopsis, !!!!! MetadataException = " + e.getMessageId());
			}			

		} else {
			log(TN + "performRmdQueryToGetSynopsis, event locatore is null !!!!!");
		}

		log(TN + "performRmdQueryToGetSynopsis, end");
	}
	
	private void performRmdQueryFromPlannerDb(){
		log(TN + "performRmdQueryFromPlannerDb, start");		
		log(TN + "performRmdQueryFromPlannerDb, gPdlDownloadedEventLoc = " + gPdlDownloadedEventLoc);
		
		if (gPdlDownloadedEventLoc != null)	{
			mMgr = MetadataManager.getInstance();
			requestInfo = mMgr.createRequestInfo();
			int[] paramArr = new int[3];

			hashtable = new Hashtable();

			hashtable.put(new Integer(MetadataFilterTypes.LOCATOR),
					gPdlDownloadedEventLoc);
			hashtable.put(new Integer(MetadataFilterTypes.LANGUAGE),
					"swe");

			try {
				
				log(TN + "performRmdQueryFromPlannerDb, setRequestData called");
				requestInfo
						.setRequestData(RequestInfo.CONTENT_DETAIL, hashtable);
				
				paramArr[0] = MetadataPropertyType.PROPERTY_BASE_CONTENT;
				paramArr[1] = MetadataPropertyType.PROPERTY_CONTENT_STATUS;
				paramArr[2] = MetadataPropertyType.PROPERTY_SYNOPSIS;				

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
			log(TN + "performRmdQueryFromPlannerDb, pdlDownloadedEventLoc is null !!!!!");
		}

		log(TN + "performRmdQueryFromPlannerDb, end");
	}
	
	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		log(TN + "onGlobalSearchClose, start, status = " + status);		
		
		if(status == SearchStatus.DISPOSE_SUCCESS) {
			log(TN + "onGlobalSearchClose, Search DISPOSE_SUCCESS");			
		}
		
		log(TN + "onGlobalSearchClose, end");
	}
	
	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		log(TN + "onGlobalSearchError, start, status = " + status);		
	}
	
	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		log(TN + "onGlobalSearchExpand, start, status = " + status);		
	}
	
	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		SearchResultItem gsResult;
		
		log(TN + "onGlobalSearchRetrieval, start, status = " + status);
		
		try {
			gsResultList = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			log(TN + "onGlobalSearchRetrieval, !!!!! GlobalSearchException on getSearchResultList, id = "
					+ e.getMessageId());
		}
		log(TN + "onGlobalSearchRetrieval, gsResultList.size = "
				+ gsResultList.size());
		if ((gsResultList != null) && (gsResultList.size() > 0)) {
	
			for (int i = 0; i < gsResultList.size(); i++) {
				gsResult = (SearchResultItem) gsResultList.elementAt(i);				
				
				if(gsResult != null) {					
					Content content = gsResult.getContent();

					if (content != null) {
						// enable below log on failure to debug
						//log(TN + "onGlobalSearchRetrieval, Content Source = " + content.getSource());

						switch (content.getSource()) {

							case ContentSourceType.TYPE_VOD:																			
								IPEvent event = (IPEvent) content;		
								
								log(TN + "onGlobalSearchRetrieval, <<<<<<< list of PDL assets >>>>>>>");
								
								if ((null != event.getEventName()) && (null != event.getEventLocator())) {
									
									gPdlListEvent = event.getEventName(); // used for validation
									gPdlListEventSuccess = true; // used for validation
									
									gIpEvent = event; // later used for booking  
									gEventLoc = event.getEventLocator(); // later used for booking
									
									log(TN + "onGlobalSearchRetrieval, IP event name[" + i + "] = " + event.getEventName());
									log(TN + "onGlobalSearchRetrieval, IP event duration = " + event.getEventDuration());
									log(TN + "onGlobalSearchRetrieval, IP event locator[" + i + "] = " + event.getEventLocator());								
									log(TN + "onGlobalSearchRetrieval, IP gEventLoc = " + gEventLoc);				

									log(TN + "onGlobalSearchRetrieval, cleanupPdlListingSearch called");
									cleanupPdlListingSearch();
									
									//perform rmd query for offer if from base offer
									log(TN + "onGlobalSearchRetrieval, performRmdQueryToGetOfferID called");
									performRmdQueryToGetOfferID();
									
								}else{
									log(TN + "onGlobalSearchRetrieval, event name or locator is null !!!!!");
								}					
								
								break;
	
							case ContentSourceType.TYPE_DOWNLOADED:							
									PDLEvent pdlEvent = (PDLEvent) content;
									
									log(TN + "onGlobalSearchRetrieval, <<<<<<< list of PDL downloaded assets >>>>>>>");
									
									if(pdlEvent.getName() != null) {
										log(TN + "onGlobalSearchRetrieval, pdl downloaded event name = "
												+ pdlEvent.getName());
										
										gPdlDownloadedEvent  = pdlEvent.getName(); // used for validation
										gPdlDownloadedEventSuccess = true; // used for validation										
										gPdlDownloadedEventLoc = pdlEvent.getEventLocator(); // used later for RMD query from planner DB(synopsis, content status)														
										
										if(gPdlListEvent == gPdlDownloadedEvent){
											log(TN + "onGlobalSearchRetrieval, <<<<<<< PDL booked and Downloaded asset name matched >>>>>>>");
											gPdlBookedNDownloadedAssetMatch = true;
										}else{
											log(TN + "onGlobalSearchRetrieval, PDL booked and Downloaded asset name miss match !!!!!");
										}
									}else{
										log(TN + "onGlobalSearchRetrieval, pdl downloaded event name is null !!!!!");
									}
									
									// cleanup search done for pdl downloaded list
									log(TN + "onGlobalSearchRetrieval, cleanupPdlDownloadedListingSearch called");
									cleanupPdlDownloadedListingSearch();
									
									// get metadata of downloaded asset
									log(TN + "onGlobalSearchRetrieval, performRmdQueryFromPlannerDb called");
									log(TN + "onGlobalSearchRetrieval, performRmdQueryFromPlannerDb gPdlDownloadedEventLoc = " + gPdlDownloadedEventLoc);
									performRmdQueryFromPlannerDb();

								break;
								
							default:
								log(TN + "onGlobalSearchRetrieval, default case !!!!!");
								break;
						}
					}
				}else {
					log(TN + "onGlobalSearchRetrieval, NULL gsResult !!!!!");
				}				
			}
		}else{
			log(TN + "onGlobalSearchRetrieval, gsResultList is null OR gsResultList.size() is ZERO !!!!!");
		}
		
		log(TN + "onGlobalSearchRetrieval, end");
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		log(TN + "onGlobalSearchStart start, status = " + status);		

		if(status == SearchStatus.INITIATED) {
			log(TN + "onGlobalSearchStart, Search INITIATED");
		}
		
		if(status == SearchStatus.IN_PROGRESS) {
			log(TN + "onGlobalSearchStart, Search IN_PROGRESS");
		}
		
		if (status == SearchStatus.COMPLETED) {
			log(TN	+ "onGlobalSearchStart, Search COMPLETED <<<<<<<<<<<<<<<<<<<<<<<<<<");			

			try {
				int totalResultCount = 0;
				totalResultCount = globalSearchProvider.getResultCount();
				log(TN + "onGlobalSearchStart, totalResultCount = "
								+ totalResultCount);

				if (totalResultCount > 0) {					

					RetrievalConfig retrievalConfig = new RetrievalConfig();
					retrievalConfig.setSize(PAGE_SIZE);
					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

					log(TN + "onGlobalSearchStart, retrievePage called");	
					globalSearchProvider.retrievePage(retrievalConfig);					
				} else {
					log(TN + "onGlobalSearchStart, ZERO result count !!!!!");
					
					// search stop incase of result = 0			
					log(TN + "onGlobalSearchRetrieval, stopSearch called on ZERO result count !!!!!!!!!!!!!");
					gsProvider.stopSearch();
				}			
			} catch (GlobalSearchException e) {
				log(TN + "onGlobalSearchStart, !!!!! GlobalSearchException on getResultCount or retrievePage "
								+ e.getMessageId() + " message " + e.getMessage());
				e.printStackTrace();
			} catch (IllegalArgumentException e) {
				log(TN + "onGlobalSearchStart, !!!!! IllegalArgumentException on retrievePage "
								+ e.getMessage());
				e.printStackTrace();
			}
		}
		
		log(TN + "onGlobalSearchStart end");
	}
	
	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {

		log(TN + "onGlobalSearchStop, start status = " + status);
		
		if(status == SearchStatus.STOP_SUCCESS) {
			log(TN + "onGlobalSearchStop, Search STOP_SUCCESS");
		}
		
		if(status == SearchStatus.STOP_FAILED) {
			log(TN + "onGlobalSearchStop, Search STOP_FAILED");
		}
		
		try {
			log(TN + "onGlobalSearchStop, gsProvider.dispose called");
			gsProvider.dispose();					
		} catch (GlobalSearchException e) {
			log(TN + "onGlobalSearchStop, GlobalSearchException for gsProvider.dispose = "
					+ e.getMessage());
			e.printStackTrace();
		}
		
		log(TN + "onGlobalSearchStop, end");		
	}

	private void bookPdlEventToDownload(IPEvent event){
		log(TN + "bookPdlEventToDownload, start");
		
		sessionMangr = SessionManager.getInstance();
		PDLSettings pdlSettings = null;
		
		// get PDL settings
		try {
			log(TN + "bookPdlEventToDownload, getPDLSettings called");
			pdlSettings = sessionMangr.getPDLSettings();
			
			log(TN + "bookPdlEventToDownload, pdlSettings.getMode = " + pdlSettings.getMode());
			
			if(pdlSettings.getMode() == PDLSettings.MODE_AUTOMATIC){
				log(TN + "bookPdlEventToDownload, PDLSettings mode is MODE_AUTOMATIC");
			}
			
			if(pdlSettings.getMode() == PDLSettings.MODE_MANUAL){
				log(TN + "bookPdlEventToDownload, PDLSettings mode is MODE_MANUAL");
			}			
		} catch (SessionException e2) {
			log(TN + "bookPdlEventToDownload, !!!!! SessionException on getPDLSettings, msg = " + e2.getMessage());
			e2.printStackTrace();
		}
		
		
		
		try {
			// set few properties which will be set in planner DB
			
			// register for session listener
			log(TN + "bookPdlEventToDownload, registerSessionListener called");
			sessionMangr.registerSessionListener(this);
			
			// set delivery URL
			log(TN + "bookPdlEventToDownload, setEventURL called, URL = " + gDeliveryUrl);
			event.setEventURL(gDeliveryUrl);
			
			// set catalogueID
			log(TN + "bookPdlEventToDownload, setEventCatalogID called, catalogueID = " + PDLSuite.catalogueID);
			event.setEventCatalogID(PDLSuite.catalogueID);
			
			// set synopsis
			log(TN + "bookPdlEventToDownload, setEventDescription called, gSynopsis = " + gSynopsis);
			event.setEventDescription(gSynopsis);			
			
			
			
			// set booking option and add event for booking
			bookingOptions = BookingOptions.getBookingOptions();
			xtvManager = XTVManager.getInstance();
			EventLocator xtvEvtLoc = null;
			
			log(TN + "bookPdlEventToDownload, setting booking options");
	        bookingOptions.setProgressivePlaybackOption(true);
	        bookingOptions.setBookingType(BookingType.CONTENT_DOWNLOAD);
	        bookingOptions.setOfferType(BookingOptions.PURCHASED_OFFER_TYPE_NONE);
	        
			log(TN + "bookPdlEventToDownload, ip event name = " + event.getEventName());
			log(TN + "bookPdlEventToDownload, ip event duration = " + event.getEventDuration());
			log(TN + "bookPdlEventToDownload, iP event descriptor = " + event.getEventDescription());
			log(TN + "bookPdlEventToDownload, iP event rating = " + event.getEventRating());
			
			
			log(TN + "bookPdlEventToDownload, xtvManager.addEventBooking called");			
			xtvEvtLoc = xtvManager.addEventBooking(event, bookingOptions);			
			
			log(TN + "bookPdlEventToDownload, addEventBooking, xtvEvtLoc = " + xtvEvtLoc);
			
			log(TN + "bookPdlEventToDownload, xtvManager.getXTVEvent called");
			pdlEvent = (PDLEvent) xtvManager.getXTVEvent(xtvEvtLoc);
			
			log(TN + "bookPdlEventToDownload, PDL event name = "+pdlEvent.getName());
			log(TN + "bookPdlEventToDownload, PDL event duration = " + pdlEvent.getEventDuration());
			log(TN + "bookPdlEventToDownload, PDL event descriptor = " + pdlEvent.getEventDescription());
			log(TN + "bookPdlEventToDownload, PDL event rating = " + pdlEvent.getEventRating());
			
			log(TN + "bookPdlEventToDownload, xtvManager.commitEventBooking called");
			xtvManager.commitEventBooking(pdlEvent.getEventLocator(), BookingCommitOptions.IGNORE_DISK_CONFLICT);
			
			
			
			// configure session
			sessionCfg = SessionConfig.getSessionConfig();
			
			if(sessionCfg != null){
				log(TN + "bookPdlEventToDownload, setStartType called");
				sessionCfg.setStartType(SessionConfig.START_TYPE_IMMEDIATE);				
			}else{
				log(TN + "bookPdlEventToDownload, sessionCfg is null !!!!!");
			}
			
			// queue option
			log(TN + "bookPdlEventToDownload, setQueueOption called");
			sessionCfg.setQueueOption(SessionConfig.QUEUE_OPTION_ADD_TO_TOP);
			
			log(TN + "bookPdlEventToDownload, setXTVEventLocator called");
			sessionCfg.setXTVEventLocator( (XTVEventLocator) pdlEvent.getEventLocator());
			
			// create and start session		
			log(TN + "bookPdlEventToDownload, createSession called >>>>>>>>>>>>>>>>>>>>");
			Session session = sessionMangr.createSession(sessionCfg);
			
			if(session != null){
				log(TN + "bookPdlEventToDownload, session.start called >>>>>>>>>>>>>>>>>>>>>>");
				session.start(Session.START_OPTION_START_NOW);
			}else{
				log(TN + "bookPdlEventToDownload, createSession returned with NULL session !!!!!");
			}
		} catch (InvalidParameterException e) {
			log(TN + "bookPdlEventToDownload, !!!!! InvalidParameterException = " + e.getMessage());
			e.printStackTrace();
		} catch (BookingException e) {
			log(TN + "bookPdlEventToDownload, !!!!! BookingException = " + e.getMessage());
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			log(TN + "bookPdlEventToDownload, !!!!! IllegalArgumentException = " + e.getMessage());
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			log(TN + "bookPdlEventToDownload, !!!!! InvalidLocatorException = " + e.getMessage());
			e.printStackTrace();
		} catch (SessionException e) {
			log(TN + "bookPdlEventToDownload, !!!!! SessionException = " + e.getMessage());
			e.printStackTrace();
		}	
		
		gNoExceptionInBookingFlow  = true;
		
		log(TN + "bookPdlEventToDownload, end");
	}

	private void validation(){
		log(TN + "validation, start");
		
		log(TN + "validation, gPdlListEventSuccess = "
				+ gPdlListEventSuccess);
		log(TN + "validation, gPdlListEvent = "
				+ gPdlListEvent);
		log(TN + "validation, gOfferIdSuccess = "
				+ gOfferIdSuccess);
		log(TN + "validation, gOfferId = "
				+ gOfferId);
		log(TN + "validation, gDeliveryUrlSuccess = "
				+ gDeliveryUrlSuccess);	
		log(TN + "validation, gDeliveryUrl = "
				+ gDeliveryUrl);
		log(TN + "validation, gNoExceptionInBookingFlow = "
				+ gNoExceptionInBookingFlow);
		log(TN + "validation, gPdlDownloadedEventSuccess = "
				+ gPdlDownloadedEventSuccess);	
		log(TN + "validation, gPdlDownloadedEvent = "
				+ gPdlDownloadedEvent);
		log(TN + "validation, gPdlBookedNDownloadedAssetMatch = "
				+ gPdlBookedNDownloadedAssetMatch);		
		log(TN + "validation, gAssetNameFromPlannerDb = "
				+ gAssetNameFromPlannerDb);
		log(TN + "validation, gAssetDurationFromPlannerDb = "
				+ gAssetDurationFromPlannerDb);
		log(TN + "validation, gAssetSynopsisFromPlannerDb = "
				+ gAssetSynopsisFromPlannerDb);
		log(TN + "validation, gPdlDownloadedAssetLock = "
				+ gPdlDownloadedAssetLock);
		log(TN + "validation, gPdlDownloadedAssetUnlock = "
				+ gPdlDownloadedAssetUnlock);
		log(TN + "validation, gContentStatusFromPlannerDb = "
				+ gContentStatusFromPlannerDb);
		if(gContentStatusFromPlannerDb == ContentStatus.COMPLETE){
			log(TN + "validation, ContentStatus.COMPLETE");
		}

		if ((gPdlListEventSuccess == true) && 
				(gOfferIdSuccess == true)	&& 
				(gDeliveryUrlSuccess ==true) &&
				(gNoExceptionInBookingFlow == true) &&
				(gPdlDownloadedEventSuccess == true) && 
				(gPdlBookedNDownloadedAssetMatch == true) &&
				(gAssetNameFromPlannerDb != null) &&
				(gAssetDurationFromPlannerDb != 0) &&
				(gAssetSynopsisFromPlannerDb != null) &&
				(gPdlDownloadedAssetLock == true) &&
				(gPdlDownloadedAssetUnlock == true) &&
				(gContentStatusFromPlannerDb == ContentStatus.COMPLETE)) {			
			log(TN + "validation, Test case PASS");
			setResult(PASS);
		} else {
			log(TN + "validation, Test case FAIL");
			setResult(FAIL);
		}

		log(TN + "validation, end");
	}

	private void cleanup(){
		log(TN + "cleanup, start");		

		cleanupPdlListingSearch();
		
		cleanupRmdOfferIDQuery();
		
		cleanupRmdDeliveryURLQuery();
		
		cleanupRmdSynopsisQuery();
		
		cleanupPdlDownloadedListingSearch();
		
		cleanupRmdBasecontentAndContentStatusQuery();
		
		deletePdlDownloadedAsset();
		
		cleanupDeregisterSessListener();		
		
		System.gc();
		
		log(TN + "cleanup, end");		
	}

	private void cleanupSearch(){
		log(TN + "cleanupSearch, start");
		
		if (gsProvider != null) {
			try {
				log(TN + "cleanupSearch, gsProvider.dispose called");
				gsProvider.dispose();
			} catch (GlobalSearchException e) {
				log(TN + "cleanupSearch, !!!!! GlobalSearchException on dispose = "
						+ e.getMessageId());
			}
		}
		
		gsFilter = null;
		sortCriteria = null;
		gsManger = null;
		gsProvider = null;
		gsResultList = null;
		originFilters = null;		
	
		System.gc();
		
		log(TN + "cleanupSearch, end");
	}
	
	private void cleanupPdlListingSearch() {
		log(TN + "cleanupPdlListingSearch, start");
		
		cleanupSearch();
		
		log(TN + "cleanupPdlListingSearch, end");
	}
	
	private void cleanupPdlDownloadedListingSearch(){
		log(TN + "cleanupPdlDownloadedListingSearch, start");
		
		cleanupSearch();
		dvrFilterArray = null;
		
		log(TN + "cleanupPdlDownloadedListingSearch, end");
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
	
	private void cleanupRmdOfferIDQuery() {
		log(TN + "cleanupRmdOfferIDQuery, start");
		
		cleanupRmdQuery();
		
		log(TN + "cleanupRmdOfferIDQuery, end");
	}

	private void cleanupRmdDeliveryURLQuery() {
		log(TN + "cleanupRmdDeliveryURLQuery, start");

		cleanupRmdQuery();
		
		log(TN + "cleanupRmdDeliveryURLQuery, end");
	}

	private void cleanupRmdSynopsisQuery() {
		log(TN + "cleanupRmdSynopsisQuery, start");

		cleanupRmdQuery();
		
		log(TN + "cleanupRmdSynopsisQuery, end");
	}
	
	private void cleanupRmdBasecontentAndContentStatusQuery() {
		log(TN + "cleanupRmdBasecontentAndContentStatusQuery, start");

		cleanupRmdQuery();
		
		log(TN + "cleanupRmdBasecontentAndContentStatusQuery, end");
	}
		
	private void cleanupDeregisterSessListener(){
		log(TN + "cleanupDeregisterSessListener, end");
		
		// de-register session status listener
		if(sessionMangr != null){
			try {
				log(TN + "cleanupDeregisterSessListener, deregisterSessionListener called");
				sessionMangr.deregisterSessionListener(this);
			} catch (InvalidParameterException e) {
				log(TN + "cleanupDeregisterSessListener, !!!!! InvalidParameterException on deregisterSessionListener  = " + e.getMessage());
				e.printStackTrace();
			}
		}
	
		sessionMangr = null;
		xtvManager = null;
		bookingOptions = null;
		sessionCfg = null;
		
		log(TN + "cleanupDeregisterSessListener, end");
	}
	
	private void performSearchToListPdlDownloadedAsset(){
		log(TN + "performSearchToListPdlDownloadedAsset, start");
		
		// set origin filters
		originFilters = new ContentOriginFilter[1];
		setOriginFilterToListPdlDownloadedAssets(originFilters);
		
		// set dvr filters
		dvrFilterArray = new DVRFilter[1];
		setDvrFilters(dvrFilterArray);

		// set global search filters
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setGsFilterToListPdlDownloadedAssets(gsFilter, originFilters, dvrFilterArray);

		// set sort filters
		sortCriteria = new SortCriteria();
		setSortCriteria(sortCriteria);
		
		// perform search for listing PDL assets		
		performSearch(gsFilter, sortCriteria);
		
		log(TN + "performSearchToListPdlDownloadedAsset, end");
	}
	
	private void setOriginFilterToListPdlDownloadedAssets(ContentOriginFilter[] originFilters) {
		log(TN + "setOriginFilterToListPdlDownloadedAssets, start");
	
		int[] origins = new int[1];

		// set origin filters to list pdl downloaded assets
		originFilters[0] = ContentOriginFilter
				.getContentOriginFilter(SourceType.RECORDED);
		origins[0] = ContentOriginType.LOCAL;
		originFilters[0].setOrigin(origins);

		log(TN + "setOriginFilterToListPdlDownloadedAssets, end");
	}

	private void setDvrFilters(DVRFilter[] dvrFilterArray){
		log(TN + "setDvrFilters, start");
				
		dvrFilterArray[0] = DVRFilter.getDVRFilter();
		dvrFilterArray[0]
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_DOWNLOAD);
		dvrFilterArray[0]
				.setEventStatus(ContentFilterConstants.EVENT_STATUS_DOWNLOADED_MASK);
		dvrFilterArray[0]
				.setClassificationType(ContentFilterConstants.CONTENT_CLASSIFICATION_FILTER_MASK_REGULAR);
		
		log(TN + "setDvrFilters, end");
	}
	
	private void setGsFilterToListPdlDownloadedAssets(GlobalSearchFilter gsFilter,
			ContentOriginFilter[] originFilters, DVRFilter[] dvrFilters) {
		log(TN + "setGsFilterToListPdlDownloadedAssets, start");

		// set search filters
		gsFilter.setContentOriginFilters(originFilters);
		gsFilter.setDVRFilters(dvrFilters);		
		gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL);
		gsFilter.setSource(SourceType.ALL);
		gsFilter.setSearchLanguage("eng");		
		gsFilter.setTimeLimit(Constants.WAIT_TIME_6_SEC);
		gsFilter.setMaxResults(MAX_RESULTS);
		gsFilter.setThreshold(MAX_RESULTS);
		
		log(TN + "setGsFilterToListPdlDownloadedAssets, end");
	}
	
	private void deletePdlDownloadedAsset() {
		
		log(TN + "deletePdlDownloadedAsset, start");
		
		if(xtvManager != null) {
			try {
				log(TN + "deletePdlDownloadedAsset, cancelXTVEvent called");
				xtvManager.cancelXTVEvent(pdlEvent.getEventLocator(), CancelOption.DELETE);
			} catch (InvalidParameterException e) {
				log(TN + "deletePdlDownloadedAsset, !!!!! InvalidParameterException on cancelXTVEvent  = " + e.getMessage());
				e.printStackTrace();
			} catch (BookingException e) {
				log(TN + "deletePdlDownloadedAsset, !!!!! BookingException on cancelXTVEvent = " + e.getMessage());
				e.printStackTrace();
			}			
		}else{
			log(TN + "deletePdlDownloadedAsset, xtvManager is null !!!!!");
		}
		
		log(TN + "deletePdlDownloadedAsset, end");
	}
	
	private void processLock() {
		log(TN + "processLock, start");
		int diskStoreType = -1;
		DiskEvent diskEvent = (DiskEvent) pdlEvent;
		log(TN + "processLock, diskEvent = " + diskEvent.getName());
		try {
			diskStoreType = diskEvent.getEventDiskStoreType();
			log(TN + "processLock, diskStoreType = " + diskStoreType);
			// check for the event is not in lock state
			if (diskStoreType == DiskStoreType.NON_RESIDENT) {
				// set the download event to lock state
				diskEvent.setEventDiskStoreType(DiskStoreType.RESIDENT);
				gPdlDownloadedAssetLock = true;// used for validation
			}
		} catch (BookingException e) {
			log(TN + "BookingException Message = " + e.getMessage());
			e.printStackTrace();
		}
		log(TN + "processLock, end");
	}
	
	private void processUnLock() {
		log(TN + "processUnLock, start");
		int diskStoreType = -1;
		DiskEvent diskEvent = (DiskEvent) pdlEvent;
		log(TN + "processUnLock, diskEvent = " + diskEvent.getName());
		try {
			diskStoreType = diskEvent.getEventDiskStoreType();
			log(TN + "processUnLock, diskStoreType = " + diskStoreType);
			// check for the event is in lock state
			if (diskStoreType == DiskStoreType.RESIDENT) {
				// set the download event to Unlock state
				diskEvent.setEventDiskStoreType(DiskStoreType.NON_RESIDENT);
				gPdlDownloadedAssetUnlock = true;// used for validation
			}
		} catch (BookingException e) {
			log(TN + "BookingException Message = " + e.getMessage());
			e.printStackTrace();
		}
		log(TN + "processUnLock, end");
	}
	
	private void getOfferIdMetadata(MetadataDescriptor metadataDescriptor){
		BaseOffer baseOffer = null;
		
		log(TN + "getOfferIdMetadata, start");		

		try {
			baseOffer = (BaseOffer) metadataDescriptor
					.getProperty(MetadataPropertyType.PROPERTY_BASE_OFFER);
			gOfferId = baseOffer.getOfferId(); // used later for getting delivery_url for booking
			gOfferIdSuccess = true;
			
			if ((gOfferId != 0)) {											
				log(TN + "getOfferIdMetadata, getOfferId = " + baseOffer.getOfferId() + ", gOfferId = " + gOfferId);
				
				// call offer id rmd query dispose here
				log(TN + "getOfferIdMetadata, cleanupRmdOfferIDQuery called");
				cleanupRmdOfferIDQuery();
				
				//perform rmd query for content url PROPERTY_CONTENT_URI for offerId received
				log(TN + "getOfferIdMetadata, performRmdQueryToGetContentUrl called");
				performRmdQueryToGetContentUrl();
			}
		} catch (IllegalArgumentException e) {
			log(TN + "IllegalArgumentException on getProperty for base offer !!!!! = " + e.getMessage());
			e.printStackTrace();
		} catch (MetadataException e) {
			log(TN + "MetadataException on getProperty for base offer !!!!! = " + e.getMessageId());
			e.printStackTrace();
		}
			
		log(TN + "getOfferIdMetadata, end");
	}
	
	private void getDeliveryUrlMetadata(MetadataDescriptor metadataDescriptor){
		ContentDelivery deliveryList = null;
		
		log(TN + "getDeliveryUrlMetadata, start");		

		try {
			deliveryList = (ContentDelivery) metadataDescriptor
					.getProperty(MetadataPropertyType.PROPERTY_CONTENT_INSTANCE_DELIVERY);
		
			if (deliveryList != null) {
				log(TN + "getDeliveryUrlMetadata, deliveryList.getDeliveryType = "
								+ deliveryList.getDeliveryType());
				gDeliveryUrl = deliveryList.getUri(); // used later for booking
				gDeliveryUrlSuccess = true;
				
				log(TN + "getDeliveryUrlMetadata, deliveryList getUri = "
						+ deliveryList.getUri() + ", gDeliveryUrl = " + gDeliveryUrl);
				
				// call delivery URL rmd query dispose here
				log(TN + "getDeliveryUrlMetadata, cleanupRmdDeliveryURLQuery called");
				cleanupRmdDeliveryURLQuery();
				
				//perform rmd query for synopsis and short synopsis
				log(TN + "getDeliveryUrlMetadata, performRmdQueryToGetSynopsis called");
				performRmdQueryToGetSynopsis();
				
			} else {
				log(TN + "getDeliveryUrlMetadata, deliveryList is null !!!!!");
			}
		} catch (IllegalArgumentException e) {
			log(TN + "IllegalArgumentException on getProperty for delivery url !!!!! = " + e.getMessage());
			e.printStackTrace();
		} catch (MetadataException e) {
			log(TN + "MetadataException on getProperty for delivery url !!!!! = " + e.getMessageId());
			e.printStackTrace();
		}
	
		log(TN + "getDeliveryUrlMetadata, end");
	}
	
	private void getBaseContentMetadata(MetadataDescriptor metadataDescriptor){
		BaseContent baseContent;
		
		log(TN + "getBaseContentMetadata, start");		
		log(TN + "getBaseContentMetadata, <<<<<< for base content request >>>>>>");
		
		try {
			baseContent = (BaseContent) metadataDescriptor
					.getProperty(MetadataPropertyType.PROPERTY_BASE_CONTENT);
			
			if(baseContent != null) {				
				log(TN + "getBaseContentMetadata, title = " + baseContent.getTitle());
				log(TN + "getBaseContentMetadata, duration = " + baseContent.getDuration());
				log(TN + "getBaseContentMetadata, parental rating = " + baseContent.getParentalRating());
				
				gAssetNameFromPlannerDb = baseContent.getTitle(); // later used for validation
				gAssetDurationFromPlannerDb = baseContent.getDuration(); // later used for validation
				
			}else{
				log(TN + "getBaseContentMetadata, baseContent is null !!!!!");
			}
		} catch (IllegalArgumentException e) {
			log(TN + "IllegalArgumentException on getProperty for base content !!!!! = " + e.getMessage());
			e.printStackTrace();
		} catch (MetadataException e) {
			log(TN + "MetadataException on getProperty for base content !!!!! = " + e.getMessageId());
			e.printStackTrace();
		}
		
		log(TN + "getBaseContentMetadata, end");
	}
	
	private void getContentStatusMetadata(MetadataDescriptor metadataDescriptor){
		int contentStatus;
		
		log(TN + "getContentStatusMetadata, start");
		
		try {
			contentStatus =  ((Integer)metadataDescriptor
					.getProperty(MetadataPropertyType.PROPERTY_CONTENT_STATUS)).intValue();
			
			log(TN + "getBaseContentMetadata, contentStatus = " + contentStatus);
			
			if(contentStatus == ContentStatus.COMPLETE){
				log(TN + "getBaseContentMetadata, ContentStatus.COMPLETE");
			}else if(contentStatus == ContentStatus.CORRUPTED){
				log(TN + "getBaseContentMetadata, ContentStatus.CORRUPTED");
			}else if(contentStatus == ContentStatus.PARTIAL){
				log(TN + "getBaseContentMetadata, ContentStatus.PARTIAL");
			}else if(contentStatus == ContentStatus.ILLEGAL){
				log(TN + "getBaseContentMetadata, ContentStatus.ILLEGAL");
			}else if(contentStatus == ContentStatus.NO_CONTENT){
				log(TN + "getBaseContentMetadata, ContentStatus.NO_CONTENT");
			}
			
			gContentStatusFromPlannerDb = contentStatus; // later used for validation
			
		} catch (IllegalArgumentException e) {
			log(TN + "IllegalArgumentException on getProperty for content status !!!!! = " + e.getMessage());
			e.printStackTrace();
		} catch (MetadataException e) {
			log(TN + "MetadataException on getProperty for content status !!!!! = " + e.getMessageId());
			e.printStackTrace();
		}
		
		log(TN + "getContentStatusMetadata, end");
	}
		
	private void getSynopsisMetadata(MetadataDescriptor metadataDescriptor){
		String synopsis = null;
				
		log(TN + "getSynopsisMetadata, start");
		
		try {
			// synopsis
			synopsis = (String) metadataDescriptor
					.getProperty(MetadataPropertyType.PROPERTY_SYNOPSIS);
			
			if(synopsis != null){				
				log(TN + "getSynopsisMetadata, synopsis = " + synopsis);
				gSynopsis = synopsis;
				gSynopsisSuccess = true;
				gAssetSynopsisFromPlannerDb = synopsis;
			} else{
				log(TN + "getSynopsisMetadata, synopsis is null !!!!!");
			}
			
		} catch (IllegalArgumentException e) {
			log(TN + "IllegalArgumentException on getProperty for synopsis !!!!! = " + e.getMessage());
			e.printStackTrace();
		} catch (MetadataException e) {
			log(TN + "MetadataException on getProperty for synopsis !!!!! = " + e.getMessageId());
			e.printStackTrace();
		}
		
		log(TN + "getSynopsisMetadata, end");
	}

	public void sessionStatusChanged(Session session,
			SessionStatus sessionStatus) {
		log(TN + "sessionStatusChanged, start <<<<<<<<<<<<<<<<<<<<<<<<<");
			
		printSessionStatus(sessionStatus);
		
		// perform search for downloaded asset
		if((sessionStatus.getSessionStatus() == SessionStatus.DESTROYED) && (gNoExceptionInBookingFlow == true)){			
			performSearchToListPdlDownloadedAsset();
		}
		
		log(TN + "sessionStatusChanged, end");
	}

	private void printSessionStatus(SessionStatus sessionStatus){
		log(TN + "printSessionStatus, sessionStatus = " + sessionStatus.getSessionStatus());
				
		switch (sessionStatus.getSessionStatus()){
			case SessionStatus.PENDING:
				log(TN + "printSessionStatus, SessionStatus.PENDING = " + SessionStatus.PENDING);
				break;
				
			case SessionStatus.STARTED:
				log(TN + "printSessionStatus, SessionStatus.STARTED = " + SessionStatus.STARTED);
				break;
				
			case SessionStatus.STOPPED:
				log(TN + "printSessionStatus, SessionStatus.STOPPED = "  +SessionStatus.STOPPED);
				break;
				
			case SessionStatus.DOWNLOAD_PROGRESS:
				log(TN + "printSessionStatus, SessionStatus.DOWNLOAD_PROGRESS = " + SessionStatus.DOWNLOAD_PROGRESS);
				break;
				
			case SessionStatus.ERROR_OCCURED:
				log(TN + "printSessionStatus, SessionStatus.ERROR_OCCURED = " + SessionStatus.ERROR_OCCURED);
				break;
				
			case SessionStatus.WAITING_FOR_RETRY:
				log(TN + "printSessionStatus, SessionStatus.WAITING_FOR_RETRY = " + SessionStatus.WAITING_FOR_RETRY);
				break;
				
			case SessionStatus.RETRY_ATTEMPT:
				log(TN + "printSessionStatus, SessionStatus.RETRY_ATTEMPT = " + SessionStatus.RETRY_ATTEMPT);
				break;
				
			case SessionStatus.TRANSFER_COMPLETED:
				log(TN + "printSessionStatus, SessionStatus.TRANSFER_COMPLETED = " + SessionStatus.TRANSFER_COMPLETED);
				break;
				
			case SessionStatus.DESTROYED:
				log(TN + "printSessionStatus, SessionStatus.DESTROYED = " + SessionStatus.DESTROYED);
				break;
				
			case SessionStatus.REDIRECT_ATTEMPT:
				log(TN + "printSessionStatus, SessionStatus.REDIRECT_ATTEMPT = " + SessionStatus.REDIRECT_ATTEMPT);
				break;
				
			case SessionStatus.TRANSFER_SUMMARY:
				log(TN + "printSessionStatus, SessionStatus.TRANSFER_SUMMARY = " + SessionStatus.TRANSFER_SUMMARY);
				break;
				
			default:
				log(TN + "printSessionStatus, default value !!!!!");
				break;
		
		}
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
										if(gOfferIdSuccess == false) {											
											log(TN + "notifyMetadataResponse, <<<<<< for OfferId request >>>>>>");
											// offer id
											getOfferIdMetadata(metadataDescriptor);
		
										} else if(gDeliveryUrlSuccess == false){											
											log(TN + "notifyMetadataResponse, <<<<<< for delivery URL request >>>>>>");
											// delivery or content url
											getDeliveryUrlMetadata(metadataDescriptor);										
					
										} else if(gSynopsisSuccess == false){
											log(TN + "notifyMetadataResponse, <<<<<< for synopsis request >>>>>>");
											// synopsis & short synopsis
											getSynopsisMetadata(metadataDescriptor);
											
											// cleanup synopsis RMD request
											cleanupRmdSynopsisQuery();	
										}else{
											log(TN + "notifyMetadataResponse, <<<<<< for base content and contant status request >>>>>>");											
											
											// base content
											getBaseContentMetadata(metadataDescriptor);
											
											// content status
											getContentStatusMetadata(metadataDescriptor);					
											
											// synopsis or asset description
											getSynopsisMetadata(metadataDescriptor);
											
											// call base content rmd query dispose here
											log(TN + "notifyMetadataResponse, cleanupRmdBasecontentAndContentStatusQuery called");
											cleanupRmdBasecontentAndContentStatusQuery();						
									
											// delete pdl downloaded asset
											//log(TN + "notifyMetadataResponse, deletePdlDownloadedAsset called");
											//deletePdlDownloadedAsset();
											
											//lock pdl downloaded asset
											log(TN + "notifyMetadataResponse, processLock called");
											processLock();
											
											//Unlock pdl downloaded asset
											log(TN + "notifyMetadataResponse, processUnLock called");
											processUnLock();
											
											//delete pdl downloaded asset
											log(TN + "notifyMetadataResponse, deletePdlDownloadedAsset called");
											deletePdlDownloadedAsset();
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

	private void log(String msg){
		//System.out.println(msg);
		TestLog.debug(msg);
	}
}
