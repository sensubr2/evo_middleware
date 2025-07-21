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
 * 	 File Name			:	 PDL_BookPdlDwnLdNWriteToFlash.java            
 * 	 Author				:	 Basawaraj                  
 * 	 Date				:	 Jan 12, 2016           
 *****************************************************************************/
package com.nds.droid.app.testcases.EMD_BefMigration;

import java.io.ByteArrayInputStream;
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
import com.nds.epg.metadata.BaseOffer;
import com.nds.epg.metadata.ContentDelivery;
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
import com.nds.epg.xtvsi.ContentStatus;
import com.nds.epg.xtvsi.IPEvent;
import com.nds.epg.xtvsi.PDLEvent;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVManager;

/**
 * Title: Test case to Browse PDL assets, Book one for download, download PDL asset, 
 * 			List downloaded assets, perform RMD query and write downloaded asset name to flash.		
 * 
 * Note: This test case is for EMD_off to EMD_on migration use case
 * 	- This test to be run with EMD_OFF build tree
 *  - after running this test, run PDL_ListPdlDwnLedNValiAgnstFlashData.java test 
 *  	with EMD_ON build tree from EMD_AftMigration suite
 */

public class PDL_BookPdlDwnLdNWriteToFlash extends TestCase implements
		GlobalSearchListener, SessionListener, MetadataRequestListener {

	private String TN = "PDL_BookPdlDwnLdNWriteToFlash, ";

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

	private IPEvent gIpEvent;
	private EventLocator gPdlDownloadedEventLoc;
	private MetadataList genreList;

	private String gPdlAssetNameToBeBooked = null;
	private boolean isPdlBrowseSuccess = false;
	private long gOfferId;
	private boolean isOfferIdSuccess;
	private String gDeliveryUrl;
	private boolean isDeliveryUrlSuccess;
	private String gSynopsis;
	private boolean isSynopsisSuccess;
	private boolean isPdlBookingSuccess = false;
	private String gPdlDownloadedEventName = null;
	private boolean isPdlDownloadSuccess = false;
	private boolean isPdlBookedNDownloadedAssetMatch = false;
	private String gAssetNameFromPlannerDb;
	private long gAssetDurationFromPlannerDb;
	private String gAssetSynopsisFromPlannerDb;
	private int gContentStatusFromPlannerDb;
	private int genreCategory;
	private int downloadStatus;	
	private boolean isFlashWriteSuccess;
	private boolean isRequestFromPlanner = false;



	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = false;
		log("init, start");

		// perform search for PDL assets
		performSearchToBrowsePdlAssets();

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

		// book PDL asset to download
		bookPdlEventToDownload(gIpEvent);

		// this wait time includes
		// 1) booked pdl asset to download
		// 2) search for downloaded pdl asset
		// 3) RMD query for pdl asset name, duration, genre category and
		// synopsis from planner
		// DB
		stall(4 * 60 * 1000);

		log("execute, end");
	}


	public void unInit() {
		log("unInit, Entry");
		
		if(gAssetNameFromPlannerDb != null){
			log("unInit, writeToFlash called");
			writeToFlash();
			
			// commented as used for testing
			//readFromFlash();
		}		

		validation();
		cleanup();

		log("unInit, end");
	}

	private void performSearchToBrowsePdlAssets() {
		log("performSearchToBrowsePdlAssets, start");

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

		log("performSearchToBrowsePdlAssets, end");
	}

	private void setOriginFilterToListPdlAssets(
			ContentOriginFilter[] originFilters) {
		log("setOriginFilterToListPdlAssets, start");

		int[] origins = new int[1];

		// set origin filters to list pdl assets
		originFilters[0] = ContentOriginFilter
				.getContentOriginFilter(SourceType.VOD);
		origins[0] = ContentOriginType.REMOTE_NETWORK;
		originFilters[0].setOrigin(origins);

		log("setOriginFilterToListPdlAssets, end");
	}

	private void setGsFilterToListPdlAssets(GlobalSearchFilter gsFilter,
			ContentOriginFilter[] originFilters) {
		log("setGsFilterToListPdlAssets, start");

		// set search filters
		gsFilter.setContentOriginFilters(originFilters);
		gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL);
		gsFilter.setSource(SourceType.ALL);
		gsFilter.setSearchLanguage("eng");
		gsFilter.setRegionId(EMD_BefMigrationSuite.regionID);
		gsFilter.setCatalogueId(EMD_BefMigrationSuite.catalogueID);
		gsFilter.setClassificationId(EMD_BefMigrationSuite.classificationID);
		gsFilter.setTimeLimit(Constants.WAIT_TIME_6_SEC);
		gsFilter.setMaxResults(MAX_RESULTS);
		gsFilter.setThreshold(MAX_RESULTS);
		gsFilter.setSearchString(EMD_BefMigrationSuite.assetName);

		log("setGsFilterToListPdlAssets, end");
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

	private void performRmdQueryToGetOfferID() {
		log("performRmdQueryToGetOfferID, start");
		log("performRmdQueryToGetOfferID, evnet locator = " + gIpEvent.getEventLocator());

		if (gIpEvent.getEventLocator() != null) {
			mMgr = MetadataManager.getInstance();
			requestInfo = mMgr.createRequestInfo();
			int[] paramArr = new int[1];
			hashtable = new Hashtable();

			log("performRmdQueryToGetOfferID, regionID = "
					+ EMD_BefMigrationSuite.regionID);
			log("performRmdQueryToGetOfferID, catalogueID = "
					+ EMD_BefMigrationSuite.catalogueID);
			log("performRmdQueryToGetOfferID, currency = "
					+ EMD_BefMigrationSuite.currency);
			log("performRmdQueryToGetOfferID, ca_system_id = "
					+ EMD_BefMigrationSuite.caSystemID);

			hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
					EMD_BefMigrationSuite.regionID);
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					new Integer(EMD_BefMigrationSuite.catalogueID).toString());
			hashtable.put(new Integer(MetadataFilterTypes.CURRENCY),
					new String(EMD_BefMigrationSuite.currency));
			hashtable.put(new Integer(MetadataFilterTypes.CA_SYSTEM_ID),
					new Long(EMD_BefMigrationSuite.caSystemID));
			hashtable.put(new Integer(MetadataFilterTypes.LOCATOR), gIpEvent.getEventLocator());

			try {
				log("performRmdQueryToGetOfferID, setRequestData called");
				requestInfo.setRequestData(RequestInfo.CONTENT_OFFER_LIST,
						hashtable);

				paramArr[0] = MetadataPropertyType.PROPERTY_BASE_OFFER;

				log("performRmdQueryToGetOfferID, createParamBag called");
				paramBag = mMgr.createParamBag(paramArr);

				log("performRmdQueryToGetOfferID, createMetadataRequest called");
				metadataRequest = mMgr.createMetadataRequest(requestInfo,
						paramBag);

				log("performRmdQueryToGetOfferID, registerMetadataRequestListener called");
				metadataRequest.registerMetadataRequestListener(this);

				log("performRmdQueryToGetOfferID, metadataRequest.send called >>>>>>>>>>>>>>>>>>>>>>>");
				metadataRequest.send();

			} catch (IllegalArgumentException e) {
				log("performRmdQueryToGetOfferID, !!!!! IllegalArgumentException = "
						+ e.getMessage());
			} catch (MetadataException e) {
				log("performRmdQueryToGetOfferID, !!!!! MetadataException = "
						+ e.getMessageId());
			}

		} else {
			log("performRmdQueryToGetOfferID, event locatore is null !!!!!");
		}

		log("performRmdQueryToGetOfferID, end");
	}

	private void performRmdQueryToGetContentUrl() {
		log("performRmdQueryToGetContentUrl, start");
		log("performRmdQueryToGetContentUrl, gOfferId = " + gOfferId);
		log("performRmdQueryToGetContentUrl, event locator = " + gIpEvent.getEventLocator());

		if (gIpEvent.getEventLocator() != null) {
			mMgr = MetadataManager.getInstance();
			requestInfo = mMgr.createRequestInfo();
			int[] paramArr = new int[1];
			hashtable = new Hashtable();

			log("performRmdQueryToGetContentUrl, regionID = "
					+ EMD_BefMigrationSuite.regionID);
			log("performRmdQueryToGetContentUrl, catalogueID = "
					+ EMD_BefMigrationSuite.catalogueID);
			log("performRmdQueryToGetContentUrl, currency = "
					+ EMD_BefMigrationSuite.currency);
			log("performRmdQueryToGetContentUrl, ca_system_id = "
					+ EMD_BefMigrationSuite.caSystemID);

			hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
					EMD_BefMigrationSuite.regionID);
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					new Integer(EMD_BefMigrationSuite.catalogueID).toString());
			hashtable.put(new Integer(MetadataFilterTypes.CURRENCY),
					new String(EMD_BefMigrationSuite.currency));
			hashtable.put(new Integer(MetadataFilterTypes.CA_SYSTEM_ID),
					new Long(EMD_BefMigrationSuite.caSystemID));
			hashtable.put(new Integer(MetadataFilterTypes.LOCATOR), gIpEvent.getEventLocator());
			hashtable.put(new Integer(MetadataFilterTypes.OFFER_ID), new Long(
					gOfferId));

			try {
				log("performRmdQueryToGetContentUrl, setRequestData called");
				requestInfo.setRequestData(RequestInfo.CONTENT_DELIVERY,
						hashtable);

				paramArr[0] = MetadataPropertyType.PROPERTY_CONTENT_URI;

				log("performRmdQueryToGetContentUrl, createParamBag called");
				paramBag = mMgr.createParamBag(paramArr);

				log("performRmdQueryToGetContentUrl, createMetadataRequest called");
				metadataRequest = mMgr.createMetadataRequest(requestInfo,
						paramBag);

				log("performRmdQueryToGetContentUrl, registerMetadataRequestListener called");
				metadataRequest.registerMetadataRequestListener(this);

				log("performRmdQueryToGetContentUrl, metadataRequest.send called >>>>>>>>>>>>>>>>>>>>>>>");
				metadataRequest.send();

			} catch (IllegalArgumentException e) {
				log("performRmdQueryToGetContentUrl, !!!!! IllegalArgumentException = "
						+ e.getMessage());
			} catch (MetadataException e) {
				log("performRmdQueryToGetContentUrl, !!!!! MetadataException = "
						+ e.getMessageId());
			}

		} else {
			log("performRmdQueryToGetContentUrl, event locatore is null !!!!!");
		}

		log("performRmdQueryToGetContentUrl, end");
	}

	private void performRmdQueryToGetSynopsis() {
		log("performRmdQueryToGetSynopsis, start");
		log("performRmdQueryToGetSynopsis, event locator = " + gIpEvent.getEventLocator());

		if (gIpEvent.getEventLocator() != null) {
			mMgr = MetadataManager.getInstance();
			requestInfo = mMgr.createRequestInfo();
			int[] paramArr = new int[2];

			hashtable = new Hashtable();

			hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
					EMD_BefMigrationSuite.regionID);
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					new Integer(EMD_BefMigrationSuite.catalogueID).toString());
			hashtable.put(new Integer(MetadataFilterTypes.CURRENCY),
					new String(EMD_BefMigrationSuite.currency));
			hashtable.put(new Integer(MetadataFilterTypes.CA_SYSTEM_ID),
					new Long(EMD_BefMigrationSuite.caSystemID));
			hashtable.put(new Integer(MetadataFilterTypes.LOCATOR), gIpEvent.getEventLocator());

			try {
				log("performRmdQueryToGetSynopsis, setRequestData called");
				requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL,
						hashtable);

				paramArr[0] = MetadataPropertyType.PROPERTY_SYNOPSIS;
				paramArr[1] = MetadataPropertyType.PROPERTY_SHORT_SYNOPSIS;

				log("performRmdQueryToGetSynopsis, createParamBag called");
				paramBag = mMgr.createParamBag(paramArr);

				log("performRmdQueryToGetSynopsis, createMetadataRequest called");
				metadataRequest = mMgr.createMetadataRequest(requestInfo,
						paramBag);

				log("performRmdQueryToGetSynopsis, registerMetadataRequestListener called");
				metadataRequest.registerMetadataRequestListener(this);

				log("performRmdQueryToGetSynopsis, metadataRequest.send called >>>>>>>>>>>>>>>>>>>>>>>");
				metadataRequest.send();

			} catch (IllegalArgumentException e) {
				log("performRmdQueryToGetSynopsis, !!!!! IllegalArgumentException = "
						+ e.getMessage());
			} catch (MetadataException e) {
				log("performRmdQueryToGetSynopsis, !!!!! MetadataException = "
						+ e.getMessageId());
			}

		} else {
			log("performRmdQueryToGetSynopsis, event locatore is null !!!!!");
		}

		log("performRmdQueryToGetSynopsis, end");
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
							IPEvent event = (IPEvent) content;

							log("onGlobalSearchRetrieval, <<<<<<< PDL Browse list >>>>>>>");

							if ((null != event.getEventName())
									&& (null != event.getEventLocator())) {

								gPdlAssetNameToBeBooked = event.getEventName(); // used
																		// for
																		// validation
								isPdlBrowseSuccess = true; // used for
																// validation

								gIpEvent = event; // later used for booking

								log("onGlobalSearchRetrieval, IP event name["
										+ i + "] to be booked for download = " + event.getEventName());

								log("onGlobalSearchRetrieval, cleanupPdlBrowseSearch called");
								cleanupPdlBrowseSearch();

								// perform rmd query for offer if from base
								// offer
								log("onGlobalSearchRetrieval, performRmdQueryToGetOfferID called");
								performRmdQueryToGetOfferID();

							} else {
								log("onGlobalSearchRetrieval, event name or locator is null !!!!!");
							}

							break;

						case ContentSourceType.TYPE_DOWNLOADED:
							PDLEvent pdlEvent = (PDLEvent) content;
							downloadStatus = ContentSourceType.TYPE_DOWNLOADED;
							log("onGlobalSearchRetrieval, <<<<<<< list of PDL downloaded assets >>>>>>>");

							if (pdlEvent.getName() != null) {
								log("onGlobalSearchRetrieval, pdl downloaded event name = "
										+ pdlEvent.getName());

								gPdlDownloadedEventName = pdlEvent.getName(); // used
																			// for
																			// validation
								isPdlDownloadSuccess = true; // used for
																	// validation
								gPdlDownloadedEventLoc = pdlEvent
										.getEventLocator(); // used later for
															// RMD query from
															// planner
															// DB(synopsis,
															// content status)

								if (gPdlAssetNameToBeBooked.equals(gPdlDownloadedEventName)) {
									log("onGlobalSearchRetrieval, <<<<<<< PDL booked and Downloaded asset name matched >>>>>>>");
									isPdlBookedNDownloadedAssetMatch = true;
								} else {
									log("onGlobalSearchRetrieval, PDL booked and Downloaded asset name miss match !!!!!");
								}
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

	private void bookPdlEventToDownload(IPEvent event) {
		log("bookPdlEventToDownload, start");

		sessionMangr = SessionManager.getInstance();
		PDLSettings pdlSettings = null;

		// get PDL settings
		try {
			log("bookPdlEventToDownload, getPDLSettings called");
			pdlSettings = sessionMangr.getPDLSettings();

			log("bookPdlEventToDownload, pdlSettings.getMode = "
					+ pdlSettings.getMode());

			if (pdlSettings.getMode() == PDLSettings.MODE_AUTOMATIC) {
				log("bookPdlEventToDownload, PDLSettings mode is MODE_AUTOMATIC");
			}

			if (pdlSettings.getMode() == PDLSettings.MODE_MANUAL) {
				log("bookPdlEventToDownload, PDLSettings mode is MODE_MANUAL");
			}
		} catch (SessionException e2) {
			log("bookPdlEventToDownload, !!!!! SessionException on getPDLSettings, msg = "
					+ e2.getMessage());
			e2.printStackTrace();
		}

		try {
			// set few properties which will be set in planner DB

			// register for session listener
			log("bookPdlEventToDownload, registerSessionListener called");
			sessionMangr.registerSessionListener(this);

			// set delivery URL
			log("bookPdlEventToDownload, setEventURL called, URL = "
					+ gDeliveryUrl);
			event.setEventURL(gDeliveryUrl);

			// set catalogueID
			log("bookPdlEventToDownload, setEventCatalogID called, catalogueID = "
					+ EMD_BefMigrationSuite.catalogueID);
			event.setEventCatalogID(EMD_BefMigrationSuite.catalogueID);

			// set synopsis
			log("bookPdlEventToDownload, setEventDescription called, gSynopsis = "
					+ gSynopsis);
			event.setEventDescription(gSynopsis);

			// set booking option and add event for booking
			bookingOptions = BookingOptions.getBookingOptions();
			xtvManager = XTVManager.getInstance();
			EventLocator xtvEvtLoc = null;

			log("bookPdlEventToDownload, setting booking options");
			bookingOptions.setProgressivePlaybackOption(true);
			bookingOptions.setBookingType(BookingType.CONTENT_DOWNLOAD);
			bookingOptions
					.setOfferType(BookingOptions.PURCHASED_OFFER_TYPE_NONE);

			log("bookPdlEventToDownload, ip event name = "
					+ event.getEventName());
			log("bookPdlEventToDownload, ip event duration = "
					+ event.getEventDuration());
			log("bookPdlEventToDownload, iP event descriptor = "
					+ event.getEventDescription());
			log("bookPdlEventToDownload, iP event rating = "
					+ event.getEventRating());

			log(TN
					+ "bookPdlEventToDownload, xtvManager.addEventBooking called");
			xtvEvtLoc = xtvManager.addEventBooking(event, bookingOptions);

			log("bookPdlEventToDownload, addEventBooking, xtvEvtLoc = "
					+ xtvEvtLoc);

			log("bookPdlEventToDownload, xtvManager.getXTVEvent called");
			pdlEvent = (PDLEvent) xtvManager.getXTVEvent(xtvEvtLoc);

			log("bookPdlEventToDownload, PDL event name = "
					+ pdlEvent.getName());
			log("bookPdlEventToDownload, PDL event duration = "
					+ pdlEvent.getEventDuration());
			log("bookPdlEventToDownload, PDL event descriptor = "
					+ pdlEvent.getEventDescription());
			log("bookPdlEventToDownload, PDL event rating = "
					+ pdlEvent.getEventRating());

			log("bookPdlEventToDownload, xtvManager.commitEventBooking called");
			xtvManager.commitEventBooking(pdlEvent.getEventLocator(),
					BookingCommitOptions.IGNORE_DISK_CONFLICT);

			// configure session
			sessionCfg = SessionConfig.getSessionConfig();

			if (sessionCfg != null) {
				log("bookPdlEventToDownload, setStartType called");
				sessionCfg.setStartType(SessionConfig.START_TYPE_IMMEDIATE);
			} else {
				log("bookPdlEventToDownload, sessionCfg is null !!!!!");
			}

			// queue option
			log("bookPdlEventToDownload, setQueueOption called");
			sessionCfg.setQueueOption(SessionConfig.QUEUE_OPTION_ADD_TO_TOP);

			log("bookPdlEventToDownload, setXTVEventLocator called");
			sessionCfg.setXTVEventLocator((XTVEventLocator) pdlEvent
					.getEventLocator());

			// create and start session
			log("bookPdlEventToDownload, createSession called >>>>>>>>>>>>>>>>>>>>");
			Session session = sessionMangr.createSession(sessionCfg);

			if (session != null) {
				log("bookPdlEventToDownload, session.start called >>>>>>>>>>>>>>>>>>>>>>");
				session.start(Session.START_OPTION_START_NOW);
			} else {
				log("bookPdlEventToDownload, createSession returned with NULL session !!!!!");
			}
		} catch (InvalidParameterException e) {
			log("bookPdlEventToDownload, !!!!! InvalidParameterException = "
					+ e.getMessage());
			e.printStackTrace();
		} catch (BookingException e) {
			log("bookPdlEventToDownload, !!!!! BookingException = "
					+ e.getMessage());
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			log("bookPdlEventToDownload, !!!!! IllegalArgumentException = "
					+ e.getMessage());
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			log("bookPdlEventToDownload, !!!!! InvalidLocatorException = "
					+ e.getMessage());
			e.printStackTrace();
		} catch (SessionException e) {
			log("bookPdlEventToDownload, !!!!! SessionException = "
					+ e.getMessage());
			e.printStackTrace();
		}

		isPdlBookingSuccess = true;

		log("bookPdlEventToDownload, end");
	}

	private void validation() {
		log("validation, start");

		log("validation, isPdlBrowseSuccess = " + isPdlBrowseSuccess);
		log("validation, gPdlAssetNameToBeBooked = " + gPdlAssetNameToBeBooked);
		log("validation, isOfferIdSuccess = " + isOfferIdSuccess);
		log("validation, gOfferId = " + gOfferId);
		log("validation, isDeliveryUrlSuccess = " + isDeliveryUrlSuccess);
		log("validation, gDeliveryUrl = " + gDeliveryUrl);
		log("validation, isPdlBookingSuccess = "
				+ isPdlBookingSuccess);
		log("validation, isPdlDownloadSuccess = "
				+ isPdlDownloadSuccess);
		log("validation, gPdlDownloadedEventName = " + gPdlDownloadedEventName);
		log("validation, isPdlBookedNDownloadedAssetMatch = "
				+ isPdlBookedNDownloadedAssetMatch);
		log("validation, gAssetNameFromPlannerDb = "
				+ gAssetNameFromPlannerDb);
		log("validation, gAssetDurationFromPlannerDb = "
				+ gAssetDurationFromPlannerDb);
		log("validation, gAssetSynopsisFromPlannerDb = "
				+ gAssetSynopsisFromPlannerDb);
		log("validation, gContentStatusFromPlannerDb = "
				+ gContentStatusFromPlannerDb);
		log("validation, isFlashWriteSuccess = " + isFlashWriteSuccess);

		if (gContentStatusFromPlannerDb == ContentStatus.COMPLETE) {
			log("validation, ContentStatus.COMPLETE");
		}

		if ((isPdlBrowseSuccess == true) 
				&& (isOfferIdSuccess == true)
				&& (isDeliveryUrlSuccess == true)
				&& (isPdlBookingSuccess == true)
				&& (isPdlDownloadSuccess == true)
				&& (isPdlBookedNDownloadedAssetMatch == true)
				&& (gAssetNameFromPlannerDb != null)
				&& (gAssetDurationFromPlannerDb != 0)
				//&& (gAssetSynopsisFromPlannerDb != null)
				&& (gContentStatusFromPlannerDb == ContentStatus.COMPLETE)
				&& (isFlashWriteSuccess == true)) {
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

		cleanupRmdOfferIDQuery();

		cleanupRmdDeliveryURLQuery();

		cleanupRmdSynopsisQuery();		

		cleanupRmdBasecontentAndContentStatusQuery();

		cleanupDeregisterSessListener();

		gPdlDownloadedEventLoc = null;
		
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

		System.gc();

		log("cleanupSearch, end");
	}

	private void cleanupPdlBrowseSearch() {
		log("cleanupPdlBrowseSearch, start");

		cleanupSearch();

		log("cleanupPdlBrowseSearch, end");
	}

	private void cleanupPdlDownloadedListingSearch() {
		log("cleanupPdlDownloadedListingSearch, start");

		cleanupSearch();
		dvrFilterArray = null;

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

	private void cleanupRmdOfferIDQuery() {
		log("cleanupRmdOfferIDQuery, start");

		cleanupRmdQuery();

		log("cleanupRmdOfferIDQuery, end");
	}

	private void cleanupRmdDeliveryURLQuery() {
		log("cleanupRmdDeliveryURLQuery, start");

		cleanupRmdQuery();

		log("cleanupRmdDeliveryURLQuery, end");
	}

	private void cleanupRmdSynopsisQuery() {
		log("cleanupRmdSynopsisQuery, start");

		cleanupRmdQuery();

		log("cleanupRmdSynopsisQuery, end");
	}

	private void cleanupRmdBasecontentAndContentStatusQuery() {
		log("cleanupRmdBasecontentAndContentStatusQuery, start");

		cleanupRmdQuery();

		log("cleanupRmdBasecontentAndContentStatusQuery, end");
	}

	private void cleanupDeregisterSessListener() {
		log("cleanupDeregisterSessListener, end");

		// de-register session status listener
		if (sessionMangr != null) {
			try {
				log("cleanupDeregisterSessListener, deregisterSessionListener called");
				sessionMangr.deregisterSessionListener(this);
			} catch (InvalidParameterException e) {
				log("cleanupDeregisterSessListener, !!!!! InvalidParameterException on deregisterSessionListener  = "
						+ e.getMessage());
				e.printStackTrace();
			}
		}

		sessionMangr = null;
		xtvManager = null;
		bookingOptions = null;
		sessionCfg = null;

		log("cleanupDeregisterSessListener, end");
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

	private void getOfferIdMetadata(MetadataDescriptor metadataDescriptor) {
		BaseOffer baseOffer = null;

		log("getOfferIdMetadata, start");

		try {
			baseOffer = (BaseOffer) metadataDescriptor
					.getProperty(MetadataPropertyType.PROPERTY_BASE_OFFER);
			gOfferId = baseOffer.getOfferId(); // used later for getting
												// delivery_url for booking
			isOfferIdSuccess = true;

			if ((gOfferId != 0)) {
				log("getOfferIdMetadata, getOfferId = "
						+ baseOffer.getOfferId() + ", gOfferId = " + gOfferId);

				// call offer id rmd query dispose here
				log("getOfferIdMetadata, cleanupRmdOfferIDQuery called");
				cleanupRmdOfferIDQuery();

				// perform rmd query for content url PROPERTY_CONTENT_URI for
				// offerId received
				log("getOfferIdMetadata, performRmdQueryToGetContentUrl called");
				performRmdQueryToGetContentUrl();
			}
		} catch (IllegalArgumentException e) {
			log("IllegalArgumentException on getProperty for base offer !!!!! = "
					+ e.getMessage());
			e.printStackTrace();
		} catch (MetadataException e) {
			log("MetadataException on getProperty for base offer !!!!! = "
					+ e.getMessageId());
			e.printStackTrace();
		}

		log("getOfferIdMetadata, end");
	}

	private void getDeliveryUrlMetadata(MetadataDescriptor metadataDescriptor) {
		ContentDelivery deliveryList = null;

		log("getDeliveryUrlMetadata, start");

		try {
			deliveryList = (ContentDelivery) metadataDescriptor
					.getProperty(MetadataPropertyType.PROPERTY_CONTENT_INSTANCE_DELIVERY);

			if (deliveryList != null) {
				log("getDeliveryUrlMetadata, deliveryList.getDeliveryType = "
						+ deliveryList.getDeliveryType());
				gDeliveryUrl = deliveryList.getUri(); // used later for booking
				isDeliveryUrlSuccess = true;

				log("getDeliveryUrlMetadata, deliveryList getUri = "
						+ deliveryList.getUri() + ", gDeliveryUrl = "
						+ gDeliveryUrl);

				// call delivery URL rmd query dispose here
				log("getDeliveryUrlMetadata, cleanupRmdDeliveryURLQuery called");
				cleanupRmdDeliveryURLQuery();

				// perform rmd query for synopsis and short synopsis
				log("getDeliveryUrlMetadata, performRmdQueryToGetSynopsis called");
				performRmdQueryToGetSynopsis();

			} else {
				log("getDeliveryUrlMetadata, deliveryList is null !!!!!");
			}
		} catch (IllegalArgumentException e) {
			log("IllegalArgumentException on getProperty for delivery url !!!!! = "
					+ e.getMessage());
			e.printStackTrace();
		} catch (MetadataException e) {
			log("MetadataException on getProperty for delivery url !!!!! = "
					+ e.getMessageId());
			e.printStackTrace();
		}

		log("getDeliveryUrlMetadata, end");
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
			String rmdSynopsis = (String) metadataDescriptor
					.getProperty(MetadataPropertyType.PROPERTY_SYNOPSIS);

			if (rmdSynopsis != null) {
				log("getSynopsisMetadata, rmdSynopsis = " + rmdSynopsis);
				gSynopsis = rmdSynopsis;
				isSynopsisSuccess = true;
				if(isRequestFromPlanner == true){
					gAssetSynopsisFromPlannerDb = rmdSynopsis;
					log("getSynopsisMetadata, gAssetSynopsisFromPlannerDb = " + gAssetSynopsisFromPlannerDb);
					isRequestFromPlanner = false;
				}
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

	public void sessionStatusChanged(Session session,
			SessionStatus sessionStatus) {
		log("sessionStatusChanged, start <<<<<<<<<<<<<<<<<<<<<<<<<");

		printSessionStatus(sessionStatus);

		// perform search for downloaded asset
		if ((sessionStatus.getSessionStatus() == SessionStatus.DESTROYED)
				&& (isPdlBookingSuccess == true)) {
			performSearchToListPdlDownloadedAsset();
		}

		log("sessionStatusChanged, end");
	}

	private void printSessionStatus(SessionStatus sessionStatus) {
		log("printSessionStatus, sessionStatus = "
				+ sessionStatus.getSessionStatus());

		switch (sessionStatus.getSessionStatus()) {
		case SessionStatus.PENDING:
			log("printSessionStatus, SessionStatus.PENDING = "
					+ SessionStatus.PENDING);
			break;

		case SessionStatus.STARTED:
			log("printSessionStatus, SessionStatus.STARTED = "
					+ SessionStatus.STARTED);
			break;

		case SessionStatus.STOPPED:
			log("printSessionStatus, SessionStatus.STOPPED = "
					+ SessionStatus.STOPPED);
			break;

		case SessionStatus.DOWNLOAD_PROGRESS:
			log("printSessionStatus, SessionStatus.DOWNLOAD_PROGRESS = "
					+ SessionStatus.DOWNLOAD_PROGRESS);
			break;

		case SessionStatus.ERROR_OCCURED:
			log("printSessionStatus, SessionStatus.ERROR_OCCURED = "
					+ SessionStatus.ERROR_OCCURED);
			break;

		case SessionStatus.WAITING_FOR_RETRY:
			log("printSessionStatus, SessionStatus.WAITING_FOR_RETRY = "
					+ SessionStatus.WAITING_FOR_RETRY);
			break;

		case SessionStatus.RETRY_ATTEMPT:
			log("printSessionStatus, SessionStatus.RETRY_ATTEMPT = "
					+ SessionStatus.RETRY_ATTEMPT);
			break;

		case SessionStatus.TRANSFER_COMPLETED:
			log("printSessionStatus, SessionStatus.TRANSFER_COMPLETED = "
					+ SessionStatus.TRANSFER_COMPLETED);
			break;

		case SessionStatus.DESTROYED:
			log("printSessionStatus, SessionStatus.DESTROYED = "
					+ SessionStatus.DESTROYED);
			break;

		case SessionStatus.REDIRECT_ATTEMPT:
			log("printSessionStatus, SessionStatus.REDIRECT_ATTEMPT = "
					+ SessionStatus.REDIRECT_ATTEMPT);
			break;

		case SessionStatus.TRANSFER_SUMMARY:
			log("printSessionStatus, SessionStatus.TRANSFER_SUMMARY = "
					+ SessionStatus.TRANSFER_SUMMARY);
			break;

		default:
			log("printSessionStatus, default value !!!!!");
			break;

		}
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
								if (isOfferIdSuccess == false) {
									log("notifyMetadataResponse, <<<<<< for OfferId request >>>>>>");
									// offer id
									getOfferIdMetadata(metadataDescriptor);

								} else if (isDeliveryUrlSuccess == false) {
									log("notifyMetadataResponse, <<<<<< for delivery URL request >>>>>>");
									// delivery or content url
									getDeliveryUrlMetadata(metadataDescriptor);

								} else if (isSynopsisSuccess == false) {
									log("notifyMetadataResponse, <<<<<< for synopsis request >>>>>>");
									// synopsis & short synopsis
									getSynopsisMetadata(metadataDescriptor);

									// cleanup synopsis RMD request
									cleanupRmdSynopsisQuery();
								} else {
									log("notifyMetadataResponse, <<<<<< for base content and contant status request >>>>>>");

									// base content
									getBaseContentMetadata(metadataDescriptor);

									// content status
									getContentStatusMetadata(metadataDescriptor);

									// synopsis or asset description
									isRequestFromPlanner = true;
									getSynopsisMetadata(metadataDescriptor);

									// call base content rmd query dispose here
									log("notifyMetadataResponse, cleanupRmdBasecontentAndContentStatusQuery called");
									cleanupRmdBasecontentAndContentStatusQuery();
								}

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

	
	private void writeToFlash(){
		log("writeToFlash, start");
				
		FFSManager ffsManager = FFSManager.getInstance();
		String fileName = "DroidSinglePDLDwnLedList.bin";
		int fileSize = 1024;		
		
		try {
			// open/create file in read and write mode
			log("writeToFlash, ffsManager.getFile() called");
			FFSFile ffsFile = ffsManager.getFile(fileName, ffsManager.FILE_MODE_READ_WRITE, fileSize);
			if(ffsFile != null){
				// write to flash
				log("writeToFlash, PDL downloaded event name and its metadata to be written to flash are:");								
				log("writeToFlash, gAssetNameFromPlannerDb = " + gAssetNameFromPlannerDb);
				//log("writeToFlash, gAssetDurationFromPlannerDb = " + gAssetDurationFromPlannerDb);
				//log("writeToFlash, genreCategory = " + genreCategory);
				//log("writeToFlash, downloadStatus = " + downloadStatus);
				//log("writeToFlash, gAssetSynopsisFromPlannerDb = " + gAssetSynopsisFromPlannerDb);
								
				log("writeToFlash, ffsFile.write() called");
				ffsFile.write(gAssetNameFromPlannerDb.getBytes(), gAssetNameFromPlannerDb.length(), 0);
				
				//ffsFile.write(gAssetSynopsisFromPlannerDb.getBytes(), gAssetSynopsisFromPlannerDb.length(), gAssetNameFromPlannerDb.length());
						
				isFlashWriteSuccess = true;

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
/* commented as its enabled for testing purpose
	private void readFromFlash(){
		log("readFromFlash, start");
		//isFlashReadSuccess = true;
		String gPdlAssetNameReadFrmFlash;
		//String gPdlAssetSynopsisReadFrmFlash;
		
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
					//isFlashReadSuccess = false;
				}
				
				
				// pdl asset synopsis
				//if(gPdlAssetSynopsisReadFrmFlash != null){
				//	log("readFromFlash, gPdlAssetSynopsisReadFrmFlash = " + gPdlAssetSynopsisReadFrmFlash);					
				//}else{
				//	log("readFromFlash, gPdlAssetSynopsisReadFrmFlash is null !!!!!");
					//isFlashReadSuccess = false;
				//}				
				
				// flash file delete is called in other test case were read flash done 
				if(ffsFile != null){
					log("readFromFlash, ffsFile.delete() - called");
					ffsFile.delete();
				}				
				
			}else{
				log("readFromFlash, ffsFile is NULL !!!!!");
			}
			
		} catch (IllegalArgumentException e) {
			//isFlashReadSuccess = false;
			log("readFromFlash, IllegalArgumentException !!!!! = "
					+ e.getMessage());
			e.printStackTrace();
		} catch (FFSException e) {
			//isFlashReadSuccess = false;
			log("readFromFlash, FFSException !!!!! = "
					+ e.getMessage());
			e.printStackTrace();
		}
		
		log("readFromFlash, end");
	}
*/	
	private void log(String msg) {
		TestLog.debug(TN + msg);
		//System.out.println(TN + msg);
	}
}
