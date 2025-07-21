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
 * 	 File Name			:	 ListDLedAssetNVerifyMDFrmFile.java            
 * 	 Author				:	 Ajayk                  
 * 	 Date				:	 Aug 27, 2015           
 *****************************************************************************/
package com.nds.droid.app.testcases.EMD_AftMigration;

import java.util.Hashtable;

import com.nds.core.content.Content;
import com.nds.core.content.ContentOriginType;
import com.nds.core.content.ContentSourceType;
import com.nds.core.epg.droid.MetadataProperties;
import com.nds.droid.app.helper.Constants;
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
 * Title: Test to fetch and validate metadata of downloaded asset and delete the
 * asset
 * 
 * Steps: 1)perform to search downloaded asset 2.) Perform RMD query to fetch
 * asset Name,duration,genre category,download status,synopsis 3.) read metadata
 * from file and varify against fetched metadata. 4.) delete the downloaded
 * asset 5.) Pass the test case if validation is successful else Fail.
 * 
 * 
 * Validation: - 1.) Asset name fetch from file and planner db should match 2.)
 * Asset duration should be same 3.) Asset synopsis should be same 4.) Asset
 * genre should be same 5.) download status should be same
 * 
 */

public class ListDLedAssetNVerifyMDFrmFile extends TestCase implements
		GlobalSearchListener, MetadataRequestListener {

	private static final int MAX_RESULTS = 5;
	private static final int PAGE_SIZE = 5;
	private String TN = "ListDLedAssetNVerifyMDFrmFile, ";
	private ContentOriginFilter[] originFilters;
	private DVRFilter[] dvrFilterArray;
	private GlobalSearchFilter gsFilter;
	private SortCriteria sortCriteria;
	private GlobalSearchManager gsManger;
	private GlobalSearchProvider gsProvider;
	private GlobalSearchResultList gsResultList;
	private EventLocator gPdlDownloadedEventLoc;
	private MetadataManager mMgr;
	private RequestInfo requestInfo;
	private ParamBag paramBag;
	private MetadataRequest metadataRequest;
	private MetadataDescriptor metadataDescriptor;
	private MetadataProperties outMetadataProperties;
	private XTVManager xtvManager;

	private String gPdlDownloadedEvent;
	private boolean gSynopsisSuccess;
	private Hashtable hashtable;
	private String gAssetNameFromPlannerDb;
	private long gAssetDurationFromPlannerDb;
	private String gAssetSynopsisFromPlannerDb;
	private boolean baseContentGot;
	private int gAssetRatingFromPlannerdb;

	// for validation
	private String fEventName;
	private int fEventDuration;
	private int fDownloadStatus;
	private String fEventSynopsis;
	private int fGenreCategory;
	private int gAssetGenreCategory;
	private int gAssetDownLoadStatus;

	/*
	 * search downloaded asset and retrieve all metadata like genre
	 * category,synopsis,title etc..
	 */
	public boolean init(String sequenceId, TestCaseParam param) {
		log(TN + "init, start");
		setFilterForPlannerAsset();
		performSearch(gsFilter, sortCriteria);
		log(TN + "init, end ");
		stall(6000);
		return true;
	}

	/*
	 * Read the metadat from file
	 */

	public void execute() {
		outMetadataProperties = new MetadataProperties();
		readPdlMetadataFromFile(outMetadataProperties);
		stall(3000);
	}

	/*
	 * validat the result Delete the downloaded asset
	 */
	public void unInit() {
		// validate the result
		log(TN + "uninit starts");
		boolean result = validation();
		log(TN + "result = " + result);
		deletePdlDownloadedAsset();
		cleanupPdlDownloadedListingSearch();
		cleanupSearch();
		if (result == true)
			setResult(PASS);
		else {
			setResult(FAIL);
		}
		if (xtvManager != null) {
			xtvManager = null;
		}
		gPdlDownloadedEventLoc = null;
	}

	private void setFilterForPlannerAsset() {
		log(TN + "setFilterForPlannerAsset, start");
		originFilters = new ContentOriginFilter[1];
		int[] origins = new int[1];

		// set origin filters to list pdl downloaded assets
		originFilters[0] = ContentOriginFilter
				.getContentOriginFilter(SourceType.RECORDED);
		origins[0] = ContentOriginType.LOCAL;
		originFilters[0].setOrigin(origins);
		log(TN + "origin filters set");

		dvrFilterArray = new DVRFilter[1];
		dvrFilterArray[0] = DVRFilter.getDVRFilter();
		dvrFilterArray[0]
				.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_DOWNLOAD);
		dvrFilterArray[0]
				.setEventStatus(ContentFilterConstants.EVENT_STATUS_DOWNLOADED_MASK);
		dvrFilterArray[0]
				.setClassificationType(ContentFilterConstants.CONTENT_CLASSIFICATION_FILTER_MASK_REGULAR);
		log(TN + "dvrFilterArray set");

		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		gsFilter.setContentOriginFilters(originFilters);
		gsFilter.setDVRFilters(dvrFilterArray);
		gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL);
		gsFilter.setSource(SourceType.ALL);
		gsFilter.setSearchLanguage("eng");
		gsFilter.setTimeLimit(Constants.WAIT_TIME_6_SEC);
		gsFilter.setMaxResults(MAX_RESULTS);
		gsFilter.setThreshold(MAX_RESULTS);
		sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_START_TIME);

		log(TN + "getPlannerAsset, end");
	}

	private void performSearch(GlobalSearchFilter gsFilter2,
			SortCriteria sortCriteria2) {
		log(TN + "performSearch, start");

		try {
			gsManger = GlobalSearchManager.getInstance();
			gsProvider = gsManger.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);

			log(TN
					+ "performSearch, startSearch called >>>>>>>>>>>>>>>>>>>>>>>>>>>");
			gsProvider.startSearch();

		} catch (GlobalSearchException e) {
			log(TN
					+ "performSearch, !!!!! GlobalSearchException on startSearch = "
					+ e.getMessageId() + "e.getMessage = " + e.getMessage());
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			log(TN
					+ "performSearch, !!!!! IllegalArgumentException on getGlobalSearchProvider = "
					+ e.getMessage());
			e.printStackTrace();
		}

		log(TN + "performSearch, end");
	}

	private int readPdlMetadataFromFile(MetadataProperties outMetadataProperties) {
		int fReadStatus = -1;
		Metadata mData = Metadata.getInstance();
		log(TN + "readPdlMetadataFromFile, start");
		try {
			log(TN
					+ "readPdlMetadataFromFile, mData.readPdlMetadataFromFile called");
			log(TN + "readPdlMetadataFromFile filePath = "
					+ EMD_AftMigrationSuite.pdl_FilePath);
			fReadStatus = mData.readPdlMetadataFromFile(
					EMD_AftMigrationSuite.pdl_FilePath, outMetadataProperties);
			log(TN + "readPdlMetadataFromFile, event name = "
					+ outMetadataProperties.getEventName());
			fEventName = outMetadataProperties.getEventName();
			log(TN + "readPdlMetadataFromFile, duration = "
					+ outMetadataProperties.getDuration());
			fEventDuration = outMetadataProperties.getDuration();
			log(TN + "readPdlMetadataFromFile, getGenreCategory = "
					+ outMetadataProperties.getGenreCategory());
			fGenreCategory = outMetadataProperties.getGenreCategory();
			log(TN + "readPdlMetadataFromFile, getDownloadStatus = "
					+ outMetadataProperties.getDownloadStatus());
			fDownloadStatus = outMetadataProperties.getDownloadStatus();
			log(TN + "readPdlMetadataFromFile, getEventSynopsis = "
					+ outMetadataProperties.getEventSynopsis());
			fEventSynopsis = outMetadataProperties.getEventSynopsis();

		} catch (InvalidParameterException e) {
			log(TN
					+ "readPdlMetadataFromFile, InvalidParameterException msgId = "
					+ e.getMessageId());
			e.printStackTrace();
		}
		log(TN + "readPdlMetadataFromFile, end, fReadStatus = " + fReadStatus);
		return (fReadStatus);
	}

	private void deletePdlDownloadedAsset() {

		log(TN + "deletePdlDownloadedAsset, start");
		xtvManager = XTVManager.getInstance();
		if (xtvManager != null) {
			try {
				log(TN + "deletePdlDownloadedAsset, cancelXTVEvent called");
				xtvManager.cancelXTVEvent(gPdlDownloadedEventLoc,
						CancelOption.DELETE);
			} catch (InvalidParameterException e) {
				log(TN
						+ "deletePdlDownloadedAsset, !!!!! InvalidParameterException on cancelXTVEvent  = "
						+ e.getMessage());
				e.printStackTrace();
			} catch (BookingException e) {
				log(TN
						+ "deletePdlDownloadedAsset, !!!!! BookingException on cancelXTVEvent = "
						+ e.getMessage());
				e.printStackTrace();
			}
		} else {
			log(TN + "deletePdlDownloadedAsset, xtvManager is null !!!!!");
		}

		log(TN + "deletePdlDownloadedAsset, end");
	}

	private boolean validation() {
		log(TN + " validation , gAssetNameFromPlannerDb = "
				+ gAssetNameFromPlannerDb);
		log(TN + " validation , fEventName = " + fEventName);
		log(TN + " validation , gAssetDurationFromPlannerDb = "
				+ gAssetDurationFromPlannerDb);
		log(TN + " validation , fEventDuration = " + fEventDuration);
		log(TN + " validation , gAssetSynopsisFromPlannerDb = "
				+ gAssetSynopsisFromPlannerDb);
		log(TN + " validation , fEventSynopsis = " + fEventSynopsis);
		log(TN + " validation , gAssetGenreCategory = " + gAssetGenreCategory);
		log(TN + " validation , fGenreCategory = " + fGenreCategory);
		log(TN + " validation , gAssetDownLoadStatus = " + gAssetDownLoadStatus);
		log(TN + " validation , fDownloadStatus = " + fDownloadStatus);

		if ((gAssetNameFromPlannerDb == fEventName)
				&& (gAssetDurationFromPlannerDb == fEventDuration)
				&& (gAssetSynopsisFromPlannerDb == fEventSynopsis)
				&& (gAssetGenreCategory == fGenreCategory)
				&& (gAssetDownLoadStatus == fDownloadStatus)) {
			return true;
		} else {
			return false;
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
						log(TN + "notifyMetadataResponse, mdList.Size = "
								+ mdList.size());
						if (mdList.size() > 0) {

							try {
								metadataDescriptor = (MetadataDescriptor) mdList
										.elementAt(0);

								log(TN
										+ "notifyMetadataResponse, <<<<<< metadataDescriptor is got  >>>>>>");
								// synopsis & short synopsis
								if (baseContentGot == false) {
									log(TN
											+ "notifyMetadataResponse, <<<<<< for base content and contant status request >>>>>>");
									getBaseContentMetadata(metadataDescriptor);
									getContentStatusMetadata(metadataDescriptor);

									// cleanup synopsis RMD request
									log(TN
											+ "notifyMetadataResponse, cleanupRmdBasecontentAndContentStatusQuery called");
									MetadataList genreList = (MetadataList) metadataDescriptor
											.getProperty(MetadataPropertyType.PROPERTY_GENRE_LIST);
									log("Genre: GenreName "
											+ ((Genre) genreList.get(0))
													.getName());
									log("Genre: category "
											+ ((Genre) genreList.get(0))
													.getCategory()
													.getCategory());
									gAssetGenreCategory = ((Genre) genreList
											.get(0)).getCategory()
											.getCategory();
									log("Genre: category mask "
											+ ((Genre) genreList.get(0))
													.getCategory()
													.getCategoryMask());
									cleanupRmdBasecontentAndContentStatusQuery();
									log(TN
											+ "notifyMetadataResponse, performRmdQueryToGetSynopsis called");
									performRmdQueryToGetSynopsis();
								} else if (gSynopsisSuccess == false) {
									log(TN
											+ "notifyMetadataResponse, <<<<<< for synopsis request >>>>>>");
									getSynopsisMetadata(metadataDescriptor);
									cleanupRmdSynopsisQuery();
								}

							} catch (IllegalArgumentException e) {
								log(TN
										+ "notifyMetadataResponse, !!!!! IllegalArgumentException = "
										+ e.getMessage());
							} catch (MetadataException e) {
								log(TN
										+ "notifyMetadataResponse, !!!!! MetadataException = "
										+ e.getMessage());
								e.printStackTrace();
							}
						} else {
							log(TN
									+ "notifyMetadataResponse, mdList.size() ise ZERO !!!!!");
						}
					} else {
						log(TN + "notifyMetadataResponse, mdList is null !!!!!");
					}
					break;

				case MetadataRequestStatus.FAILURE:
					log(TN
							+ "notifyMetadataResponse, FAILURE mdReqSt.getStatus = "
							+ reqStatus.getStatus());
					break;

				case MetadataRequestStatus.PARTIAL:
					log(TN
							+ "notifyMetadataResponse, PARTIAL mdReqSt.getStatus = "
							+ reqStatus.getStatus());
					break;

				case MetadataRequestStatus.TIMEDOUT:
					log(TN
							+ "notifyMetadataResponse, TIMEDOUT mdReqSt.getStatus = "
							+ reqStatus.getStatus());
					break;

				default:
					log(TN
							+ "notifyMetadataResponse, !!!!! default mdReqSt.getStatus = "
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

	private void cleanupRmdBasecontentAndContentStatusQuery() {
		log(TN + "cleanupRmdBasecontentAndContentStatusQuery, start");

		cleanupRmdQuery();

		log(TN + "cleanupRmdBasecontentAndContentStatusQuery, end");
	}

	private void cleanupRmdQuery() {
		log(TN + "cleanupRmdQuery, start");

		if (metadataRequest != null) {
			try {
				log(TN + "cleanupRmdQuery, metadataRequest.destroy called");
				metadataRequest.destroy();
			} catch (MetadataException e) {
				log(TN
						+ "cleanupRmdQuery, !!!!! MetadataException on destroy = "
						+ e.getMessageId());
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

	private void getContentStatusMetadata(MetadataDescriptor metadataDescriptor) {
		int contentStatus;

		log(TN + "getContentStatusMetadata, start");

		try {
			contentStatus = ((Integer) metadataDescriptor
					.getProperty(MetadataPropertyType.PROPERTY_CONTENT_STATUS))
					.intValue();

			log(TN + "getContentStatusMetadata, contentStatus = "
					+ contentStatus);

			if (contentStatus == ContentStatus.COMPLETE) {
				log(TN + "getBaseContentMetadata, ContentStatus.COMPLETE");
			} else if (contentStatus == ContentStatus.CORRUPTED) {
				log(TN + "getBaseContentMetadata, ContentStatus.CORRUPTED");
			} else if (contentStatus == ContentStatus.PARTIAL) {
				log(TN + "getBaseContentMetadata, ContentStatus.PARTIAL");
			} else if (contentStatus == ContentStatus.ILLEGAL) {
				log(TN + "getBaseContentMetadata, ContentStatus.ILLEGAL");
			} else if (contentStatus == ContentStatus.NO_CONTENT) {
				log(TN + "getBaseContentMetadata, ContentStatus.NO_CONTENT");
			}

		} catch (IllegalArgumentException e) {
			log(TN
					+ "IllegalArgumentException on getProperty for content status !!!!! = "
					+ e.getMessage());
			e.printStackTrace();
		} catch (MetadataException e) {
			log(TN
					+ "MetadataException on getProperty for content status !!!!! = "
					+ e.getMessageId());
			e.printStackTrace();
		}

		log(TN + "getContentStatusMetadata, end");
	}

	private void getBaseContentMetadata(MetadataDescriptor metadataDescriptor) {
		BaseContent baseContent;

		log(TN + "getBaseContentMetadata, start");
		log(TN
				+ "getBaseContentMetadata, <<<<<< for base content request >>>>>>");

		try {
			baseContent = (BaseContent) metadataDescriptor
					.getProperty(MetadataPropertyType.PROPERTY_BASE_CONTENT);
			baseContentGot = true;
			if (baseContent != null) {

				gAssetNameFromPlannerDb = baseContent.getTitle(); // later used
																	// for
																	// validation
				gAssetDurationFromPlannerDb = baseContent.getDuration(); // later
																			// used
																			// for
																			// validation
				gAssetRatingFromPlannerdb = baseContent.getParentalRating();

				log(TN + "getBaseContentMetadata, title = "
						+ baseContent.getTitle()
						+ " or gAssetNameFromPlannerDb = "
						+ gAssetNameFromPlannerDb);
				log(TN + "getBaseContentMetadata, duration = "
						+ baseContent.getDuration()
						+ " or gAssetDurationFromPlannerDb = "
						+ gAssetDurationFromPlannerDb);
				log(TN + "getBaseContentMetadata, parental rating = "
						+ baseContent.getParentalRating()
						+ " gAssetRatingFromPlannerdb = "
						+ gAssetRatingFromPlannerdb);
			} else {
				log(TN + "getBaseContentMetadata, baseContent is null !!!!!");
			}
		} catch (IllegalArgumentException e) {
			log(TN
					+ "IllegalArgumentException on getProperty for base content !!!!! = "
					+ e.getMessage());
			e.printStackTrace();
		} catch (MetadataException e) {
			log(TN
					+ "MetadataException on getProperty for base content !!!!! = "
					+ e.getMessageId());
			e.printStackTrace();
		}

		log(TN + "getBaseContentMetadata, end");
	}

	private void cleanupRmdSynopsisQuery() {
		log(TN + "cleanupRmdSynopsisQuery, start");

		cleanupRmdQuery();

		log(TN + "cleanupRmdSynopsisQuery, end");
	}

	private void getSynopsisMetadata(MetadataDescriptor metadataDescriptor) {
		String synopsis = null;

		log(TN + "getSynopsisMetadata, start");
		try {
			// synopsis
			synopsis = (String) metadataDescriptor
					.getProperty(MetadataPropertyType.PROPERTY_SYNOPSIS);
			if (synopsis != null) {
				log(TN + "getSynopsisMetadata, synopsis = " + synopsis);
				gSynopsisSuccess = true;
				gAssetSynopsisFromPlannerDb = synopsis;
			} else {
				log(TN + "getSynopsisMetadata, synopsis is null !!!!!");
			}
		} catch (IllegalArgumentException e) {
			log(TN
					+ "IllegalArgumentException on getProperty for synopsis !!!!! = "
					+ e.getMessage());
			e.printStackTrace();
		} catch (MetadataException e) {
			log(TN + "MetadataException on getProperty for synopsis !!!!! = "
					+ e.getMessageId());
			e.printStackTrace();
		}
		log(TN + "getSynopsisMetadata, end");
	}

	private void performRmdQueryToGetSynopsis() {
		log(TN + "performRmdQueryToGetSynopsis, start");
		log(TN + "performRmdQueryToGetSynopsis, gEventLoc = "
				+ gPdlDownloadedEventLoc);

		if (gPdlDownloadedEventLoc != null) {
			mMgr = MetadataManager.getInstance();
			requestInfo = mMgr.createRequestInfo();
			int[] paramArr = new int[2];

			hashtable = new Hashtable();
			log(TN + "performRmdQueryToGetSynopsis, hash table created");
			log(TN + "performRmdQueryToGetSynopsis, PDLRebootSuite.regionID = "
					+ EMD_AftMigrationSuite.regionID);
			log(TN
					+ "performRmdQueryToGetSynopsis, PDLRebootSuite.catalogueID = "
					+ EMD_AftMigrationSuite.catalogueID);
			log(TN + "performRmdQueryToGetSynopsis, PDLRebootSuite.currency = "
					+ EMD_AftMigrationSuite.currency);
			hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
					EMD_AftMigrationSuite.regionID);
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					new Integer(EMD_AftMigrationSuite.catalogueID).toString());
			hashtable.put(new Integer(MetadataFilterTypes.CURRENCY),
					new String(EMD_AftMigrationSuite.currency));
			hashtable.put(new Integer(MetadataFilterTypes.CA_SYSTEM_ID),
					new Long(EMD_AftMigrationSuite.caSystemID));
			hashtable.put(new Integer(MetadataFilterTypes.LOCATOR),
					gPdlDownloadedEventLoc);

			try {
				log(TN + "performRmdQueryToGetSynopsis, setRequestData called");
				requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL,
						hashtable);

				paramArr[0] = MetadataPropertyType.PROPERTY_SYNOPSIS;
				paramArr[1] = MetadataPropertyType.PROPERTY_SHORT_SYNOPSIS;

				log(TN + "performRmdQueryToGetSynopsis, createParamBag called");
				paramBag = mMgr.createParamBag(paramArr);

				log(TN
						+ "performRmdQueryToGetSynopsis, createMetadataRequest called");
				metadataRequest = mMgr.createMetadataRequest(requestInfo,
						paramBag);

				log(TN
						+ "performRmdQueryToGetSynopsis, registerMetadataRequestListener called");
				metadataRequest.registerMetadataRequestListener(this);

				log(TN
						+ "performRmdQueryToGetSynopsis, metadataRequest.send called >>>>>>>>>>>>>>>>>>>>>>>");
				metadataRequest.send();

			} catch (IllegalArgumentException e) {
				log(TN
						+ "performRmdQueryToGetSynopsis, !!!!! IllegalArgumentException = "
						+ e.getMessage());
			} catch (MetadataException e) {
				log(TN
						+ "performRmdQueryToGetSynopsis, !!!!! MetadataException = "
						+ e.getMessageId());
			}

		} else {
			log(TN
					+ "performRmdQueryToGetSynopsis, event locatore is null !!!!!");
		}

		log(TN + "performRmdQueryToGetSynopsis, end");
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		log(TN + "onGlobalSearchStart start, status = " + status);

		if (status == SearchStatus.INITIATED) {
			log(TN + "onGlobalSearchStart, Search INITIATED");
		}

		if (status == SearchStatus.IN_PROGRESS) {
			log(TN + "onGlobalSearchStart, Search IN_PROGRESS");
		}

		if (status == SearchStatus.COMPLETED) {
			log(TN
					+ "onGlobalSearchStart, Search COMPLETED <<<<<<<<<<<<<<<<<<<<<<<<<<");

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
					log(TN
							+ "onGlobalSearchRetrieval, stopSearch called on ZERO result count !!!!!!!!!!!!!");
					gsProvider.stopSearch();
				}
			} catch (GlobalSearchException e) {
				log(TN
						+ "onGlobalSearchStart, !!!!! GlobalSearchException on getResultCount or retrievePage "
						+ e.getMessageId() + " message " + e.getMessage());
				e.printStackTrace();
			} catch (IllegalArgumentException e) {
				log(TN
						+ "onGlobalSearchStart, !!!!! IllegalArgumentException on retrievePage "
						+ e.getMessage());
				e.printStackTrace();
			}
		}

		log(TN + "onGlobalSearchStart end");
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		log(TN + "onGlobalSearchClose, start, status = " + status);

		if (status == SearchStatus.DISPOSE_SUCCESS) {
			log(TN + "onGlobalSearchClose, Search DISPOSE_SUCCESS");
		}

		log(TN + "onGlobalSearchClose, end");
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		SearchResultItem gsResult;

		log(TN + "onGlobalSearchRetrieval, start, status = " + status);

		try {
			gsResultList = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			log(TN
					+ "onGlobalSearchRetrieval, !!!!! GlobalSearchException on getSearchResultList, id = "
					+ e.getMessageId());
		}
		log(TN + "onGlobalSearchRetrieval, gsResultList.size = "
				+ gsResultList.size());
		if ((gsResultList != null) && (gsResultList.size() > 0)) {

			for (int i = 0; i < gsResultList.size(); i++) {
				gsResult = (SearchResultItem) gsResultList.elementAt(i);

				if (gsResult != null) {
					Content content = gsResult.getContent();

					if (content != null) {
						// enable below log on failure to debug
						// log(TN + "onGlobalSearchRetrieval, Content Source = "
						// + content.getSource());

						switch (content.getSource()) {

						case ContentSourceType.TYPE_DOWNLOADED:
							PDLEvent pdlEvent = (PDLEvent) content;
							gAssetDownLoadStatus = ContentSourceType.TYPE_DOWNLOADED;
							log(TN
									+ "onGlobalSearchRetrieval, <<<<<<< list of PDL downloaded assets >>>>>>>");

							if (pdlEvent.getName() != null) {
								log(TN
										+ "onGlobalSearchRetrieval, pdl downloaded event name = "
										+ pdlEvent.getName());

								gPdlDownloadedEvent = pdlEvent.getName(); // used
																			// for
																			// validation

								gPdlDownloadedEventLoc = pdlEvent
										.getEventLocator(); // used later for
															// RMD query from
															// planner
															// DB(synopsis,
															// content status)

								if (gPdlDownloadedEvent != null) {
									log(TN
											+ "onGlobalSearchRetrieval, <<<<<<< PDL booked event  = >>>>>>>"
											+ gPdlDownloadedEvent);
								} else {
									log(TN
											+ "onGlobalSearchRetrieval, pdl downloaded event name is null !!!!!");
								}
							}
							// cleanup search done for pdl downloaded list
							log(TN
									+ "onGlobalSearchRetrieval, cleanupPdlDownloadedListingSearch called");
							cleanupPdlDownloadedListingSearch();

							// get metadata of downloaded asset
							log(TN
									+ "onGlobalSearchRetrieval, performRmdQueryFromPlannerDb called");
							log(TN
									+ "onGlobalSearchRetrieval, performRmdQueryFromPlannerDb gPdlDownloadedEventLoc = "
									+ gPdlDownloadedEventLoc);
							performRmdQueryFromPlannerDb();

							break;

						default:
							log(TN
									+ "onGlobalSearchRetrieval, default case !!!!!");
							break;
						}
					}
				} else {
					log(TN + "onGlobalSearchRetrieval, NULL gsResult !!!!!");
				}
			}
		} else {
			log(TN
					+ "onGlobalSearchRetrieval, gsResultList is null OR gsResultList.size() is ZERO !!!!!");
		}

		log(TN + "onGlobalSearchRetrieval, end");
	}

	private void performRmdQueryFromPlannerDb() {
		log(TN + "performRmdQueryFromPlannerDb, start");
		log(TN + "performRmdQueryFromPlannerDb, gPdlDownloadedEventLoc = "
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

				log(TN + "performRmdQueryFromPlannerDb, setRequestData called");
				requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL,
						hashtable);

				paramArr[0] = MetadataPropertyType.PROPERTY_BASE_CONTENT;
				paramArr[1] = MetadataPropertyType.PROPERTY_CONTENT_STATUS;
				paramArr[2] = MetadataPropertyType.PROPERTY_GENRE_LIST;

				log(TN + "performRmdQueryFromPlannerDb, createParamBag called");
				paramBag = mMgr.createParamBag(paramArr);

				log(TN
						+ "performRmdQueryFromPlannerDb, createMetadataRequest called");
				metadataRequest = mMgr.createMetadataRequest(requestInfo,
						paramBag);

				log(TN
						+ "performRmdQueryFromPlannerDb, registerMetadataRequestListener called");
				metadataRequest.registerMetadataRequestListener(this);

				log(TN
						+ "performRmdQueryFromPlannerDb, metadataRequest.send called >>>>>>>>>>>>>>>>>>>>>>>");
				metadataRequest.send();

			} catch (IllegalArgumentException e) {
				log(TN
						+ "performRmdQueryFromPlannerDb, !!!!! IllegalArgumentException = "
						+ e.getMessage());
			} catch (MetadataException e) {
				log(TN
						+ "performRmdQueryFromPlannerDb, !!!!! MetadataException = "
						+ e.getMessageId());
			}

		} else {
			log(TN
					+ "performRmdQueryFromPlannerDb, pdlDownloadedEventLoc is null !!!!!");
		}

		log(TN + "performRmdQueryFromPlannerDb, end");
	}

	private void cleanupPdlDownloadedListingSearch() {
		log(TN + "cleanupPdlDownloadedListingSearch, start");

		cleanupSearch();
		dvrFilterArray = null;

		log(TN + "cleanupPdlDownloadedListingSearch, end");
	}

	private void cleanupSearch() {
		log(TN + "cleanupSearch, start");

		if (gsProvider != null) {
			try {
				log(TN + "cleanupSearch, gsProvider.dispose called");
				gsProvider.dispose();
			} catch (GlobalSearchException e) {
				log(TN
						+ "cleanupSearch, !!!!! GlobalSearchException on dispose = "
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

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {

		log(TN + "onGlobalSearchStop, start status = " + status);

		if (status == SearchStatus.STOP_SUCCESS) {
			log(TN + "onGlobalSearchStop, Search STOP_SUCCESS");
		}

		if (status == SearchStatus.STOP_FAILED) {
			log(TN + "onGlobalSearchStop, Search STOP_FAILED");
		}

		try {
			log(TN + "onGlobalSearchStop, gsProvider.dispose called");
			gsProvider.dispose();
		} catch (GlobalSearchException e) {
			log(TN
					+ "onGlobalSearchStop, GlobalSearchException for gsProvider.dispose = "
					+ e.getMessage());
			e.printStackTrace();
		}

		log(TN + "onGlobalSearchStop, end");
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		log(TN + "onGlobalSearchError, start, status = " + status);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		log(TN + "onGlobalSearchExpand, start, status = " + status);
	}

	private void log(String msg) {
		TestLog.debug(" ::  " + msg);
	}
}
