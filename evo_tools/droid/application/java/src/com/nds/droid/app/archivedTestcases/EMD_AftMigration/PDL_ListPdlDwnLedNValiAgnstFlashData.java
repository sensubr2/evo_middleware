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
 * 	 Task/Module Name 	:	 PDL
 * 	 File Name			:	 PDL_ListPdlDwnLedNValiAgnstFlashData.java            
 * 	 Author				:	 Basawaraj                  
 * 	 Date				:	 Jan 12, 2016           
 *****************************************************************************/
package com.nds.droid.app.testcases.EMD_AftMigration;


import java.util.Hashtable;

import com.nds.core.content.Content;
import com.nds.core.content.ContentOriginType;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.app.helper.Constants;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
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
import com.nds.epg.metadata.BaseContent;
import com.nds.epg.metadata.Genre;
import com.nds.epg.metadata.MetadataDescriptor;
import com.nds.epg.metadata.MetadataDescriptorList;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataFilterTypes;
import com.nds.epg.metadata.MetadataList;
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.MetadataRequest;
import com.nds.epg.metadata.MetadataRequestListener;
import com.nds.epg.metadata.MetadataRequestStatus;
import com.nds.epg.metadata.MetadataResponseEvent;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.ContentStatus;
import com.nds.epg.xtvsi.PDLEvent;
import com.nds.epg.xtvsi.XTVManager;

/**
 * Title: Test case to List downloaded assets from planner db, perform RMD query, 
 * 		read downloaded asset name to flash and compare against planner list.		
 * 
 * Note: This test case is for EMD_off to EMD_on migration use case
 * 	- This test to be run with EMD_ON build tree
 *  - after running PDL_BookPdlDwnLdNWriteToFlash.java test from EMD_BefMigration suite  
 *  	with EMD_OFF build tree, run this test with EMD_ON build tree 
 *  	
 */

public class PDL_ListPdlDwnLedNValiAgnstFlashData extends TestCase implements
		GlobalSearchListener, MetadataRequestListener {

	private String TN = "PDL_ListPdlDwnLedNValiAgnstFlashData, ";

	private static final int MAX_RESULTS = 5;
	private static final int PAGE_SIZE = 5;

	private XTVManager xtvManager = null;
	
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

	// global and validation fields
	//private EventLocator gEventLoc;
	private EventLocator gPdlDownloadedEventLoc;
	private MetadataList genreList;

	private String gAssetNameFromPlannerDb;
	private long gAssetDurationFromPlannerDb;
	private String gAssetSynopsisFromPlannerDb;
	private int gContentStatusFromPlannerDb;
	private int genreCategory;	
	
	private String gPdlAssetNameReadFrmFlash;
	private String gPdlAssetSynopsisReadFrmFlash;
	private boolean isFlashReadSuccess;
	private boolean isPlannerListingSuccess;
	private String gPdlDownloadedEventName;
	private boolean isPdlAssetDeleteSuccess;
	

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = false;
		log("init, start");		
		
		// perform search to list PDL Downloaded assets		
		performSearchToListPdlDownloadedAsset();

		status = true;
		log("init, end, status = " + status);

		// this wait time includes
		// 1) search for PDL assets
		// 2) RMD query for Offer ID
		// 3) RMD query for delivery URL
		// 4) RMD query for synopsis which is used for setting while booking
		stall(1 * 30 * 1000);

		return status;
	}


	public void execute() {
		log("execute, start");
		
		if(isPlannerListingSuccess == true){
			// read from flash
			log("execute, readFromFlash called");
			readFromFlash();
			
			// delete
			log("execute, deletePdlDownloadedAsset called");
			deletePdlDownloadedAsset();
			
			stall(10 * 1000);
		}else{
			log("execute, planner listing failed !!!!!");
		}

		log("execute, end");
	}


	public void unInit() {
		log("unInit, Entry");

		validation();
		cleanup();
		
		log("unInit, end");
	}


	private void performSearchToListPdlDownloadedAsset() {
		log("performSearchToListPdlDownloadedAsset, start");

		// set origin filters
		originFilters = new ContentOriginFilter[1];
		setOriginFilterToListPdlDownloadedAssets(originFilters);

		// set dvr filters
		dvrFilterArray = new DVRFilter[1];
		setDvrFilters(dvrFilterArray);

		// set global search filters
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setGsFilterToListPdlDownloadedAssets(gsFilter, originFilters,
				dvrFilterArray);

		// set sort filters
		sortCriteria = new SortCriteria();
		setSortCriteria(sortCriteria);

		// perform search for listing PDL assets
		performSearch(gsFilter, sortCriteria);

		log("performSearchToListPdlDownloadedAsset, end");
	}

	private void setOriginFilterToListPdlDownloadedAssets(
			ContentOriginFilter[] originFilters) {
		log("setOriginFilterToListPdlDownloadedAssets, start");

		int[] origins = new int[1];

		// set origin filters to list pdl downloaded assets
		originFilters[0] = ContentOriginFilter
				.getContentOriginFilter(SourceType.RECORDED);
		origins[0] = ContentOriginType.LOCAL;
		originFilters[0].setOrigin(origins);

		log("setOriginFilterToListPdlDownloadedAssets, end");
	}

	private void setDvrFilters(DVRFilter[] dvrFilterArray) {
		log("setDvrFilters, start");

		dvrFilterArray[0] = DVRFilter.getDVRFilter();
		dvrFilterArray[0]
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_DOWNLOAD);
		dvrFilterArray[0]
				.setEventStatus(ContentFilterConstants.EVENT_STATUS_DOWNLOADED_MASK);
		dvrFilterArray[0]
				.setClassificationType(ContentFilterConstants.CONTENT_CLASSIFICATION_FILTER_MASK_REGULAR);

		log("setDvrFilters, end");
	}

	private void setGsFilterToListPdlDownloadedAssets(
			GlobalSearchFilter gsFilter, ContentOriginFilter[] originFilters,
			DVRFilter[] dvrFilters) {
		log("setGsFilterToListPdlDownloadedAssets, start");

		// set search filters
		gsFilter.setContentOriginFilters(originFilters);
		gsFilter.setDVRFilters(dvrFilters);
		gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL);
		gsFilter.setSource(SourceType.ALL);
		gsFilter.setSearchLanguage("eng");
		gsFilter.setTimeLimit(Constants.WAIT_TIME_6_SEC);
		gsFilter.setMaxResults(MAX_RESULTS);
		gsFilter.setThreshold(MAX_RESULTS);

		log("setGsFilterToListPdlDownloadedAssets, end");
	}
	
	private void setSortCriteria(SortCriteria sortCriteria) {
		log("setSortCriteria, start");

		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);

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

	private void performRmdQueryFromPlannerDb() {
		log("performRmdQueryFromPlannerDb, start");
		log("performRmdQueryFromPlannerDb, gPdlDownloadedEventLoc = "
				+ gPdlDownloadedEventLoc);

		if (gPdlDownloadedEventLoc != null) {
			mMgr = MetadataManager.getInstance();
			requestInfo = mMgr.createRequestInfo();
			int[] paramArr = new int[3];

			hashtable = new Hashtable();

			hashtable.put(new Integer(MetadataFilterTypes.LOCATOR),
					gPdlDownloadedEventLoc);
			hashtable.put(new Integer(MetadataFilterTypes.LANGUAGE), "swe");

			try {

				log("performRmdQueryFromPlannerDb, setRequestData called");
				requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL,
						hashtable);

				paramArr[0] = MetadataPropertyType.PROPERTY_BASE_CONTENT;
				paramArr[1] = MetadataPropertyType.PROPERTY_CONTENT_STATUS;
				paramArr[2] = MetadataPropertyType.PROPERTY_GENRE_LIST;

				log("performRmdQueryFromPlannerDb, createParamBag called");
				paramBag = mMgr.createParamBag(paramArr);

				log("performRmdQueryFromPlannerDb, createMetadataRequest called");
				metadataRequest = mMgr.createMetadataRequest(requestInfo,
						paramBag);

				log("performRmdQueryFromPlannerDb, registerMetadataRequestListener called");
				metadataRequest.registerMetadataRequestListener(this);

				log("performRmdQueryFromPlannerDb, metadataRequest.send called >>>>>>>>>>>>>>>>>>>>>>>");
				metadataRequest.send();

			} catch (IllegalArgumentException e) {
				log("performRmdQueryFromPlannerDb, !!!!! IllegalArgumentException = "
						+ e.getMessage());
			} catch (MetadataException e) {
				log("performRmdQueryFromPlannerDb, !!!!! MetadataException = "
						+ e.getMessageId());
			}

		} else {
			log("performRmdQueryFromPlannerDb, pdlDownloadedEventLoc is null !!!!!");
		}

		log("performRmdQueryFromPlannerDb, end");
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		log("onGlobalSearchClose, start, status = " + status);

		if (status == SearchStatus.DISPOSE_SUCCESS) {
			log("onGlobalSearchClose, Search DISPOSE_SUCCESS");
		}

		log("onGlobalSearchClose, end");
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		log("onGlobalSearchError, start, status = " + status);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		log("onGlobalSearchExpand, start, status = " + status);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		SearchResultItem gsResult;

		log("onGlobalSearchRetrieval, start, status = " + status);

		try {
			gsResultList = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			log("onGlobalSearchRetrieval, !!!!! GlobalSearchException on getSearchResultList, id = "
					+ e.getMessageId());
		}
		log("onGlobalSearchRetrieval, gsResultList.size = "
				+ gsResultList.size());
		if ((gsResultList != null) && (gsResultList.size() > 0)) {

			for (int i = 0; i < gsResultList.size(); i++) {
				gsResult = (SearchResultItem) gsResultList.elementAt(i);

				if (gsResult != null) {
					Content content = gsResult.getContent();

					if (content != null) {
						// enable below log on failure to debug
						// log("onGlobalSearchRetrieval, Content Source = "
						// + content.getSource());

						switch (content.getSource()) {

						case ContentSourceType.TYPE_VOD:						

							log("onGlobalSearchRetrieval, <<<<<<< ContentSourceType.TYPE_VOD >>>>>>>");

							break;

						case ContentSourceType.TYPE_DOWNLOADED:
							PDLEvent pdlEvent = (PDLEvent) content;
							
							log("onGlobalSearchRetrieval, <<<<<<< list of PDL downloaded assets >>>>>>>");

							if (pdlEvent.getName() != null) {
								log("onGlobalSearchRetrieval, pdl downloaded event name = "
										+ pdlEvent.getName());

								gPdlDownloadedEventName = pdlEvent.getName(); // used
																			// for
																			// validation
								isPlannerListingSuccess = true;
								gPdlDownloadedEventLoc = pdlEvent
										.getEventLocator(); // used later for
															// RMD query from
															// planner
															// DB(synopsis,
															// content status)
							} else {
								log("onGlobalSearchRetrieval, pdl downloaded event name is null !!!!!");
							}

							// cleanup search done for pdl downloaded list
							log( "onGlobalSearchRetrieval, cleanupPdlDownloadedListingSearch called");
							cleanupPdlDownloadedListingSearch();

							// get metadata of downloaded asset
							log("onGlobalSearchRetrieval, performRmdQueryFromPlannerDb called");
							performRmdQueryFromPlannerDb();

							break;

						default:
							log("onGlobalSearchRetrieval, default case !!!!!");
							break;
						}
					}
				} else {
					log("onGlobalSearchRetrieval, NULL gsResult !!!!!");
				}
			}
		} else {
			log("onGlobalSearchRetrieval, gsResultList is null OR gsResultList.size() is ZERO !!!!!");
		}

		log("onGlobalSearchRetrieval, end");
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		log("onGlobalSearchStart start, status = " + status);

		if (status == SearchStatus.INITIATED) {
			log("onGlobalSearchStart, Search INITIATED");
		}

		if (status == SearchStatus.IN_PROGRESS) {
			log("onGlobalSearchStart, Search IN_PROGRESS");
		}

		if (status == SearchStatus.COMPLETED) {
			log("onGlobalSearchStart, Search COMPLETED <<<<<<<<<<<<<<<<<<<<<<<<<<");

			try {
				int totalResultCount = 0;
				totalResultCount = globalSearchProvider.getResultCount();
				log("onGlobalSearchStart, totalResultCount = "
						+ totalResultCount);

				if (totalResultCount > 0) {

					RetrievalConfig retrievalConfig = new RetrievalConfig();
					retrievalConfig.setSize(PAGE_SIZE);
					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

					log("onGlobalSearchStart, retrievePage called");
					globalSearchProvider.retrievePage(retrievalConfig);
				} else {
					log("onGlobalSearchStart, ZERO result count !!!!!");

					// search stop incase of result = 0
					log("onGlobalSearchRetrieval, search dispose called on ZERO result count !!!!!!!!!!!!!");
					gsProvider.dispose();
				}
			} catch (GlobalSearchException e) {
				log("onGlobalSearchStart, !!!!! GlobalSearchException on getResultCount or retrievePage "
						+ e.getMessageId() + " message " + e.getMessage());
				e.printStackTrace();
			} catch (IllegalArgumentException e) {
				log("onGlobalSearchStart, !!!!! IllegalArgumentException on retrievePage "
						+ e.getMessage());
				e.printStackTrace();
			}
		}

		log("onGlobalSearchStart end");
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {

		log("onGlobalSearchStop, start status = " + status);

		if (status == SearchStatus.STOP_SUCCESS) {
			log("onGlobalSearchStop, Search STOP_SUCCESS");
		}

		if (status == SearchStatus.STOP_FAILED) {
			log("onGlobalSearchStop, Search STOP_FAILED");
		}

		try {
			log("onGlobalSearchStop, gsProvider.dispose called");
			gsProvider.dispose();
		} catch (GlobalSearchException e) {
			log("onGlobalSearchStop, GlobalSearchException for gsProvider.dispose = "
					+ e.getMessage());
			e.printStackTrace();
		}

		log("onGlobalSearchStop, end");
	}

	
	private void validation() {
		log("validation, start");

		log("validation, isPlannerListingSuccess = " + isPlannerListingSuccess);
		log("validation, gPdlDownloadedEventName = " + gPdlDownloadedEventName);

		log("validation, rmd gAssetNameFromPlannerDb = "
				+ gAssetNameFromPlannerDb);
		log("validation, rmd gAssetDurationFromPlannerDb = "
				+ gAssetDurationFromPlannerDb);
		log("validation, rmd gAssetSynopsisFromPlannerDb = "
				+ gAssetSynopsisFromPlannerDb);
		log("validation, rmd gContentStatusFromPlannerDb = "
				+ gContentStatusFromPlannerDb);
		if (gContentStatusFromPlannerDb == ContentStatus.COMPLETE) {
			log("validation, ContentStatus.COMPLETE");
		}
		log("validation, isFlashReadSuccess = " + isFlashReadSuccess);
		log("validation, gPdlAssetNameReadFrmFlash = " + gPdlAssetNameReadFrmFlash);
		log("validation, gPdlAssetSynopsisReadFrmFlash = " + gPdlAssetSynopsisReadFrmFlash);
		log("validation, isPdlAssetDeleteSuccess = " + isPdlAssetDeleteSuccess);

		if ((isPlannerListingSuccess == true) &&				
				(isFlashReadSuccess == true) &&
				(gAssetNameFromPlannerDb != null) &&
				(gAssetNameFromPlannerDb.equals(gPdlAssetNameReadFrmFlash)) &&
				/*(gAssetSynopsisFromPlannerDb != null) &&
				(gAssetSynopsisFromPlannerDb.equals(gPdlAssetSynopsisReadFrmFlash)) &&*/
				(gAssetDurationFromPlannerDb != 0) &&
				(gContentStatusFromPlannerDb == ContentStatus.COMPLETE) &&
				(isPdlAssetDeleteSuccess ==true)) {
			log("validation, Test case PASS");
			setResult(PASS);
		} else {
			log("validation, Test case FAIL");
			setResult(FAIL);
		}

		log("validation, end");
	}

	private void cleanup() {
		log("cleanup, start");

		cleanupSearch();

		cleanupRmdBasecontentAndContentStatusQuery();

		gPdlDownloadedEventLoc = null;
		xtvManager = null;
		
		System.gc();

		log("cleanup, end");
	}

	private void cleanupSearch() {
		log("cleanupSearch, start");

		if (gsProvider != null) {
			try {
				log("cleanupSearch, gsProvider.dispose called");
				gsProvider.dispose();
			} catch (GlobalSearchException e) {
				log("cleanupSearch, !!!!! GlobalSearchException on dispose = "
						+ e.getMessageId());
			}
		}

		gsFilter = null;
		sortCriteria = null;
		gsManger = null;
		gsProvider = null;
		gsResultList = null;
		originFilters = null;
		dvrFilterArray = null;

		System.gc();

		log("cleanupSearch, end");
	}


	private void cleanupPdlDownloadedListingSearch() {
		log("cleanupPdlDownloadedListingSearch, start");

		cleanupSearch();	

		log("cleanupPdlDownloadedListingSearch, end");
	}

	private void cleanupRmdQuery() {
		log("cleanupRmdQuery, start");

		if (metadataRequest != null) {
			try {
				log("cleanupRmdQuery, metadataRequest.destroy called");
				metadataRequest.destroy();
			} catch (MetadataException e) {
				log("cleanupRmdQuery, !!!!! MetadataException on destroy = "
						+ e.getMessageId());
				e.printStackTrace();
			}
		}

		if (paramBag != null) {
			log("cleanupRmdQuery, parambag.destroy called");
			paramBag.destroy();
		}

		mMgr = null;
		metadataRequest = null;
		requestInfo = null;
		hashtable = null;
		paramBag = null;
		metadataDescriptor = null;

		log("cleanupRmdQuery, end");
	}

	private void cleanupRmdBasecontentAndContentStatusQuery() {
		log("cleanupRmdBasecontentAndContentStatusQuery, start");

		cleanupRmdQuery();

		log("cleanupRmdBasecontentAndContentStatusQuery, end");
	}


	private void getBaseContentMetadata(MetadataDescriptor metadataDescriptor) {
		BaseContent baseContent;

		log("getBaseContentMetadata, start");
		log("getBaseContentMetadata, <<<<<< for base content request >>>>>>");

		try {
			baseContent = (BaseContent) metadataDescriptor
					.getProperty(MetadataPropertyType.PROPERTY_BASE_CONTENT);

			if (baseContent != null) {
				log("getBaseContentMetadata, title = "
						+ baseContent.getTitle());
				log("getBaseContentMetadata, duration = "
						+ baseContent.getDuration());
				log("getBaseContentMetadata, parental rating = "
						+ baseContent.getParentalRating());

				gAssetNameFromPlannerDb = baseContent.getTitle(); // later used
																	// for
																	// validation
				gAssetDurationFromPlannerDb = baseContent.getDuration(); // later
																			// used
																			// for
																			// validation

			} else {
				log("getBaseContentMetadata, baseContent is null !!!!!");
			}
		} catch (IllegalArgumentException e) {
			log("IllegalArgumentException on getProperty for base content !!!!! = "
					+ e.getMessage());
			e.printStackTrace();
		} catch (MetadataException e) {
			log("MetadataException on getProperty for base content !!!!! = "
					+ e.getMessageId());
			e.printStackTrace();
		}

		log("getBaseContentMetadata, end");
	}

	private void getContentStatusMetadata(MetadataDescriptor metadataDescriptor) {
		int contentStatus;

		log("getContentStatusMetadata, start");

		try {
			contentStatus = ((Integer) metadataDescriptor
					.getProperty(MetadataPropertyType.PROPERTY_CONTENT_STATUS))
					.intValue();

			log("getBaseContentMetadata, contentStatus = " + contentStatus);

			if (contentStatus == ContentStatus.COMPLETE) {
				log("getBaseContentMetadata, ContentStatus.COMPLETE");
			} else if (contentStatus == ContentStatus.CORRUPTED) {
				log("getBaseContentMetadata, ContentStatus.CORRUPTED");
			} else if (contentStatus == ContentStatus.PARTIAL) {
				log("getBaseContentMetadata, ContentStatus.PARTIAL");
			} else if (contentStatus == ContentStatus.ILLEGAL) {
				log("getBaseContentMetadata, ContentStatus.ILLEGAL");
			} else if (contentStatus == ContentStatus.NO_CONTENT) {
				log("getBaseContentMetadata, ContentStatus.NO_CONTENT");
			}

			gContentStatusFromPlannerDb = contentStatus; // later used for
			genreList = (MetadataList) metadataDescriptor
					.getProperty(MetadataPropertyType.PROPERTY_GENRE_LIST);
			genreCategory = ((Genre) genreList.get(0)).getCategory()
					.getCategory();

			log("Genre: GenreName " + ((Genre) genreList.get(0)).getName());
			log("Genre: category "
					+ ((Genre) genreList.get(0)).getCategory().getCategory());
			log("Genre: category mask "
					+ ((Genre) genreList.get(0)).getCategory()
							.getCategoryMask()); // validation

		} catch (IllegalArgumentException e) {
			log("IllegalArgumentException on getProperty for content status !!!!! = "
					+ e.getMessage());
			e.printStackTrace();
		} catch (MetadataException e) {
			log("MetadataException on getProperty for content status !!!!! = "
					+ e.getMessageId());
			e.printStackTrace();
		}

		log("getContentStatusMetadata, end");
	}

	private void getSynopsisMetadata(MetadataDescriptor metadataDescriptor) {

		log("getSynopsisMetadata, start");

		try {
			// synopsis
			String synopsis = (String) metadataDescriptor
					.getProperty(MetadataPropertyType.PROPERTY_SYNOPSIS);

			if (synopsis != null) {
				log("getSynopsisMetadata, synopsis = " + synopsis);

				gAssetSynopsisFromPlannerDb = synopsis;
			} else {
				log("getSynopsisMetadata, synopsis is null !!!!!");
			}

		} catch (IllegalArgumentException e) {
			log("IllegalArgumentException on getProperty for synopsis !!!!! = "
					+ e.getMessage());
			e.printStackTrace();
		} catch (MetadataException e) {
			log("MetadataException on getProperty for synopsis !!!!! = "
					+ e.getMessageId());
			e.printStackTrace();
		}

		log("getSynopsisMetadata, end");
	}


	public void notifyMetadataResponse(MetadataResponseEvent responseEvent) {
		MetadataRequestStatus reqStatus = null;
		MetadataDescriptorList mdList = null;

		log("notifyMetadataResponse, start <<<<<<<<<<<<<<<<<<<<<<<<");

		if (responseEvent != null) {
			reqStatus = responseEvent.getRequestStatus();

			if (reqStatus != null) {
				log("notifyMetadataResponse, reqStatus.getStatus = "
						+ reqStatus.getStatus());

				switch (reqStatus.getStatus()) {
				case MetadataRequestStatus.SUCCESS:
					// Get the metadatadescriptor list.
					mdList = responseEvent.getDescriptorList();
					if (mdList != null) {
						log("notifyMetadataResponse, mdList.Size = "
								+ mdList.size());
						if (mdList.size() > 0) {

							try {
								metadataDescriptor = (MetadataDescriptor) mdList
										.elementAt(0);

								log("notifyMetadataResponse, <<<<<< for base content and contant status request >>>>>>");

								// base content
								getBaseContentMetadata(metadataDescriptor);

								// content status
								getContentStatusMetadata(metadataDescriptor);

								// synopsis or asset description
								getSynopsisMetadata(metadataDescriptor);

								// call base content rmd query dispose here
								log("notifyMetadataResponse, cleanupRmdBasecontentAndContentStatusQuery called");
								cleanupRmdBasecontentAndContentStatusQuery();								

							} catch (IllegalArgumentException e) {
								log("notifyMetadataResponse, !!!!! IllegalArgumentException = "
										+ e.getMessage());
							}
						} else {
							log("notifyMetadataResponse, mdList.size() ise ZERO !!!!!");
						}
					} else {
						log("notifyMetadataResponse, mdList is null !!!!!");
					}
					break;

				case MetadataRequestStatus.FAILURE:
					log("notifyMetadataResponse, FAILURE mdReqSt.getStatus = "
							+ reqStatus.getStatus());
					break;

				case MetadataRequestStatus.PARTIAL:
					log("notifyMetadataResponse, PARTIAL mdReqSt.getStatus = "
							+ reqStatus.getStatus());
					break;

				case MetadataRequestStatus.TIMEDOUT:
					log("notifyMetadataResponse, TIMEDOUT mdReqSt.getStatus = "
							+ reqStatus.getStatus());
					break;

				default:
					log(TN
							+ "notifyMetadataResponse, !!!!! default mdReqSt.getStatus = "
							+ reqStatus.getStatus());
					break;
				}
			} else {
				log("notifyMetadataResponse, reqStatus is null !!!!!");
			}
		} else {
			log("notifyMetadataResponse, responseEvent is null !!!!!");
		}

		log("notifyMetadataResponse, end");
	}

	private void deletePdlDownloadedAsset() {
		
		log("deletePdlDownloadedAsset, start");
		xtvManager = XTVManager.getInstance();
		
		if(xtvManager != null) {
			try {
				log("deletePdlDownloadedAsset, cancelXTVEvent called");
				xtvManager.cancelXTVEvent(gPdlDownloadedEventLoc, CancelOption.DELETE);
				
				isPdlAssetDeleteSuccess = true;				
			} catch (InvalidParameterException e) {
				log("deletePdlDownloadedAsset, !!!!! InvalidParameterException on cancelXTVEvent  = " + e.getMessage());
				e.printStackTrace();
			} catch (BookingException e) {
				log("deletePdlDownloadedAsset, !!!!! BookingException on cancelXTVEvent = " + e.getMessage());
				e.printStackTrace();
			}			
		}else{
			log("deletePdlDownloadedAsset, xtvManager is null !!!!!");
		}
		
		log("deletePdlDownloadedAsset, end");
	}

	private void readFromFlash(){
		log("readFromFlash, start");
		isFlashReadSuccess = true;
		
		FFSManager ffsManager = FFSManager.getInstance();
		String fileName = "DroidSinglePDLDwnLedList.bin";
		int fileSize = 0; // fileSize is ZERO as mode is read only		
		
		try {
			// open/create file in read mode
			log("readFromFlash, ffsManager.getFile() called");
			FFSFile ffsFile = ffsManager.getFile(fileName, ffsManager.FILE_MODE_READ, fileSize);
			if(ffsFile != null){
				// read from flash				
				byte name[] = new byte[gAssetNameFromPlannerDb.length()];
				//byte synopsis[] = new byte[gAssetSynopsisFromPlannerDb.length()];
				
				log("readFromFlash, ffsFile.read() called");
				ffsFile.read(name, gAssetNameFromPlannerDb.length(), 0);
				//ffsFile.read(synopsis, gAssetSynopsisFromPlannerDb.length(), gAssetNameFromPlannerDb.length());
				
				gPdlAssetNameReadFrmFlash = new String(name);
				//gPdlAssetSynopsisReadFrmFlash = new String(synopsis);
				
				// pdl asset name
				if(gPdlAssetNameReadFrmFlash != null){
					log("readFromFlash, gPdlAssetNameReadFrmFlash = " + gPdlAssetNameReadFrmFlash);					
				}else{
					log("readFromFlash, gPdlAssetNameReadFrmFlash is null !!!!!");
					isFlashReadSuccess = false;
				}
				
				/*
				// pdl asset synopsis
				if(gPdlAssetSynopsisReadFrmFlash != null){
					log("readFromFlash, gPdlAssetSynopsisReadFrmFlash = " + gPdlAssetSynopsisReadFrmFlash);					
				}else{
					log("readFromFlash, gPdlAssetSynopsisReadFrmFlash is null !!!!!");
					isFlashReadSuccess = false;
				}				
				*/
				// flash file delete is called in other test case were read flash done 
				if(ffsFile != null){
					log("readFromFlash, ffsFile.delete() - called");
					ffsFile.delete();
				}				
				
			}else{
				log("readFromFlash, ffsFile is NULL !!!!!");
			}
			
		} catch (IllegalArgumentException e) {
			isFlashReadSuccess = false;
			log("readFromFlash, IllegalArgumentException !!!!! = "
					+ e.getMessage());
			e.printStackTrace();
		} catch (FFSException e) {
			isFlashReadSuccess = false;
			log("readFromFlash, FFSException !!!!! = "
					+ e.getMessage());
			e.printStackTrace();
		}
		
		log("readFromFlash, end");
	}
	
	private void log(String msg) {
		TestLog.debug(TN + msg);
		//System.out.println(TN + msg);
	}
}
