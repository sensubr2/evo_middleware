package com.nds.droid.app.testcases.Astro6ADynamicFilter;

import java.util.Hashtable;

import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.core.ip.IPDiagnostics;
import com.nds.core.ip.IPException;
import com.nds.core.ip.IPManager;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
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
import com.nds.epg.metadata.MetadataDescriptor;
import com.nds.epg.metadata.MetadataDescriptorList;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataFilterTypes;
import com.nds.epg.metadata.MetadataList;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.MetadataRequest;
import com.nds.epg.metadata.MetadataRequestListener;
import com.nds.epg.metadata.MetadataRequestStatus;
import com.nds.epg.metadata.MetadataResponseEvent;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.GroupContent;
import com.nds.epg.xtvsi.IPEvent;

public class Astro6ADynamicFilterSuite extends Suite implements
		GlobalSearchListener, MetadataRequestListener, TimerListener {

	private String suiteName = "Astro6ADynamicFilterSuite ";
	private GlobalSearchResultList gsResult;
	private boolean retrieveInitiated;
	private Event gsaAsset;
	private boolean gotEvent;
	private MetadataResponseEvent metadataResponse;
	public static MetadataList classificationKeys;
	private MetadataRequest metadataRequest;
	private GlobalSearchProvider gsProvider = null;
	private int connectionStatus;
	private TimerManager timerManager;
	private boolean ipAcquired;
	private int acqCount;
	public static String CLASSIFICATION_KEY = null;

	public void init(TestCaseParam param) {

		TestLog.info(suiteName + "init start  ");
		timerManager = new TimerManager();
		try {
			timerManager.registerTimerListener(this);
			timerManager
					.setWaitTime(DynamicFilterHelper.TEST_WIAT_FOR_IP_TO_ACQUIRE);
			stall(DynamicFilterHelper.TEST_SEARCH_STALL_TIME);
			TestLog.info(suiteName + "init: wait for IP to acquire ");
		} catch (InvalidParameterException e) {
			TestLog.info(suiteName + "init InvalidParameterException ");
		}
		TestLog.info(suiteName + "init ENd  ");
	}

	public void unInit() {

		TestLog.info(suiteName + "unInit : start  ");
		
		if (gsProvider != null) {
			try {
				gsProvider.dispose();
				stall(DynamicFilterHelper.TEST_WAIT_FOR_40_SEC);
			} catch (GlobalSearchException e) {
				TestLog.info(suiteName
						+ " GlobalSearchException while destrying  "
						+ e.getMessageId());
				e.printStackTrace();
			}
		}
		
		timerManager.deRegisterTimerListener(this);
		classificationKeys = null;
		metadataRequest = null;
		metadataResponse = null;
		gsProvider = null;
		gsResult = null;
		gsaAsset = null;
		timerManager = null;
		System.gc();
		TestLog.info(suiteName + "unInit : ends  ");
	}

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(suiteName + "onGlobalSearchClose : callback " + status);
		stall(0);
	}

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(suiteName + "onGlobalSearchError : callback " + status);
		stall(0);
	}

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info("onGlobalSearchExpand : callback " + status);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog
				.info(suiteName + "onGlobalSearchRetrieval : callback "
						+ status);
		try {
			gsResult = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog.info(suiteName
					+ "GlobalSearchException : while getting results"
					+ e.getMessageId());

		}
		if (gsResult != null && gsResult.size() > 0) {
			TestLog.info(suiteName + "gsResult : size" + gsResult.size());
			for (int i = 0; i < gsResult.size(); i++) {
				SearchResultItem gsResultsOne = (SearchResultItem) gsResult
						.elementAt(i);
				TestLog.info("suiteName +CurrentIndex: "
						+ gsResult.getCurrentIndex());
				printGlobalSearchResult(gsResultsOne);
				int sourceOfResults = gsResultsOne.getContent().getSource();
				TestLog.info(suiteName + "Source of hte COntent "
						+ sourceOfResults);
				Content content = gsResultsOne.getContent();
				Event event = null;
				if (content.getSource() == ContentSourceType.TYPE_VOD) {
					event = (IPEvent) content;
					TestLog.info(suiteName + "VOD COntent " + event);
					TestLog.info(suiteName + "VOD COntent "
							+ event.getEventName());
				}
				String eventName = event.getEventName();
				TestLog.info("eventName: " + eventName);

				/**
				 * need to remove this hard coded value after Head Configuration
				 * done
				 * */

				/* Get classification keys to use in test cases */
				/* if (event.getEventName().equals("00001Casino (1995)") && */
						if(gotEvent == false) {
					gsaAsset = event;
					TestLog.info(suiteName + "eventName: "
							+ event.getEventName());
					Locator eventLocator = gsaAsset.getEventLocator();
					TestLog.info(suiteName
							+ " onGlobalSearchRetrieval() -> event locator "
							+ eventLocator);
					Hashtable hashtable = new Hashtable();
					hashtable.put(new Integer(MetadataFilterTypes.LOCATOR),
							eventLocator);
					hashtable
							.put(
									new Integer(
											MetadataFilterTypes.TYPE_CATALOGUE_ID),
									new String(
											DynamicFilterHelper.TEST_CATALOGUE_ID_DROID_STRING));
					hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
							DynamicFilterHelper.TEST_REGION_ID_DROID_STRING);
					int[] paramArr = new int[1];
					paramArr[0] = MetadataPropertyType.PROPERTY_CONTENT_CLASSIFICATION_KEYS;

					try {
						DynamicFilterHelper dynamicFilterHelper = new DynamicFilterHelper();
						ParamBag paramBag = dynamicFilterHelper
								.getParamBag(paramArr);
						RequestInfo requestInfo = dynamicFilterHelper
								.getrequestInfo(RequestInfo.CONTENT_DETAIL,
										hashtable);
						metadataRequest = dynamicFilterHelper.getMDMRequest(
								requestInfo, paramBag);
						metadataRequest.registerMetadataRequestListener(this);
						metadataRequest.send();
						stall(DynamicFilterHelper.TEST_WAIT_FOR_20_SEC);
						TestLog.info(suiteName
								+ " onGlobalSearchRetrieval() MDM request sent");
					} catch (MetadataException e) {
						TestLog.info(suiteName
								+ " onGlobalSearchRetrieval MetadataException  "
								+ e.getMessageId());
						e.printStackTrace();
					} catch (Exception e) {
						TestLog.info(suiteName
								+ " onGlobalSearchRetrieval Exception  ");
						e.printStackTrace();
					}
					gotEvent = true;
				}
			}
		}
	}

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(suiteName + "onGlobalSearchStart : callback");
		final int PAGE_SIZE = 5;

		if (status == SearchStatus.IN_PROGRESS) {
			TestLog.info(suiteName + "SEARCH IN_PROGRESS");
		}
		if (status == SearchStatus.INITIATED) {
			TestLog.info(suiteName + "SEARCH INITIATED");
		}
		if (status == SearchStatus.COMPLETED) {
			TestLog.info(suiteName + "SEARCH COMPLETED");
		}

		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& (retrieveInitiated == false)) {

			if (globalSearchProvider != null) {
				try {
					int totalResultCount = globalSearchProvider
							.getResultCount();
					TestLog
							.info(suiteName
									+ "onGlobalSearchStart: getPage() totalResultCount is :  "
									+ totalResultCount);

					RetrievalConfig retrievalConfig = new RetrievalConfig();

					retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);

					retrievalConfig.setSize(PAGE_SIZE);

					globalSearchProvider.retrievePage(retrievalConfig);

					retrieveInitiated = true;
					TestLog.info("onGlobalSearchStart : retrive sucess "
							+ retrieveInitiated);
					stall(DynamicFilterHelper.TEST_WAIT_FOR_40_SEC);
				} catch (GlobalSearchException e) {
					TestLog
							.info(suiteName
									+ "onGlobalSearchStart: GlobalSearchException : while retrive page   "
									+ e.getMessageId());
				}
			} else {
				TestLog
						.info(suiteName
								+ "onGlobalSearchStart :Globlas search provider is null");
			}
		}
	}

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(suiteName + "onGlobalSearchStop : callback " + status);

	}

	public static void printGlobalSearchResult(SearchResultItem gsResult) {
		TestLog.info("printGlobalSearchResult ");
		if (gsResult != null) {
			TestLog.info("Is Collapsed: " + gsResult.isCollapsed());
			TestLog.info("Result Attributes: " + gsResult.getAttributes());
			TestLog.info("Relevency Score: " + gsResult.getRelevancyScore());
			TestLog.info("Content: " + gsResult.getContent());

			Content content = gsResult.getContent();
			if ((content != null) && (gsResult.isCollapsed() != true)) {
				TestLog.info("Content Source: " + content.getSource());

				switch (content.getSource()) {

				case ContentSourceType.TYPE_PDL:
				case ContentSourceType.TYPE_VOD:
				case ContentSourceType.TYPE_RESTART_TV:
				case ContentSourceType.TYPE_CATCHUP_TV:
					IPEvent ipEvent = (IPEvent) content;
					String progIdStr = new String(Integer.toHexString(ipEvent
							.getEventProgramID()));
					TestLog.info("ProgId{in String}: " + progIdStr);
					TestLog.info("AssetTitle: " + ipEvent.getEventName());
					TestLog
							.info("AssetGroupId: "
									+ ipEvent.getGroupProgramID());
					TestLog
							.info("AssetDuration: "
									+ ipEvent.getEventDuration());
					TestLog.info("AssetRating: " + ipEvent.getEventRating());
					TestLog.info("AssetStartTime: "
							+ ipEvent.getEventStartTime());
					TestLog.info("AssetCatalogueId: "
							+ ipEvent.getEventCatalogID());
					TestLog.info("Thumbnail URL: " + ipEvent.getThumbnailURL());
					TestLog.info("Star Rating: " + ipEvent.getStarRating());
					TestLog.info("Year Of Release: "
							+ ipEvent.getYearOfRelease());
					break;

				case ContentSourceType.TYPE_GROUP:
					GroupContent grpContent = (GroupContent) content;
					TestLog.info("Group Locator: " + grpContent.getLocator());
					TestLog.info("ParentGroup Locator: "
							+ grpContent.getParentLocator());
					TestLog.info("Title: " + grpContent.getTitle());
					TestLog.info("GroupType: " + grpContent.getType());
					TestLog.info("ContentBits: " + grpContent.getContentBits());
					TestLog.info("StarRating: " + grpContent.getStarRating());
					TestLog.info("ParentalRating: "
							+ grpContent.getParentalRating());
					TestLog.info("SeasonNumber: "
							+ grpContent.getSeasonNumber());
					TestLog.info("NumberOfMembers: "
							+ grpContent.getNumberOfMembers());
					TestLog.info("Thumbnail URL: "
							+ grpContent.getThumbnailURL());
					TestLog.info("Year Of Release: "
							+ grpContent.getYearOfRelease());
					break;

				default:
					TestLog.info("Invalid content source type");
					break;
				}

			}
		} else {
			TestLog.info("NULL SearchResultItem");
		}
	}

	public void notifyMetadataResponse(MetadataResponseEvent responseEvent) {
		MetadataRequestStatus reqStatus = null;
		MetadataDescriptorList mdList = null;

		TestLog.info(suiteName + " notifyMetadataResponse(): statusEvent: "
				+ responseEvent);
		metadataResponse = responseEvent;

		if (responseEvent != null) {
			reqStatus = responseEvent.getRequestStatus();

		}

		if (reqStatus != null) {
			switch (reqStatus.getStatus()) {
			case MetadataRequestStatus.SUCCESS:
				// Get the metadatadescriptor list.
				mdList = responseEvent.getDescriptorList();

				if (mdList != null) {
					TestLog.info(suiteName
							+ " notifyMetadataResponse(): Size: "
							+ mdList.size());
					if (mdList.size() > 0) {
						int size = mdList.size();

						for (int i = 0; i < size; i++) {

							MetadataDescriptor metadataDescriptor = (MetadataDescriptor) mdList
									.elementAt(i);

							TestLog.info(suiteName + " metadataDescriptor  "
									+ metadataDescriptor);

							try {
								classificationKeys = (MetadataList) metadataDescriptor
										.getProperty(MetadataPropertyType.PROPERTY_CONTENT_CLASSIFICATION_KEYS);

								TestLog.info(suiteName
										+ " classificationKeys  "
										+ classificationKeys);
								TestLog.info(suiteName
										+ " classificationKeys  size "
										+ classificationKeys.size());
								if (classificationKeys != null) {
									printClassificationKeys(classificationKeys);
									stall(0);
								}
							} catch (IllegalArgumentException e) {
								TestLog.info(suiteName
										+ " IllegalArgumentException "
										+ e.getMessage());

							} catch (MetadataException e) {
								TestLog.info(suiteName + " MetadataException "
										+ e.getMessageId());
							}
						}
					}
				}
				break;
			case MetadataRequestStatus.TIMEDOUT:
			case MetadataRequestStatus.PARTIAL:
			case MetadataRequestStatus.FAILURE:
				TestLog.info(suiteName + " notifyMetadataResponse(): status: "
						+ reqStatus.getStatus());
				TestLog.info(suiteName + " notifyMetadataResponse(): status: "
						+ reqStatus.getErrorCode());
				TestLog.info(suiteName + " notifyMetadataResponse(): status: "
						+ reqStatus.getErrorSource());
				TestLog.info(suiteName + " notifyMetadataResponse(): status: "
						+ reqStatus.getErrorDescription());
				break;
			}
		}

		try {
			if (metadataRequest != null)
				metadataRequest.destroy();

			if (metadataResponse != null)
				metadataResponse.destroy();
		} catch (MetadataException e) {
			TestLog.info(suiteName + " MetadataException while destrying  "
					+ e.getMessageId());
			e.printStackTrace();
		}

		
		if (gsProvider != null) {
			try {
				gsProvider.dispose();
				stall(DynamicFilterHelper.TEST_WAIT_FOR_40_SEC);
			} catch (GlobalSearchException e) {
				TestLog.info(suiteName
						+ " GlobalSearchException while destrying  "
						+ e.getMessageId());
				e.printStackTrace();
			}
		}

	}

	private void printClassificationKeys(MetadataList classificationKeys) {

		if (classificationKeys != null && classificationKeys.size() > 0) {
			for (int i = 0; i < classificationKeys.size(); i++) {
				String classificationKey = (String) classificationKeys.get(i);
				if (CLASSIFICATION_KEY != null){
					CLASSIFICATION_KEY = classificationKey;
					
					TestLog.info(suiteName + " printClassificationKeys  CLASSIFICATION_KEY: "
							+ CLASSIFICATION_KEY);
					
				}
				
				System.out.println(suiteName + "classificationKey  "
						+ classificationKey);
			}

		}

	}

	/**
	 * wait for IP to acquire,<br>
	 * if IP acquired then proceed with device discovery else not<br>
	 * */

	public void waitTimeComplete() {

		try {
			IPDiagnostics ipDiagnostics = IPManager.getInstance()
					.getIPDiagnostics();
			connectionStatus = ipDiagnostics.getIPConnectionStatus();
			TestLog.info(suiteName + "waitTimeComplete(): connectionStatus: "
					+ connectionStatus);

			if (connectionStatus == IPDiagnostics.IP_STATUS_SUCCESS) {
				ipAcquired = true;
				TestLog.info(suiteName
						+ " waitTimeComplete(): connectionStatus IPAcquired");
			}
		} catch (IPException e) {
			TestLog.info(suiteName
					+ " ====  :waitTimeComplete():IPException thrown === ");
			e.printStackTrace();
		}

		/**
		 * if ipAcquired == true<br>
		 * start GSA<br>
		 * */
		if (ipAcquired == true) {
			TestLog.info(" start search ");
			intiateGSA();
		} else if (acqCount <= 10) {
			stall(DynamicFilterHelper.TEST_SEARCH_STALL_TIME);
			timerManager.setWaitTime(DynamicFilterHelper.TEST_WAIT_FOR_40_SEC);
			acqCount++;
		}
	}

	private void intiateGSA() {
		TestLog.info(suiteName + "intiateGSA: start ");
		GlobalSearchManager globalSearchManager = GlobalSearchManager
				.getInstance();
		GlobalSearchFilter globalSearchFilter = GlobalSearchFilter
				.getGlobalSearchFilter();
		try {
			globalSearchFilter
					.setCatalogueId(DynamicFilterHelper.TEST_CATALOGUE_ID_DROID_INT);
			globalSearchFilter
					.setRegionId(DynamicFilterHelper.TEST_REGION_ID_DROID_STRING);
			globalSearchFilter.setSource(SourceType.VOD);
			//globalSearchFilter.setClassificationId(65504);
			SortCriteria sortCriteria = new SortCriteria();
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
			sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);
			gsProvider = globalSearchManager.getGlobalSearchProvider(
					globalSearchFilter, sortCriteria, this);
			gsProvider.startSearch();
			TestLog.info(suiteName + "start search ");
			stall(DynamicFilterHelper.TEST_SEARCH_STALL_TIME);
		} catch (GlobalSearchException e) {
			TestLog.info(suiteName
					+ "GlobalSearchException  raised: While search start "
					+ e.getMessageId());
		}

		TestLog.info(suiteName + "intiateGSA: end ");
	}

}
