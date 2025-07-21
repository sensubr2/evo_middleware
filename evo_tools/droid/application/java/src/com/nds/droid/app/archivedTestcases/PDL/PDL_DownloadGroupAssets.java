/*****************************************************************************
 *  
Copyright (c) 2015  : Cisco Video Technologies India Pvt Ltd.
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
 * 	 File Name			:	 PDL_DownloadGroupAssets.java            
 * 	 Author				:	 Vijay R                  
 * 	 Date				:	 Sep 29, 2015           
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
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.globalsearch.ContentOriginFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.globalsearch.SourceType;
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
import com.nds.epg.session.Session;
import com.nds.epg.session.SessionConfig;
import com.nds.epg.session.SessionException;
import com.nds.epg.session.SessionListener;
import com.nds.epg.session.SessionManager;
import com.nds.epg.session.SessionStatus;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.GroupContent;
import com.nds.epg.xtvsi.BookingCommitOptions;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.IPEvent;
import com.nds.epg.xtvsi.PDLEvent;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVManager;

/**
 * Title: Test to perform search operation to 1) List Group asset 2) List
 * episodes of Group asset along with Title, Start time and Duration for
 * episodes. Note: here search string("group20") is configured in droid.cfg as
 * per viasat CMDC config
 * 
 * steps: 1) Configure global search filter to list Group asset and perform the
 * search 2) Configure global search filter along with parent group locator to
 * list Group episodes and perform the search 3) for episodes, get episode
 * Title, episode start time and episode duration 4) download the episode of the
 * Group
 * 
 * validation: 1) Search should be complete 2) Search retrieval should have > 0
 * results(should list group asset that is configured in droid.cfg file) 3)
 * should list the episodes of group and should have valid Title, start time and
 * duration to pass testcase
 * 
 */

public class PDL_DownloadGroupAssets extends TestCase implements
		GlobalSearchListener, SessionListener, MetadataRequestListener {

	private String TN = "PDL_DownloadGroupAssets, ";

	public static final int MAX_RESULTS = 100;
	private static final int PAGE_SIZE = 50;
	private static final int MAX_TIME_FOR_DOWNLOAD = (8 * 60 * 1000);

	private GlobalSearchFilter gsFilter;
	private GlobalSearchFilter gsFilter1;
	private SortCriteria sortCriteria;
	private ContentOriginFilter[] originFilters = null;

	private GlobalSearchManager gsManger;
	private GlobalSearchProvider gsProvider;
	private GlobalSearchResultList gsResultList;

	private int gsTotalResultCount = 0;

	private Locator groupLocator;
	private boolean groupListAvailable = false;
	private int groupListCount = 0;
	private boolean groupEpisodesAvailable = false;
	private int groupEpisodesCount = 0;
	private boolean nonNullEpisodeName = true;
	private boolean nonZeroEpisodeStartTime = true;
	private boolean nonZeroEpisodeDuration = true;
	private IPEvent[] requiredIPEvent = null;
	private int downloadIndex = 0;
	private SessionManager sessionMangr;
	private XTVManager xtvManager;
	private String[] deliveryURI;
	private BookingOptions bookingOptions;
	private PDLEvent pdlEvent;
	private SessionConfig sessionCfg;
	private Session session;
	private boolean noExceptionInBookingFlow = false;
	private boolean bookingsuccess = false;
	private IPEvent[] globalPdlIPEvent = null;
	private EventLocator[] requiredLocator = null;
	private long[] requiredOfferID = null;
	private int storeIndex = 0;
	private MetadataManager mMgr;
	private RequestInfo requestInfo;
	private Hashtable hashtable;
	private ParamBag paramBag;
	private MetadataRequest metadataRequest;
	int sStatus = -1;
	private int downloadCompleted;
	private MetadataDescriptor metadataDescriptor;
	private boolean offerIdgot;
	private BaseOffer baseOffer;
	private boolean contentURLGot;

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = false;
		TestLog.info(TN + "init, start, pdlliteSetupReady = "
				+ PDLSuite.pdlliteSetupReady);

		globalPdlIPEvent = new IPEvent[MAX_RESULTS];
		requiredIPEvent = new IPEvent[2];
		requiredLocator = new EventLocator[2];
		requiredOfferID = new long[2];
		deliveryURI = new String[2];

		// set origin filters
		originFilters = new ContentOriginFilter[1];
		setOriginFilter(originFilters);

		// set global search filters
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		gsFilterForGroup(gsFilter, originFilters);

		// set sort filters
		sortCriteria = new SortCriteria();
		setSortCriteria(sortCriteria);

		// perform search for listing group assets
		TestLog.info(TN + "init, performSearch for Group List");
		performSearch(gsFilter, sortCriteria);

		status = true;
		stall(Constants.WAIT_TIME_30_SEC);

		TestLog.info(TN + "init, end");
		return status;
	}

	public void execute() {
		TestLog.info(TN + "execute, entry");

		TestLog.info(TN + "performDownloadAssets");
		TestLog.info(TN + "requiredIPEvent" + requiredIPEvent[downloadIndex]);

		if (requiredIPEvent[downloadIndex] != null) {
			performDownloadAssets(requiredIPEvent[downloadIndex]);

			stall(MAX_TIME_FOR_DOWNLOAD);
		} else
			TestLog.info("");

		TestLog.info(TN + "execute, end");
	}

	public void unInit() {
		TestLog.info(TN + "unInit, Entry");
		validation();
		cleanup();
		TestLog.info(TN + "unInit, end");
	}

	private void setOriginFilter(ContentOriginFilter[] originFilters) {
		TestLog.info(TN + "setOriginFilter, start");

		int[] origins = new int[1];

		// set origin filters
		originFilters[0] = ContentOriginFilter
				.getContentOriginFilter(SourceType.VOD);
		origins[0] = ContentOriginType.REMOTE_NETWORK;
		originFilters[0].setOrigin(origins);

		TestLog.info(TN + "setOriginFilter, end");
	}

	private void gsFilterForGroup(GlobalSearchFilter gsFilter,
			ContentOriginFilter[] originFilters) {
		TestLog.info(TN + "gsFilterForGroup, start");

		gsFilter.setContentOriginFilters(originFilters);
		gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_GROUP);
		gsFilter.setSource(SourceType.ALL);
		gsFilter.setSearchLanguage("eng");
		gsFilter.setRegionId(PDLSuite.regionID);
		gsFilter.setCatalogueId(PDLSuite.catalogueID);
		gsFilter.setClassificationId(PDLSuite.classificationID);
		gsFilter.setTimeLimit(Constants.WAIT_TIME_3_SEC);
		gsFilter.setMaxResults(MAX_RESULTS);
		gsFilter.setThreshold(MAX_RESULTS);
		gsFilter.setSearchString(PDLSuite.searchString);
		gsFilter.setSearchField(SearchFields.TITLE);

		TestLog.info(TN + "gsFilterForGroup, end");
	}

	private void gsFilterForGroupEpisodes(GlobalSearchFilter gsFilter,
			ContentOriginFilter[] originFilters) {
		TestLog.info(TN + "gsFilterForGroupEpisodes, start");

		gsFilter.setContentOriginFilters(originFilters);
		gsFilter.setResultElementType(SearchFilter.RESULT_ELEMENT_TYPE_INDIVIDUAL);
		gsFilter.setSource(SourceType.ALL);
		gsFilter.setSearchLanguage("eng");
		gsFilter.setRegionId(PDLSuite.regionID);
		gsFilter.setCatalogueId(PDLSuite.catalogueID);
		gsFilter.setTimeLimit(Constants.WAIT_TIME_3_SEC);
		gsFilter.setMaxResults(MAX_RESULTS);
		gsFilter.setThreshold(MAX_RESULTS);
		gsFilter.setSearchField(SearchFields.TITLE);
		try {
			gsFilter.setGroupContentLocator(groupLocator);
		} catch (IllegalArgumentException e) {
			TestLog.info(TN
					+ "gsFilterForGroupEpisodes, IllegalArgumentException while setGroupContentLocator getMessage = "
					+ e.getMessage());

			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			TestLog.info(TN
					+ "gsFilterForGroupEpisodes, InvalidLocatorException while setGroupContentLocator getMessage = "
					+ e.getMessage());

			e.printStackTrace();
		}

		TestLog.info(TN + "gsFilterForGroupEpisodes, end");
	}

	private void setSortCriteria(SortCriteria sortCriteria) {
		TestLog.info(TN + "setSortCriteria, start");

		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_SERIES_FIRST);

		TestLog.info(TN + "setSortCriteria, end");
	}

	private void performSearch(GlobalSearchFilter gsFilter,
			SortCriteria sortCriteria) {
		TestLog.info(TN + "performSearch, start");

		try {
			gsManger = GlobalSearchManager.getInstance();
			gsProvider = gsManger.getGlobalSearchProvider(gsFilter,
					sortCriteria, this);

			TestLog.info(TN + "performSearch, startSearch called");
			gsProvider.startSearch();

		} catch (GlobalSearchException e) {
			TestLog.info(TN
					+ "performSearch, GlobalSearchException while startSearch = "
					+ e.getMessageId() + "e.getMessage: " + e.getMessage());
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			TestLog.info(TN
					+ "performSearch, IllegalArgumentException on getGlobalSearchProvider = "
					+ e.getMessage());
			e.printStackTrace();
		}

		TestLog.info(TN + "performSearch, end");
	}

	private void performDownloadAssets(IPEvent ipEvent) {
		TestLog.info(TN + "performDownloadAssets, start");

		sessionMangr = SessionManager.getInstance();
		TestLog.info(TN
				+ "performDownloadAssets, registerSessionListener called");
		try {
			sessionMangr.registerSessionListener(this);
			xtvManager = XTVManager.getInstance();
		} catch (InvalidParameterException e) {
			TestLog.info(TN
					+ ", InvalidParameterException while register session listener: "
					+ e.getMessageId() + "e.getMessage: " + e.getMessage());
			e.printStackTrace();
		}
		try {

			// set catalogueID
			TestLog.info(TN
					+ "performDownloadAssets, setEventCatalogID called, catalogueID = "
					+ PDLSuite.catalogueID);
			ipEvent.setEventCatalogID(PDLSuite.catalogueID);

			// set delivery URL
			TestLog.info(TN
					+ "performDownloadAssets, setEventURL called, URL = "
					+ deliveryURI[downloadIndex]);
			if (deliveryURI[downloadIndex] != null) {
				TestLog.info(TN + "Setting event URL");
				ipEvent.setEventURL(deliveryURI[downloadIndex]);
			}

			TestLog.info("Booking option");
			// set booking option and add event for booking
			bookingOptions = BookingOptions.getBookingOptions();

			TestLog.info("Event Locator");
			EventLocator xtvEvtLoc = null;

			TestLog.info(TN + "performDownloadAssets, setting booking options");
			bookingOptions.setProgressivePlaybackOption(true);
			bookingOptions.setBookingType(BookingType.CONTENT_DOWNLOAD);
			bookingOptions
					.setOfferType(BookingOptions.PURCHASED_OFFER_TYPE_NONE);

			TestLog.info(TN + "performDownloadAssets, ip event name = "
					+ ipEvent.getEventName());
			TestLog.info(TN + "performDownloadAssets, ip event duration = "
					+ ipEvent.getEventDuration());
			TestLog.info(TN + "performDownloadAssets, iP event rating = "
					+ ipEvent.getEventRating());
			TestLog.info(TN
					+ "performDownloadAssets, xtvManager.addEventBooking called");
			xtvEvtLoc = xtvManager.addEventBooking(ipEvent, bookingOptions);

			TestLog.info(TN
					+ "performDownloadAssets, addEventBooking, xtvEvtLoc = "
					+ xtvEvtLoc);

			TestLog.info(TN
					+ "performDownloadAssets, xtvManager.getXTVEvent called");
			pdlEvent = (PDLEvent) xtvManager.getXTVEvent(xtvEvtLoc);

			TestLog.info(TN + "performDownloadAssets, PDL event name = "
					+ pdlEvent.getName());
			TestLog.info(TN + "performDownloadAssets, PDL event duration = "
					+ pdlEvent.getEventDuration());
			TestLog.info(TN + "performDownloadAssets, PDL event descriptor = "
					+ pdlEvent.getEventDescription());
			TestLog.info(TN + "performDownloadAssets, PDL event rating = "
					+ pdlEvent.getEventRating());

			TestLog.info(TN
					+ "performDownloadAssets, xtvManager.commitEventBooking called");
			xtvManager.commitEventBooking(pdlEvent.getEventLocator(),
					BookingCommitOptions.IGNORE_DISK_CONFLICT);

			// configure session
			sessionCfg = SessionConfig.getSessionConfig();

			if (sessionCfg != null) {
				TestLog.info(TN + "performDownloadAssets, setStartType called");
				sessionCfg.setStartType(SessionConfig.START_TYPE_IMMEDIATE);
			} else {
				TestLog.info(TN
						+ "performDownloadAssets, sessionCfg is null !!!!!");
			}

			// queue option
			TestLog.info(TN + "performDownloadAssets, setQueueOption called");
			sessionCfg.setQueueOption(SessionConfig.QUEUE_OPTION_ADD_TO_BOTTOM);

			TestLog.info(TN
					+ "performDownloadAssets, setXTVEventLocator called");
			sessionCfg.setXTVEventLocator((XTVEventLocator) pdlEvent
					.getEventLocator());

			TestLog.info(TN
					+ "performDownloadAssets, createSession called >>>>>>>>>>>>>>>>>>>>");
			session = sessionMangr.createSession(sessionCfg);

			if (session != null) {
				TestLog.info(TN
						+ "performDownloadAssets, session.start called >>>>>>>>>>>>>>>>>>>>>>");
				session.start(Session.START_OPTION_START_NOW);

			} else {
				TestLog.info(TN
						+ "performDownloadAssets, createSession returned with NULL session !!!!!");
			}
			noExceptionInBookingFlow = true;
		} catch (InvalidParameterException e) {
			TestLog.info(TN
					+ "performDownloadAssets, !!!!! InvalidParameterException = "
					+ e.getMessage());
			e.printStackTrace();
		} catch (BookingException e) {
			TestLog.info(TN
					+ "performDownloadAssets, !!!!! BookingException = "
					+ e.getMessage() + "Id = " + e.getMessageId());
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			TestLog.info(TN
					+ "performDownloadAssets, !!!!! IllegalArgumentException = "
					+ e.getMessage());
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			TestLog.info(TN
					+ "performDownloadAssets, !!!!! InvalidLocatorException = "
					+ e.getMessage());
			e.printStackTrace();
		} catch (SessionException e) {
			TestLog.info(TN
					+ "performDownloadAssets, !!!!! SessionException = "
					+ e.getMessage() + "ID = " + e.getExceptionId());
			e.printStackTrace();
		}

		TestLog.info(TN + "performDownloadAssets, end");
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(TN + "onGlobalSearchClose, start, status = " + status);

		if (status == SearchStatus.DISPOSE_SUCCESS) {
			TestLog.info(TN + "onGlobalSearchClose, Search DISPOSE_SUCCESS");
		}

		TestLog.info(TN + "onGlobalSearchClose, end");
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(TN + "onGlobalSearchError, start, status = " + status);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(TN + "onGlobalSearchExpand, start, status = " + status);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		SearchResultItem gsResult;

		TestLog.info(TN + "onGlobalSearchRetrieval, start, status = " + status);

		try {
			gsResultList = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog.info(TN
					+ "onGlobalSearchRetrieval, GlobalSearchException getSearchResultList, id = "
					+ e.getMessageId());
		}

		if (gsResultList != null) {
			TestLog.info(TN + "onGlobalSearchRetrieval, gsResultList.size = "
					+ gsResultList.size());
		}

		if ((gsResultList != null) && (gsResultList.size() > 0)) {

			for (int i = 0; i < gsResultList.size(); i++) {
				gsResult = (SearchResultItem) gsResultList.elementAt(i);

				if (gsResult != null) {
					Content content = gsResult.getContent();

					if (content != null) {
						// enable below TestLog.info on failure to debug
						TestLog.info(TN
								+ "onGlobalSearchRetrieval, Content Source = "
								+ content.getSource());

						switch (content.getSource()) {

						case ContentSourceType.TYPE_GROUP:
							groupListAvailable = true;
							groupListCount++;

							try {
								GroupContent event = (GroupContent) content;
								groupLocator = event.getLocator();
								Locator parentLocator = event
										.getParentLocator();

								TestLog.info(TN
										+ "onGlobalSearchRetrieval, groupLocator = "
										+ groupLocator);
								TestLog.info(TN
										+ "onGlobalSearchRetrieval, parentLocator = "
										+ parentLocator);
								if (null != event.getTitle()) {
									TestLog.info(TN
											+ "onGlobalSearchRetrieval, group title["
											+ i + "] = " + event.getTitle());
								}
							} catch (Exception e) {
								TestLog.info(TN
										+ "onGlobalSearchRetrieval, execption onGlobalSearchRetrieval "
										+ e.getMessage());
								e.printStackTrace();
							}

							TestLog.info(TN
									+ "execute, start, groupListAvailable = "
									+ groupListAvailable);

							// perform search to get episodes of group if group
							// list is available
							if (groupListAvailable == true) {

								// set global search filters
								gsFilter1 = GlobalSearchFilter
										.getGlobalSearchFilter();
								gsFilterForGroupEpisodes(gsFilter1,
										originFilters);

								// perform search for listing group episodes
								TestLog.info(TN
										+ "execute, performSearch for Group Episodes");
								performSearch(gsFilter1, sortCriteria);

								stall(Constants.WAIT_TIME_30_SEC);

							} else {
								TestLog.info(TN
										+ "execute, Group list not available :(, groupListAvailable = "
										+ groupListAvailable);
							}
							break;

						case ContentSourceType.TYPE_VOD:
							TestLog.info(TN
									+ "onGlobalSearchRetrieval, TYPE_VOD ");
							groupEpisodesAvailable = true;
							groupEpisodesCount++;

							try {
								IPEvent event = (IPEvent) content;
								globalPdlIPEvent[i] = event;
								requiredIPEvent[i] = globalPdlIPEvent[i];

								// gIpEvent = event; // later used for booking
								requiredLocator[i] = globalPdlIPEvent[i]
										.getEventLocator(); // later used for
															// booking
								TestLog.info(TN
										+ "onGlobalSearchRetrieval, IP requiredLocator = "
										+ requiredLocator[i]);

								// get episodes title
								if (null != event.getEpisodeTitle()) {
									TestLog.info(TN
											+ "onGlobalSearchRetrieval, Episode title["
											+ i + "] = "
											+ event.getEpisodeTitle());
								} else {
									nonNullEpisodeName = false;
								}

								// get episodes start time
								if (event.getEventStartTime() != 0) {
									TestLog.info(TN
											+ "onGlobalSearchRetrieval, Episode start time["
											+ i
											+ "] = "
											+ event.getEventStartTime()
											+ "[hrs:min:sec]["
											+ EPGTime.getHour(event
													.getEventStartTime())
											+ ":"
											+ EPGTime.getMinute(event
													.getEventStartTime())
											+ ":"
											+ EPGTime.getSecond(event
													.getEventStartTime())
											+ "]"
											+ "[doy:dom:dow]["
											+ EPGTime.getDayOfYear(event
													.getEventStartTime())
											+ ":"
											+ EPGTime.getDayOfMonth(event
													.getEventStartTime())
											+ ":"
											+ EPGTime.getDayOfWeek(event
													.getEventStartTime()) + "]");

								} else {
									TestLog.info(TN
											+ "onGlobalSearchRetrieval, ZERO :( Episode start time["
											+ i + "] = "
											+ event.getEventStartTime());
									nonZeroEpisodeStartTime = false;
								}

								// get episodes duration
								if (event.getEventDuration() != 0) {
									TestLog.info(TN
											+ "onGlobalSearchRetrieval, Episode duration["
											+ i + "] = "
											+ event.getEventDuration());
								} else {
									TestLog.info(TN
											+ "onGlobalSearchRetrieval, ZERO :( Episode duration["
											+ i + "] = "
											+ event.getEventDuration());
									nonZeroEpisodeDuration = false;
								}

							} catch (Exception e) {
								TestLog.info(TN
										+ "onGlobalSearchRetrieval, execption onGlobalSearchRetrieval "
										+ e.getMessage());
								e.printStackTrace();
							}

							break;

						default:
							TestLog.info(TN
									+ "onGlobalSearchRetrieval, default case");
							break;
						}
					}
				} else {
					TestLog.info(TN + "onGlobalSearchRetrieval, NULL gsResult");
				}
			}
			/*
			 * for (int index = 0; index < PDLSuite.multiBookingAssets.length;
			 * index++) { for (int i = 0; i < gsResultList.size(); i++) { if
			 * (globalPdlIPEvent[i].getEventName() ==
			 * PDLSuite.multiBookingAssets[index]) { requiredIPEvent[index] =
			 * globalPdlIPEvent[i]; requiredLocator[index] = globalPdlIPEvent[i]
			 * .getEventLocator(); TestLog.info(TN +
			 * " requiredPDLEvent[index] name = " +
			 * requiredIPEvent[index].getEventName()); TestLog.info(TN +
			 * " requiredPDLEvent[index] Locator = " +
			 * requiredIPEvent[index].getEventLocator() .getType());
			 * 
			 * } } }
			 */
			if (requiredLocator[storeIndex] != null) {
				TestLog.info(TN + " starts RMD Query for offer and content url");
				performRmdQueryToGetOfferID(requiredLocator[storeIndex]);
			}

		}

		try {
			TestLog.info(TN
					+ "onGlobalSearchRetrieval, gsProvider.stopSearch called");
			gsProvider.stopSearch();
		} catch (GlobalSearchException e) {
			TestLog.info(TN
					+ "onGlobalSearchRetrieval, GlobalSearchException for gsProvider.stopSearch = "
					+ e.getMessage());
			e.printStackTrace();
		}
	}

	private void performRmdQueryToGetOfferID(EventLocator eventLocator) {
		TestLog.info(TN + "performRmdQueryToGetOfferID, start");
		TestLog.info(TN + "performRmdQueryToGetOfferID, gEventLoc = "
				+ eventLocator);

		if (eventLocator != null) {
			mMgr = MetadataManager.getInstance();
			requestInfo = mMgr.createRequestInfo();
			int[] paramArr = new int[1];
			hashtable = new Hashtable();

			TestLog.info(TN + "performRmdQueryToGetOfferID, regionID = "
					+ PDLSuite.regionID);
			TestLog.info(TN + "performRmdQueryToGetOfferID, catalogueID = "
					+ PDLSuite.catalogueID);
			TestLog.info(TN + "performRmdQueryToGetOfferID, currency = "
					+ PDLSuite.currency);
			TestLog.info(TN + "performRmdQueryToGetOfferID, ca_system_id = "
					+ PDLSuite.caSystemID);

			hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
					PDLSuite.regionID);
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					new Integer(PDLSuite.catalogueID).toString());
			hashtable.put(new Integer(MetadataFilterTypes.CURRENCY),
					new String(PDLSuite.currency));
			hashtable.put(new Integer(MetadataFilterTypes.CA_SYSTEM_ID),
					new Long(PDLSuite.caSystemID));
			hashtable.put(new Integer(MetadataFilterTypes.LOCATOR),
					eventLocator);

			try {
				TestLog.info(TN
						+ "performRmdQueryToGetOfferID, setRequestData called");
				requestInfo.setRequestData(RequestInfo.CONTENT_OFFER_LIST,
						hashtable);

				paramArr[0] = MetadataPropertyType.PROPERTY_BASE_OFFER;

				TestLog.info(TN
						+ "performRmdQueryToGetOfferID, createParamBag called");
				paramBag = mMgr.createParamBag(paramArr);

				TestLog.info(TN
						+ "performRmdQueryToGetOfferID, createMetadataRequest called");
				metadataRequest = mMgr.createMetadataRequest(requestInfo,
						paramBag);

				TestLog.info(TN
						+ "performRmdQueryToGetOfferID, registerMetadataRequestListener called");
				metadataRequest.registerMetadataRequestListener(this);

				TestLog.info(TN
						+ "performRmdQueryToGetOfferID, metadataRequest.send called >>>>>>>>>>>>>>>>>>>>>>>");
				metadataRequest.send();

			} catch (IllegalArgumentException e) {
				TestLog.info(TN
						+ "performRmdQueryToGetOfferID, !!!!! IllegalArgumentException = "
						+ e.getMessage());
			} catch (MetadataException e) {
				TestLog.info(TN
						+ "performRmdQueryToGetOfferID, !!!!! MetadataException = "
						+ e.getMessageId());
			}

		} else {
			TestLog.info(TN
					+ "performRmdQueryToGetOfferID, event locatore is null !!!!!");
		}

		TestLog.info(TN + "performRmdQueryToGetOfferID, end");
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(TN + "onGlobalSearchStart start, status = " + status);

		if (status == SearchStatus.INITIATED) {
			TestLog.info(TN + "onGlobalSearchStart, Search INITIATED");
		}

		if (status == SearchStatus.IN_PROGRESS) {
			TestLog.info(TN + "onGlobalSearchStart, Search IN_PROGRESS");
		}

		if (status == SearchStatus.COMPLETED) {
			TestLog.info(TN + "onGlobalSearchStart, Search COMPLETED");

			try {
				gsTotalResultCount = globalSearchProvider.getResultCount();
				TestLog.info(TN + "onGlobalSearchStart, gsTotalResultCount = "
						+ gsTotalResultCount);

				if (gsTotalResultCount > 0) {
					RetrievalConfig retrievalConfig = new RetrievalConfig();
					retrievalConfig.setSize(PAGE_SIZE);
					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

					globalSearchProvider.retrievePage(retrievalConfig);
				} else {
					TestLog.info(TN + "onGlobalSearchStart, ZERO result count");

					// stop incase result = 0
					try {
						TestLog.info(TN
								+ "onGlobalSearchRetrieval, gsProvider.stopSearch called");
						gsProvider.stopSearch();
					} catch (GlobalSearchException e) {
						TestLog.info(TN
								+ "onGlobalSearchRetrieval, GlobalSearchException for gsProvider.stopSearch = "
								+ e.getMessage());
						e.printStackTrace();
					}
				}
			} catch (GlobalSearchException e) {
				TestLog.info(TN
						+ "onGlobalSearchStart, GlobalSearchException : while gsTotalResultCount or retrievePage "
						+ e.getMessageId() + " message " + e.getMessage());
				e.printStackTrace();
			} catch (IllegalArgumentException e) {
				TestLog.info(TN
						+ "onGlobalSearchStart, IllegalArgumentException : while retrievePage "
						+ e.getMessage());
				e.printStackTrace();
			}
		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {

		TestLog.info(TN + "onGlobalSearchStop, start status = " + status);

		if (status == SearchStatus.STOP_SUCCESS) {
			TestLog.info(TN + "onGlobalSearchStop, Search STOP_SUCCESS");
		}

		if (status == SearchStatus.STOP_FAILED) {
			TestLog.info(TN + "onGlobalSearchStop, Search STOP_FAILED");
		}

		try {
			TestLog.info(TN + "onGlobalSearchStop, gsProvider.dispose called");
			gsProvider.dispose();
		} catch (GlobalSearchException e) {
			TestLog.info(TN
					+ "onGlobalSearchStop, GlobalSearchException for gsProvider.dispose = "
					+ e.getMessage());
			e.printStackTrace();
		}

		TestLog.info(TN + "onGlobalSearchStop, end");
	}

	private void validation() {
		TestLog.info(TN + "validation, start");

		TestLog.info(TN + "validation, groupListAvailable = "
				+ groupListAvailable + ", groupListCount = " + groupListCount);
		TestLog.info(TN + "validation, groupEpisodesAvailable = "
				+ groupEpisodesAvailable + ", groupEpisodesCount = "
				+ groupEpisodesCount);
		TestLog.info(TN + "validation, nonNullEpisodeName = "
				+ nonNullEpisodeName);
		TestLog.info(TN + "validation, nonZeroEpisodeStartTime = "
				+ nonZeroEpisodeStartTime);
		TestLog.info(TN + "validation, nonZeroEpisodeDuration = "
				+ nonZeroEpisodeDuration);

		for (int i = 0; i < storeIndex; i++) {
			TestLog.info(TN + "validation,  requiredOfferID [" + storeIndex
					+ "] = " + requiredOfferID[i]);
			TestLog.info(TN + " validation, deliveryURI [" + storeIndex
					+ "] = " + deliveryURI[i]);
		}
		TestLog.info(TN + " downloadCompleted = " + downloadCompleted);
		TestLog.info(TN + " downloadIndex = " + downloadIndex);

		if ((groupListAvailable == true)
				&& (groupListCount > 0)
				&& (groupEpisodesAvailable == true)
				&& (groupEpisodesCount > 0)
				&& (nonNullEpisodeName == true)
				&& (nonZeroEpisodeStartTime == true)
				&& (nonZeroEpisodeDuration == true)
				&& (storeIndex == 2 && downloadIndex == 2 && downloadCompleted == 2)) {
			TestLog.info(TN + "validation, Test case PASS");
			setResult(PASS);
		} else {
			TestLog.info(TN + "validation, Test case FAIL");
			setResult(FAIL);
		}
		TestLog.info(TN + "validation, end");
	}

	private void cleanup() {
		TestLog.info(TN + "cleanup, start");

		if (gsProvider != null) {
			try {
				TestLog.info(TN + "cleanup, gsProvider.dispose called");
				gsProvider.dispose();
			} catch (GlobalSearchException e) {
				TestLog.info(TN + "cleanup, GlobalSearchException"
						+ e.getMessageId());
			}
		}

		gsFilter = null;
		gsFilter1 = null;
		sortCriteria = null;
		originFilters = null;
		gsManger = null;
		gsProvider = null;
		gsResultList = null;

		System.gc();

		TestLog.info(TN + "cleanup, end");
	}

	public void sessionStatusChanged(Session session,
			SessionStatus sessionStatus) {
		TestLog.info(TN
				+ "sessionStatusChanged, start <<<<<<<<<<<<<<<<<<<<<<<<<");

		printSessionStatus(sessionStatus);

		if ((sessionStatus.getSessionStatus() == SessionStatus.DESTROYED)
				&& (noExceptionInBookingFlow == true)) {
			bookingsuccess = true;
			cleanupBooking();
			if (downloadIndex < 2) {
				downloadIndex++;
				TestLog.info("downloadIndex = " + downloadIndex);
				performDownloadAssets(requiredIPEvent[downloadIndex]);
			}
		}

		TestLog.info(TN + "sessionStatusChanged, end");

	}

	private void cleanupBooking() {
		pdlEvent = null;
		bookingOptions = null;
		sessionCfg = null;
	}

	private void printSessionStatus(SessionStatus sessionStatus) {
		TestLog.info(TN + "printSessionStatus, sessionStatus = "
				+ sessionStatus.getSessionStatus());

		if (sStatus == sessionStatus.getSessionStatus()) {
			return;
		}
		sStatus = sessionStatus.getSessionStatus();
		switch (sessionStatus.getSessionStatus()) {
		case SessionStatus.PENDING:
			TestLog.info(TN + "printSessionStatus, SessionStatus.PENDING = "
					+ SessionStatus.PENDING);
			break;

		case SessionStatus.STARTED:
			TestLog.info(TN + "printSessionStatus, SessionStatus.STARTED = "
					+ SessionStatus.STARTED);
			break;

		case SessionStatus.STOPPED:
			sStatus = -1;
			TestLog.info(TN + "printSessionStatus, SessionStatus.STOPPED = "
					+ SessionStatus.STOPPED);
			break;

		case SessionStatus.DOWNLOAD_PROGRESS:
			TestLog.info(TN
					+ "printSessionStatus, SessionStatus.DOWNLOAD_PROGRESS = "
					+ SessionStatus.DOWNLOAD_PROGRESS);
			break;

		case SessionStatus.ERROR_OCCURED:
			sStatus = -1;
			TestLog.info(TN
					+ "printSessionStatus, SessionStatus.ERROR_OCCURED = "
					+ SessionStatus.ERROR_OCCURED);
			break;

		case SessionStatus.WAITING_FOR_RETRY:
			sStatus = -1;
			TestLog.info(TN
					+ "printSessionStatus, SessionStatus.WAITING_FOR_RETRY = "
					+ SessionStatus.WAITING_FOR_RETRY);
			break;

		case SessionStatus.RETRY_ATTEMPT:
			sStatus = -1;
			TestLog.info(TN
					+ "printSessionStatus, SessionStatus.RETRY_ATTEMPT = "
					+ SessionStatus.RETRY_ATTEMPT);
			break;

		case SessionStatus.TRANSFER_COMPLETED:
			sStatus = -1;
			TestLog.info(TN
					+ "printSessionStatus, SessionStatus.TRANSFER_COMPLETED = "
					+ SessionStatus.TRANSFER_COMPLETED);

			break;

		case SessionStatus.DESTROYED:
			sStatus = -1;
			TestLog.info(TN + "printSessionStatus, SessionStatus.DESTROYED = "
					+ SessionStatus.DESTROYED);
			break;

		case SessionStatus.REDIRECT_ATTEMPT:
			sStatus = -1;
			TestLog.info(TN
					+ "printSessionStatus, SessionStatus.REDIRECT_ATTEMPT = "
					+ SessionStatus.REDIRECT_ATTEMPT);
			break;

		case SessionStatus.TRANSFER_SUMMARY:
			sStatus = -1;
			TestLog.info(TN
					+ "printSessionStatus, SessionStatus.TRANSFER_SUMMARY = "
					+ SessionStatus.TRANSFER_SUMMARY);
			downloadCompleted++;
			break;

		default:
			sStatus = -1;
			TestLog.info(TN + "printSessionStatus, default value !!!!!");
			break;

		}
	}

	public void notifyMetadataResponse(MetadataResponseEvent responseEvent) {
		MetadataRequestStatus reqStatus = null;
		MetadataDescriptorList mdList = null;

		TestLog.info(TN
				+ "notifyMetadataResponse, start <<<<<<<<<<<<<<<<<<<<<<<<");

		if (responseEvent != null) {
			reqStatus = responseEvent.getRequestStatus();

			if (reqStatus != null) {
				TestLog.info(TN
						+ "notifyMetadataResponse, reqStatus.getStatus = "
						+ reqStatus.getStatus());

				switch (reqStatus.getStatus()) {
				case MetadataRequestStatus.SUCCESS:
					// Get the metadatadescriptor list.
					mdList = responseEvent.getDescriptorList();
					if (mdList != null) {
						TestLog.info(TN
								+ "notifyMetadataResponse, mdList.Size = "
								+ mdList.size());
						if (mdList.size() > 0) {
							try {
								metadataDescriptor = (MetadataDescriptor) mdList
										.elementAt(0);
								if (offerIdgot == false) {
									TestLog.info(TN
											+ "notifyMetadataResponse, <<<<<< for OfferId request >>>>>>");
									// offer id
									getOfferIdMetadata(metadataDescriptor);
								} else if (offerIdgot == true) {
									TestLog.info(TN
											+ "notifyMetadataResponse, <<<<<< for OfferId request >>>>>>");
									// delivery id
									getDeliveryUrlMetadata(metadataDescriptor);
								}

							} catch (IllegalArgumentException e) {
								TestLog.info(TN
										+ "notifyMetadataResponse, !!!!! IllegalArgumentException = "
										+ e.getMessage());
							}
						} else {
							TestLog.info(TN
									+ "notifyMetadataResponse, mdList.size() ise ZERO !!!!!");
						}
					} else {
						TestLog.info(TN
								+ "notifyMetadataResponse, mdList is null !!!!!");
					}
					break;

				case MetadataRequestStatus.FAILURE:
					TestLog.info(TN
							+ "notifyMetadataResponse, FAILURE mdReqSt.getStatus = "
							+ reqStatus.getStatus());
					break;

				case MetadataRequestStatus.PARTIAL:
					TestLog.info(TN
							+ "notifyMetadataResponse, PARTIAL mdReqSt.getStatus = "
							+ reqStatus.getStatus());
					break;

				case MetadataRequestStatus.TIMEDOUT:
					TestLog.info(TN
							+ "notifyMetadataResponse, TIMEDOUT mdReqSt.getStatus = "
							+ reqStatus.getStatus());
					break;

				default:
					TestLog.info(TN
							+ "notifyMetadataResponse, !!!!! default mdReqSt.getStatus = "
							+ reqStatus.getStatus());
					break;
				}
			} else {
				TestLog.info(TN
						+ "notifyMetadataResponse, reqStatus is null !!!!!");
			}
		} else {
			TestLog.info(TN
					+ "notifyMetadataResponse, responseEvent is null !!!!!");
		}

		TestLog.info(TN + "notifyMetadataResponse, end");
	}

	private void getOfferIdMetadata(MetadataDescriptor metadataDescriptor) {
		try {
			baseOffer = (BaseOffer) metadataDescriptor
					.getProperty(MetadataPropertyType.PROPERTY_BASE_OFFER);
			offerIdgot = true;
			requiredOfferID[storeIndex] = baseOffer.getOfferId();
			cleanupOfferRequest();
			TestLog.info(TN
					+ "getOfferIdMetadata, performRmdQueryToGetContentUrl called");
			performRmdQueryToGetContentUrl();

		} catch (IllegalArgumentException e) {
			e.printStackTrace();
		} catch (MetadataException e) {
			e.printStackTrace();
		}
	}

	private void performRmdQueryToGetContentUrl() {
		TestLog.info(TN + "performRmdQueryToGetContentUrl, start");
		TestLog.info(TN + "performRmdQueryToGetContentUrl, gOfferId = "
				+ requiredOfferID[storeIndex]);
		TestLog.info(TN + "performRmdQueryToGetContentUrl, locatorIndex = "
				+ storeIndex);

		if (requiredLocator[storeIndex] != null) {
			mMgr = MetadataManager.getInstance();
			requestInfo = mMgr.createRequestInfo();
			int[] paramArr = new int[1];
			hashtable = new Hashtable();

			TestLog.info(TN + "performRmdQueryToGetContentUrl, regionID = "
					+ PDLSuite.regionID);
			TestLog.info(TN + "performRmdQueryToGetContentUrl, catalogueID = "
					+ PDLSuite.catalogueID);
			TestLog.info(TN + "performRmdQueryToGetContentUrl, currency = "
					+ PDLSuite.currency);
			TestLog.info(TN + "performRmdQueryToGetContentUrl, ca_system_id = "
					+ PDLSuite.caSystemID);

			hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
					PDLSuite.regionID);
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					new Integer(PDLSuite.catalogueID).toString());
			hashtable.put(new Integer(MetadataFilterTypes.CURRENCY),
					new String(PDLSuite.currency));
			hashtable.put(new Integer(MetadataFilterTypes.CA_SYSTEM_ID),
					new Long(PDLSuite.caSystemID));
			hashtable.put(new Integer(MetadataFilterTypes.LOCATOR),
					requiredLocator[storeIndex]);
			hashtable.put(new Integer(MetadataFilterTypes.OFFER_ID), new Long(
					requiredOfferID[storeIndex]));

			try {
				TestLog.info(TN
						+ "performRmdQueryToGetContentUrl, setRequestData called");
				requestInfo.setRequestData(RequestInfo.CONTENT_DELIVERY,
						hashtable);

				paramArr[0] = MetadataPropertyType.PROPERTY_CONTENT_URI;

				TestLog.info(TN
						+ "performRmdQueryToGetContentUrl, createParamBag called");
				paramBag = mMgr.createParamBag(paramArr);

				TestLog.info(TN
						+ "performRmdQueryToGetContentUrl, createMetadataRequest called");
				metadataRequest = mMgr.createMetadataRequest(requestInfo,
						paramBag);

				TestLog.info(TN
						+ "performRmdQueryToGetContentUrl, registerMetadataRequestListener called");
				metadataRequest.registerMetadataRequestListener(this);

				TestLog.info(TN
						+ "performRmdQueryToGetContentUrl, metadataRequest.send called >>>>>>>>>>>>>>>>>>>>>>>");
				metadataRequest.send();

			} catch (IllegalArgumentException e) {
				TestLog.info(TN
						+ "performRmdQueryToGetContentUrl, !!!!! IllegalArgumentException = "
						+ e.getMessage());
			} catch (MetadataException e) {
				TestLog.info(TN
						+ "performRmdQueryToGetContentUrl, !!!!! MetadataException = "
						+ e.getMessageId());
			}

		} else {
			TestLog.info(TN
					+ "performRmdQueryToGetContentUrl, event locatore is null !!!!!");
		}

		TestLog.info(TN + "performRmdQueryToGetContentUrl, end");
	}

	private void cleanupOfferRequest() {
		TestLog.info(TN + "cleanupOfferRequest, start");

		cleanupRmdQuery();

		TestLog.info(TN + "cleanupOfferRequest, end");
	}

	private void cleanupRmdQuery() {
		TestLog.info(TN + "cleanupRmdQuery, start");

		if (metadataRequest != null) {
			try {
				TestLog.info(TN
						+ "cleanupRmdQuery, metadataRequest.destroy called");
				metadataRequest.destroy();
			} catch (MetadataException e) {
				TestLog.info(TN
						+ "cleanupRmdQuery, !!!!! MetadataException on destroy = "
						+ e.getMessageId());
				e.printStackTrace();
			}
		}

		if (paramBag != null) {
			TestLog.info(TN + "cleanupRmdQuery, parambag.destroy called");
			paramBag.destroy();
		}

		mMgr = null;
		metadataRequest = null;
		requestInfo = null;
		hashtable = null;
		paramBag = null;
		metadataDescriptor = null;

		TestLog.info(TN + "cleanupRmdQuery, end");
	}

	private void getDeliveryUrlMetadata(MetadataDescriptor metadataDescriptor2) {
		ContentDelivery deliveryList = null;

		TestLog.info(TN + "getDeliveryUrlMetadata, start");

		try {
			deliveryList = (ContentDelivery) metadataDescriptor
					.getProperty(MetadataPropertyType.PROPERTY_CONTENT_INSTANCE_DELIVERY);

			if (deliveryList != null) {
				TestLog.info(TN
						+ "getDeliveryUrlMetadata, deliveryList.getDeliveryType = "
						+ deliveryList.getDeliveryType());
				deliveryURI[storeIndex] = deliveryList.getUri();
				contentURLGot = true;

				TestLog.info(TN
						+ "getDeliveryUrlMetadata, deliveryList getUri = "
						+ deliveryList.getUri() + ", contentURLGot = "
						+ contentURLGot);

				TestLog.info(TN
						+ "getDeliveryUrlMetadata, cleanupRmdDeliveryURLQuery called");
				cleanupRmdDeliveryURLQuery();

				if (storeIndex < 2) {
					TestLog.info(TN + "locatorIndex  = " + storeIndex);
					storeIndex++;
					offerIdgot = false;
					performRmdQueryToGetOfferID(requiredLocator[storeIndex]);
				}

			} else {
				TestLog.info(TN
						+ "getDeliveryUrlMetadata, deliveryList is null !!!!!");
			}
		} catch (IllegalArgumentException e) {
			TestLog.info(TN
					+ "IllegalArgumentException on getProperty for delivery url !!!!! = "
					+ e.getMessage());
			e.printStackTrace();
		} catch (MetadataException e) {
			TestLog.info(TN
					+ "MetadataException on getProperty for delivery url !!!!! = "
					+ e.getMessageId());
			e.printStackTrace();
		}

		TestLog.info(TN + "getDeliveryUrlMetadata, end");
	}

	private void cleanupRmdDeliveryURLQuery() {
		TestLog.info(TN + "cleanupRmdDeliveryURLQuery, start");

		cleanupRmdQuery();

		TestLog.info(TN + "cleanupRmdDeliveryURLQuery, end");

	}
}
