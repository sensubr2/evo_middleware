package com.nds.droid.app.testcases.MrdvrAggregateListing;

import java.util.Hashtable;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.globalsearch.ContentFilterConstants;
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
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.XTVEventLocator;

public class Mrdvr_AGG_LIST_003_GSAMDMandPlayback extends TestCase implements GlobalSearchListener, MetadataRequestListener, StreamStateListener{

	private static int STALL_GLOBAL_SEARCH = 30 * 60 * 1000;
	private static int STALL_CLEAR = 0;
	private int STALL_SEARCH_RESULT_RETRIEVAL = 5 * 60 * 1000;
	private int STALL_MDM_REQUEST = 5 * 60 * 1000;
	private int STALL_STREAM_PLAYBACK = 5 * 60 * 1000;
	private int STALL_STREAM_STOP = 1 * 60 * 1000;

	
	private GlobalSearchProvider globalSearchProvider = null;
	private XTVEventLocator xtvEventLocator = null;
	
	private MetadataRequest metadataRequest = null;
	private MetadataResponseEvent metadataResponse = null;
	

	private StreamManager streamManager = null;

	private int totalCount = 0;
	private int count = 0;

	private boolean retrieveInitiated = false;
	private boolean isTestCasePassed = false;
	private boolean isStreamStarted = false;
	private boolean isSearchStarted = false;

	public boolean init(String sequenceId, TestCaseParam param) {

		GlobalSearchManager globalSearchManager = null;
		GlobalSearchFilter globalSearchFilter = null;
		SortCriteria sortCriteria = null;
		DVRFilter[] dvrFilters = null;
		DVRFilter dvrFilter1 = null;
		DVRFilter dvrFilter2 = null;
				
		streamManager = StreamManager.getInstance();

		globalSearchManager = GlobalSearchManager.getInstance();
		globalSearchFilter = GlobalSearchFilter.getGlobalSearchFilter();

		globalSearchFilter.setSource(SourceType.RECORDED);

		sortCriteria = new SortCriteria();
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		sortCriteria.setType(SortCriteria.SORT_TYPE_TITLE);

		dvrFilters = new DVRFilter[2];
		
		dvrFilter1 = DVRFilter.getDVRFilter();
		dvrFilter2 = DVRFilter.getDVRFilter();
		
		TestLog.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][init()] Setting DVR filters ");

		dvrFilters[0] = dvrFilter1;
		dvrFilter1.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);
		dvrFilter1.setEventStatus(ContentFilterConstants.EVENT_STATUS_RECORDED_MASK);
		
		dvrFilters[1] = dvrFilter2;
		dvrFilter2.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);
		dvrFilter2.setEventStatus(ContentFilterConstants.EVENT_STATUS_PARTIAL_RECORDED_MASK);
		
		TestLog.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][init()] Setting DVR filters to  globalSearchFilter");
		globalSearchFilter.setDVRFilters(dvrFilters);
		
		TestLog.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][init()] Setting DVR filters globalSearchProvider");
		globalSearchProvider = globalSearchManager.getGlobalSearchProvider(
				globalSearchFilter, sortCriteria, this);
		try {
			globalSearchProvider.startSearch();
			isSearchStarted = true;
			stall(STALL_GLOBAL_SEARCH);
			TestLog.info("search start ");
			
		} catch (GlobalSearchException e) {
			TestLog
					.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][init()] GlobalSearchException : "
							+ e.getMessageId() + " : " + e.getMessage());
			isSearchStarted = false;
		}

		return isSearchStarted;
	}

	public void execute() {
		TestLog
				.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][execute()] ");
		
		Stream stream = null;
		
		if (isSearchStarted) {
			try {
				TestLog
						.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][execute()] Dispose global search provider");
				globalSearchProvider.dispose();
				
				
				if(isStreamStarted){
					stream = streamManager.getStream();
					
					if(stream != null){
						stream.stop();
					}
					
				}
				
				stall(STALL_STREAM_STOP);
				
			} catch (GlobalSearchException e) {
				TestLog.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][execute()] GlobalSearchException : "+ e.getMessageId());
			} catch (StreamException e) {
				TestLog.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][execute()] StreamException : "+ e.getMessageId());
			}
		}
		
		

	}

	public void unInit() {

		try {
			streamManager.deRegisterListener(
					StreamListener.STREAM_STATE_LISTENER, this);
		} catch (InvalidParameterException e) {
			TestLog.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][unInit()] InvalidParameterException : "+ e.getMessageId());
		}
		
		if (isTestCasePassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

		
		
		globalSearchProvider = null;
		xtvEventLocator = null;
		metadataRequest = null;
		metadataResponse = null;
		streamManager = null;
		
		System.gc();
	}

	public void onGlobalSearchClose(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog
				.info("[GlobalSearchListenerImpl][onGlobalSearchClose()] Status : "
						+ status);
		stall(STALL_CLEAR);
	}

	public void onGlobalSearchError(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog
				.info("[GlobalSearchListenerImpl][onGlobalSearchError()] Status : "
						+ status);
		stall(STALL_CLEAR);
	}

	public void onGlobalSearchExpand(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog
				.info("[GlobalSearchListenerImpl][onGlobalSearchExpand()] Status : "
						+ status);
		stall(STALL_CLEAR);
	}

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog
				.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Inside onGlobalSearchRetrieval()");

		GlobalSearchResultList globalSearchResultList = null;
		SearchResultItem searchResultItem = null;
		
		MetadataManager metadataManager = null;
		RequestInfo requestInfo = null;
		Hashtable hashtable = null;
		ParamBag paramBag = null;
		int[] paramArr = null;
		
		
		
		TestLog
				.info(" [GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Status is "
						+ status);
		try {
			
			globalSearchResultList = globalSearchProvider
					.getSearchResultList();

			if (globalSearchResultList != null) {
				TestLog
						.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Global search Result Size : "
								+ globalSearchResultList.size());

				metadataManager = MetadataManager.getInstance();
				requestInfo = metadataManager.createRequestInfo();
				paramArr = new int[1];
				paramArr[0] = MetadataPropertyType.PROPERTY_RECORDED_SIZE;
				paramBag = metadataManager.createParamBag(paramArr);

				searchResultItem = (SearchResultItem) globalSearchResultList
						.elementAt(0);
				// MrdvrAggregateListingSuite.printGlobalSearchResult(searchResultItem);

				if (searchResultItem != null) {

					boolean validateResult = MrdvrAggregateListingSuite
							.validateResult(searchResultItem,
									MrdvrAggregateListingSuite.INVALID);
					TestLog.info("validateResult "+validateResult);
					if (validateResult) {

						isTestCasePassed = true;
					} else {
						isTestCasePassed = false;
						
					}
					xtvEventLocator = MrdvrAggregateListingSuite
							.getXtvLocatorFromGlobalSearchResult(searchResultItem);
					// isTestCasePassed = true;

					hashtable = new Hashtable();
					TestLog
							.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] : Filling HAsh Table");
					hashtable.put(new Integer(MetadataFilterTypes.LOCATOR),
							xtvEventLocator);

					TestLog
							.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] : Set Request Data");
					requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL,
							hashtable);
					TestLog
							.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] : Create Metadata Request");
					metadataRequest = metadataManager
							.createMetadataRequest(requestInfo, paramBag);
					TestLog
							.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] : Register Listener");
					metadataRequest.registerMetadataRequestListener(this);
					TestLog
							.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Send MDM search request");
					metadataRequest.send();
					
					stall(STALL_MDM_REQUEST);
				}

			} else {
				isTestCasePassed = false;
			}
			stall(STALL_MDM_REQUEST);

		} catch (GlobalSearchException e) {
			TestLog
					.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()]  GlobalSearchException : "
							+ e.getMessageId() + " : " + e.getMessage());
		} catch (IllegalArgumentException e) {
			TestLog
					.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()]  IllegalArgumentException : "
							+ e.getMessage());
		} catch (MetadataException e) {
			TestLog
					.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()]  MetadataException : "
							+ e.getMessageId() + " : " + e.getMessage());
		}

		TestLog
				.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Exit from onGlobalSearchRetrieval()");
	}

	public void onGlobalSearchStart(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog
				.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] Inside onGlobalSearchStart()");

		RetrievalConfig retrievalConfig = null; 
		
		TestLog
				.info(" [GlobalSearchListenerImpl][onGlobalSearchStart()] Status is "
						+ status);

		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& (retrieveInitiated == false)) {

			
			try {
				totalCount = globalSearchProvider.getResultCount();
				TestLog
						.info("[GlobalSearchListenerImpl][onGlobalSearchRetrieval()] Total Result Count : "
								+ totalCount);
				retrievalConfig = new RetrievalConfig();
				retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);
				globalSearchProvider.retrievePage(retrievalConfig);
				retrieveInitiated = true;
			} catch (GlobalSearchException e) {
				TestLog
						.info("[GlobalSearchListenerImpl][onGlobalSearchStart()] GlobalSearchException : "
								+ e.getMessageId() + " : " + e.getMessage());
			}

			if (retrieveInitiated == true) {
				stall(STALL_SEARCH_RESULT_RETRIEVAL);
			} else {
				stall(STALL_CLEAR);
			}
		}
	}

	public void onGlobalSearchStop(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog
				.info(" [GlobalSearchListenerImpl][onGlobalSearchStop()] Status is "
						+ status);
		

	}

	public void destroyMDMSession() {
		TestLog
				.info(" [Mrdvr_AGG_LIST_003_GSAMDMandPlayback][destroyMDMSession()] Inside destroyMDMSession()");
		try {

			if (metadataRequest != null) {
				metadataRequest.destroy();
				TestLog
						.info(" [Mrdvr_AGG_LIST_003_GSAMDMandPlayback][destroyMDMSession()] Destroying metadata request");
			}

			if (metadataResponse != null) {
				TestLog
						.info(" [Mrdvr_AGG_LIST_003_GSAMDMandPlayback][destroyMDMSession()] Destroying metadata response");
				metadataResponse.destroy();
			}

			metadataRequest = null;
			metadataResponse = null;

			System.gc();

		} catch (MetadataException e) {
			TestLog
					.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][destroyMDMSession()] MetadataException : "
							+ e.getMessageId() + " : " + e.getMessage());
		}
		TestLog
				.info(" [Mrdvr_AGG_LIST_003_GSAMDMandPlayback][destroyMDMSession()] Exit from destroyMDMSession()");
	}

	public void notifyMetadataResponse(MetadataResponseEvent statusEvent) {
		TestLog
				.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][notifyMetadataResponse()] Inside notifyMetadataResponse()");

		MetadataRequestStatus metadataRequestStatus = null;
		MetadataDescriptorList metadataDescriptorList = null;
		MetadataDescriptor metadataDescriptor = null;
		Long recordedSize = null;
		
		TestLog
				.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][notifyMetadataResponse()] statusEvent: "
						+ statusEvent);
		metadataResponse = statusEvent;

		if (metadataResponse != null) {
			metadataRequestStatus = metadataResponse.getRequestStatus();
			TestLog
					.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][notifyMetadataResponse()]  Request Status: "
							+ metadataRequestStatus.getStatus());
		}

		if (metadataRequestStatus != null) {
			switch (metadataRequestStatus.getStatus()) {
			case MetadataRequestStatus.SUCCESS:
				// Get the metadatadescriptor list.
				metadataDescriptorList = statusEvent.getDescriptorList();
				if (metadataDescriptorList != null) {
					TestLog
							.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][notifyMetadataResponse()] Size: "
									+ metadataDescriptorList.size());
					if (metadataDescriptorList.size() > 0) {

						for (int index = 0; index < metadataDescriptorList
								.size(); index++) {

							metadataDescriptor = (MetadataDescriptor) metadataDescriptorList
									.elementAt(index);

							try {
								recordedSize = (Long) metadataDescriptor
										.getProperty(MetadataPropertyType.PROPERTY_RECORDED_SIZE);
								if (recordedSize != null) {
									TestLog
											.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][notifyMetadataResponse()] Record Size : "
													+ recordedSize
															.longValue());
									// isTestCasePassed = true;

									destroyMDMSession();

									try {
										TestLog
												.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][notifyMetadataResponse()] Listenr regitered");
										streamManager
												.registerListener(
														StreamListener.STREAM_STATE_LISTENER,
														this);

										TestLog
												.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][notifyMetadataResponse()] Start Palyback");
										streamManager.playback(
												xtvEventLocator, 0);
										stall(STALL_STREAM_PLAYBACK);
										
									} catch (InvalidParameterException e) {
										TestLog
												.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][notifyMetadataResponse()]InvalidParameterException while play back ");
									} catch (StreamException e) {
										TestLog
												.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][notifyMetadataResponse()] StreamException while play back "
														+ e.getMessageId());
									}

								} else {
									isTestCasePassed = false;
								}
							} catch (IllegalArgumentException e) {
								TestLog
										.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][notifyMetadataResponse()] IllegalArgumentException "
												+ e.getMessage());
								isTestCasePassed = false;
							} catch (MetadataException e) {
								TestLog
										.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][notifyMetadataResponse()] MetadataException "
												+ e.getMessageId()
												+ " : "
												+ e.getMessage());
								isTestCasePassed = false;
							}

						}

					}
				}
				break;
			case MetadataRequestStatus.TIMEDOUT:
			case MetadataRequestStatus.PARTIAL:
			case MetadataRequestStatus.FAILURE:

				isTestCasePassed = false;
				break;
			}
		}
		TestLog
				.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][notifyMetadataResponse()] Exit from notifyMetadataResponse()");
	}

	public void streamStateChanged(int streamType, int newState) {

		Stream stream = null;

		TestLog
				.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][streamStateChanged()] Inside streamStateChanged()");

		TestLog
				.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][streamStateChanged()] StreamType : "
						+ streamType + "and NewState : " + newState);

		if (StreamType.PLAYBACK == streamType) {
			

			if (newState == StreamStateListener.STREAM_STARTED && isTestCasePassed ==true ) {
				isStreamStarted = true;
				
				try {
					stream = streamManager.getStream();
					stream.stop();
					TestLog
							.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][streamStateChanged()] stream stop called ");
					stall(STALL_STREAM_STOP);
				} catch (StreamException e) {
					TestLog
							.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][streamStateChanged()] StreamException : "
									+ e.getMessageId());
				}
			} else if (newState == StreamStateListener.STREAM_STOPPED
					&& isTestCasePassed == true) {
				isTestCasePassed = true;
				isStreamStarted = false;

				stall(STALL_CLEAR);
			}

		} else {
			TestLog
					.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][streamStateChanged()] PlayBack failed");
		}

		TestLog
				.info("[Mrdvr_AGG_LIST_003_GSAMDMandPlayback][streamStateChanged()] Exit from streamStateChanged()");

	}

}