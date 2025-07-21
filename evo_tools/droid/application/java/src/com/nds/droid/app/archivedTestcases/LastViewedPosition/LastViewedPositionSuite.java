package com.nds.droid.app.testcases.LastViewedPosition;

import java.util.Hashtable;

import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.core.dlna.BrowseRequestParams;
import com.nds.core.dlna.BrowseResponseEvent;
import com.nds.core.dlna.BrowseResponseListener;
import com.nds.core.dlna.DLNABrowseHandler;
import com.nds.core.dlna.DLNADevice;
import com.nds.core.dlna.DLNADeviceBrowser;
import com.nds.core.dlna.DLNADeviceHandler;
import com.nds.core.dlna.DLNADeviceUpdateEvent;
import com.nds.core.dlna.DLNADeviceUpdateListener;
import com.nds.core.dlna.DLNAException;
import com.nds.core.dlna.DLNAManager;
import com.nds.core.dlna.DeviceBrowserSettings;
import com.nds.core.dlna.HNDObject;
import com.nds.core.dlna.HNDObjectList;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.ExtendedSearchParam;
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
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;

public class LastViewedPositionSuite extends Suite implements
		BrowseResponseListener, DLNADeviceUpdateListener, GlobalSearchListener {

	private final int STALL_GLOBAL_SEARCH = 10 * 60 * 1000;
	private final int STALL_DEVICE_DISCOVERY = 10 * 60 * 1000;
	private final int STALL_BROWSE_REQUEST = 3 * 60 * 1000;
	private final int STALL_SEARCH_RESULT_RETRIEVAL = 5 * 60 * 1000;

	public final static int STALL_CLEAR = 0;

	private DLNAManager dlnaManger;
	private DLNADeviceHandler dlnaDeviceHandler;
	private DLNADevice dlnaDevice;
	private DLNABrowseHandler dlnaBrowseHandler;

	private GlobalSearchProvider globalSearchProvider;

	private String deviceUdn;

	private boolean retrieveInitiated;

	public static final int STALL_MDM_REQUEST = 10 * 1000;
	public static final int STALL_STREAM_STOP = 5 * 1000;
	public static final int STALL_STREAM_PLAYBACK = 35 * 1000;
	public static final int STALL_REWIND = 40 * 1000;
	public static final int STALL_FASTFORWARD = 40 * 1000;
	public static final int STALL_MDMQuery = 40 * 1000;
	public static final int STALL_MDMSESSIONDESTROY = 20 * 1000;
	public static final int TIMER_WAIT_TIME = 20 * 1000;
	public static final int STALL_WAIT_END_POSITION = 1 * 60 * 1000;
	public static final int STALL_WAIT_PAUSE = 5 * 1000;

	public static EventLocator xtvLocator;

	/**
	 * To hold first event locator from GSA result.
	 * */
	public static XTVEventLocator xtvFirstEventLocator;

	/**
	 * To hold seconf event locator from GSA result.
	 * */
	public static XTVEventLocator xtvSecondEventLocator;

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.droid.framework.testapp.Suite#init(com.nds.droid.framework.testapp
	 * .TestCaseParam)
	 */
	public void init(TestCaseParam param) {
		TestLog.info("[LastViewedPositionSuite][init()] Inside init()");

		TestLog.info("[LastViewedPositionSuite][init()] get dlna Manager");
		dlnaManger = DLNAManager.getInstance();

		TestLog
				.info("[LastViewedPositionSuite][init()] Get dlna Device Handler");
		dlnaDeviceHandler = dlnaManger
				.getDLNADeviceHandler(DLNADeviceHandler.DISCOVERY_DEVICE_TYPE_DMS);

		TestLog
				.info("[LastViewedPositionSuite][init()] Set device discovery filter");
		dlnaDeviceHandler
				.setDeviceDiscoveryFilter(DLNADeviceHandler.DISCOVERY_DEVICE_FILTER_MRDVR);

		try {
			TestLog
					.info("[LastViewedPositionSuite][init()] Add device update listener");
			dlnaDeviceHandler.addDeviceUpdateListener(this);

			TestLog
					.info("[LastViewedPositionSuite][init()] Start device discovery");
			dlnaDeviceHandler.startDeviceDiscovery();

			TestLog
					.info("[LastViewedPositionSuite][init()] Wait for device discovery");
			stall(STALL_DEVICE_DISCOVERY);

		} catch (DLNAException e) {
			TestLog.info("[LastViewedPositionSuite][init()]  DLNAException : "
					+ e.getExceptionId() + " : " + e.getMessage());
		}

		TestLog.info("[LastViewedPositionSuite][init()] Exit from init()");

	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.Suite#unInit()
	 */
	public void unInit() {

		TestLog.info("[LastViewedPositionSuite][unInit()] Inside unInit()");

		try {
			TestLog
					.info("[LastViewedPositionSuite][unInit()] Stop device discovery");
			dlnaDeviceHandler.stopDeviceDiscovery();

			TestLog
					.info("[LastViewedPositionSuite][unInit()] remove dlna browser handler");
			dlnaBrowseHandler.removeDeviceBrowser(dlnaDevice);

			TestLog
					.info("[LastViewedPositionSuite][unInit()] Dispose global search provider");
			System.gc();
			stall(20 * 1000);
		} catch (DLNAException e) {
			TestLog.info("[LastViewedPositionSuite][unInit()] DLNAException : "
					+ e.getExceptionId() + " : " + e.getMessage());
		}

		globalSearchProvider = null;
		dlnaBrowseHandler = null;
		dlnaDevice = null;
		dlnaManger = null;
		
		TestLog.info("[LastViewedPositionSuite][unInit()] Exit from unInit()");
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.core.dlna.BrowseResponseListener#browseResponseReceived(com.nds
	 * .core.dlna.BrowseResponseEvent)
	 */

	public void browseResponseReceived(BrowseResponseEvent browseResponseEvent) {

		TestLog
				.info("[LastViewedPositionSuite][browseResponseReceived()] Inside browseResponseReceived()");

		HNDObjectList hndObjList = null;

		GlobalSearchManager globalSearchManager = null;
		GlobalSearchFilter globalSearchFilter = null;
		SortCriteria sortCriteria = null;
		DVRFilter[] dvrFilters = null;

		String controlURL = null;
		String objectId = null;

		boolean gotControlUrl = false;

		if (browseResponseEvent.getRequestStatus() == BrowseResponseListener.BROWSE_REQUEST_SUCCEEDED) {
			TestLog
					.info("[LastViewedPositionSuite][browseResponseReceived()] Request status :"
							+ browseResponseEvent.getRequestStatus());

			try {
				hndObjList = browseResponseEvent.getHNDObjectList();
				if (hndObjList.size() > 0) {
					TestLog
							.info("[LastViewedPositionSuite][browseResponseReceived()] Size of object list :"
									+ hndObjList.size());
					for (int i = 0; i < hndObjList.size(); i++) {
						HNDObject hndObject = (HNDObject) hndObjList.get(i);
						TestLog
								.info("[LastViewedPositionSuite][browseResponseReceived()] Title of container "
										+ hndObject.getTitle());
						if (hndObject.getTitle() == "PVR") {
							// udn = hndObject.getDeviceUDN();
							objectId = hndObject.getLocator().getHNDObjectId();
							controlURL = deviceUdn + "##" + objectId;
							gotControlUrl = true;
							TestLog
									.info("[LastViewedPositionSuite][browseResponseReceived()] Controll URL FORM SUITE "
											+ controlURL);
							System.out
									.println("[LastViewedPositionSuite][browseResponseReceived()] Controll URL FORM SUITE "
											+ controlURL);
							if (gotControlUrl) {

								globalSearchManager = GlobalSearchManager
										.getInstance();
								globalSearchFilter = GlobalSearchFilter
										.getGlobalSearchFilter();

								ExtendedSearchParam extendedSearchParam = ExtendedSearchParam
										.getExtendedSearchParam();

								String[] urlList = new String[1];
								/**
								 * control URL is from suite MrdvrGsaSuite.java
								 * */
								urlList[0] = controlURL;
								extendedSearchParam
										.setExtendedParam(
												ExtendedSearchParam.PARAM_TYPE_SEARCH_LOCATION_URL,
												urlList);

								globalSearchFilter
										.setExtendedSearchParam(extendedSearchParam);

								/**
								 * 
								 * create array of DVRFilter
								 * */
								dvrFilters = new DVRFilter[1];

								dvrFilters[0] = DVRFilter.getDVRFilter();

								dvrFilters[0]
										.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);

								dvrFilters[0]
										.setEventStatus(ContentFilterConstants.EVENT_STATUS_RECORDED_MASK);

								globalSearchFilter
										.setSource(SourceType.RECORDED);
								globalSearchFilter.setDVRFilters(dvrFilters);
								sortCriteria = new SortCriteria();
								sortCriteria
										.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
								sortCriteria
										.setType(SortCriteria.SORT_ORDER_ASCENDING);

								globalSearchProvider = globalSearchManager
										.getGlobalSearchProvider(
												globalSearchFilter,
												sortCriteria, this);
								try {
									globalSearchProvider.startSearch();
									stall(STALL_GLOBAL_SEARCH);
									TestLog.info("search start ");
								} catch (GlobalSearchException e) {
									TestLog
											.info("[LastViewedPositionSuite][browseResponseReceived()] GlobalSearchException : "
													+ e.getMessageId()
													+ " : "
													+ e.getMessage());
								}

							}
						}
					}
				} else {
					TestLog
							.info("[LastViewedPositionSuite][browseResponseReceived()]  HndObjList is zero ");
				}

			} catch (DLNAException e) {
				TestLog
						.info("[LastViewedPositionSuite][browseResponseReceived()] DLNAException:"
								+ e.getExceptionId() + " : " + e.getMessage());
			}
		}
		TestLog
				.info("[LastViewedPositionSuite][browseResponseReceived()] Exit from browseResponseReceived()");
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.core.dlna.DLNADeviceUpdateListener#deviceUpdateReceived(com.nds
	 * .core.dlna.DLNADeviceUpdateEvent)
	 */

	public void deviceUpdateReceived(DLNADeviceUpdateEvent deviceUpdateEvent) {

		TestLog
				.info("[LastViewedPositionSuite][deviceUpdateReceived()] Inside deviceUpdateReceived()");

		DLNADeviceBrowser dlnaDeviceBrowser = null;
		DeviceBrowserSettings browserSettings = null;
		BrowseRequestParams browseRequestParameters = null;

		boolean deviceGot = false;

		TestLog
				.info(" [LastViewedPositionSuite][deviceUpdateReceived()]  Id : "
						+ deviceUpdateEvent.getId());
		if (deviceUpdateEvent.getId() == DLNADeviceUpdateEvent.COMPATIBLE_DEVICE_ADDED) {

			// deviceDiscoverySucess = true;
			if (deviceGot == false) {

				dlnaDevice = (DLNADevice) deviceUpdateEvent.getDevice();
				String deviceType = dlnaDevice.getDeviceType();
				TestLog
						.info("[LastViewedPositionSuite][deviceUpdateReceived()] Devcie type "
								+ deviceType);
				String friendlyName = dlnaDevice.getFriendlyName();
				int deviceId = dlnaDevice.getDeviceID();
				System.out.println("[LastViewedPositionSuite][deviceUpdateReceived()] Device ID "
								+ deviceId + " Friendly name  " + friendlyName);


				if (friendlyName.equals("SERVER1")) {
					deviceGot = true;
					
				deviceUdn = dlnaDevice.getUDN();
					System.out.println("[LastViewedPositionSuite][deviceUpdateReceived()] UDN : "
									+ deviceUdn+ " NAME:" +friendlyName);
				}

				if(deviceGot){

				try {

					TestLog
							.info("[LastViewedPositionSuite][deviceUpdateReceived()] Gettting BrowserSettings");
					browserSettings = new DeviceBrowserSettings();

					TestLog
							.info("[LastViewedPositionSuite][deviceUpdateReceived()] Setting dlnadevice to browserSetting:");
					browserSettings.setDLNADevice(dlnaDevice);

					dlnaBrowseHandler = dlnaManger.getDLNABrowseHandler();

					dlnaDeviceBrowser = dlnaBrowseHandler
							.getDeviceBrowser(browserSettings);

					if (dlnaDeviceBrowser != null) {

						browseRequestParameters = new BrowseRequestParams();

						browseRequestParameters
								.setHNDObjectLoc(dlnaDeviceBrowser
										.getRootHNDObjectLocator());
						TestLog
								.info("[LastViewedPositionSuite][deviceUpdateReceived()] SetHND");
						browseRequestParameters.setCount(5);
						TestLog
								.info("[LastViewedPositionSuite][deviceUpdateReceived()] SetCount");
						browseRequestParameters.setStartIndex(0);

						TestLog
								.info("[LastViewedPositionSuite][deviceUpdateReceived()] Registering browseRequest listner:");
						dlnaDeviceBrowser.browseRequest(
								browseRequestParameters, this);

						TestLog
								.info("[LastViewedPositionSuite][deviceUpdateReceived()] Wait for 3*60*1000 milisecond seconds");
						stall(STALL_BROWSE_REQUEST);
					}
				} catch (DLNAException e) {
					TestLog
							.info("[LastViewedPositionSuite][deviceUpdateReceived()] DLNAException : "
									+ e.getExceptionId()
									+ " : "
									+ e.getMessage());
				} catch (IllegalArgumentException e) {
					TestLog
							.info("[LastViewedPositionSuite][deviceUpdateReceived()] IllegalArgumentException : "
									+ e.getMessage());
				}
			}
		}
		}

		TestLog
				.info("[LastViewedPositionSuite][deviceUpdateReceived()] Device got status "
						+ deviceGot);

	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchClose(com
	 * .nds.epg.globalsearch.GlobalSearchProvider, int)
	 */

	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {

		if (status == SearchStatus.DISPOSE_SUCCESS) {
			TestLog.info("Dispose sucess");
		}

	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchError(com
	 * .nds.epg.globalsearch.GlobalSearchProvider, int)
	 */

	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog
				.info("[LastViewedPositionSuite][onGlobalSearchError()]Status is "
						+ status);

	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchExpand(com
	 * .nds.epg.globalsearch.GlobalSearchProvider, int)
	 */

	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog
				.info("[LastViewedPositionSuite][onGlobalSearchExpand()]Status is "
						+ status);

	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchRetrieval
	 * (com.nds.epg.globalsearch.GlobalSearchProvider, int)
	 */

	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {
		TestLog
				.info("[LastViewedPositionSuite][onGlobalSearchRetrieval()] Inside onGlobalSearchRetrieval()");

		GlobalSearchResultList globalSearchResultList = null;
		SearchResultItem searchResultItem = null;

		TestLog
				.info(" [LastViewedPositionSuite][onGlobalSearchRetrieval()] Status is "
						+ status);
		try {
			globalSearchResultList = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog
					.info("[LastViewedPositionSuite][onGlobalSearchRetrieval()]  GlobalSearchException : "
							+ e.getMessageId() + " : " + e.getMessage());
			stall(STALL_CLEAR);
		}

		if (globalSearchResultList != null && globalSearchResultList.size() > 0) {
			TestLog
					.info("[LastViewedPositionSuite][onGlobalSearchRetrieval()] Global search Result Size : "
							+ globalSearchResultList.size());
			for (int index = 0; index < globalSearchResultList.size(); index++) {
				searchResultItem = (SearchResultItem) globalSearchResultList
						.elementAt(index);
				TestLog
						.info("[LastViewedPositionSuite][onGlobalSearchRetrieval()] Is Collapsed: "
								+ searchResultItem.isCollapsed());
				TestLog
						.info("[LastViewedPositionSuite][onGlobalSearchRetrieval()] Result Attributes: "
								+ searchResultItem.getAttributes());
				TestLog
						.info("[LastViewedPositionSuite][onGlobalSearchRetrieval()] Relevency Score: "
								+ searchResultItem.getRelevancyScore());
				TestLog
						.info("[LastViewedPositionSuite][onGlobalSearchRetrieval()] Content: "
								+ searchResultItem.getContent());

				/**
				 * TODO: get Contian id from result
				 * */

			}

			if (globalSearchResultList != null
					&& globalSearchResultList.size() > 0) {
				SearchResultItem gsOne = (SearchResultItem) globalSearchResultList
						.elementAt(0);

				Content content = gsOne.getContent();

				if (content.getSource() == ContentSourceType.TYPE_RECORDED) {
					XTVEvent xtvEvent = (XTVEvent) content;
					TestLog
							.info("[LastViewedPositionSuite][onGlobalSearchRetrieval()] Name: "
									+ xtvEvent.getName());
					TestLog
							.info("[LastViewedPositionSuite][onGlobalSearchRetrieval()] Rating: "
									+ xtvEvent.getEventRating());
					TestLog
							.info("[LastViewedPositionSuite][onGlobalSearchRetrieval()] Content: "
									+ xtvEvent.getEventContent());
					TestLog
							.info("[LastViewedPositionSuite][onGlobalSearchRetrieval()] Duration: "
									+ xtvEvent.getEventDuration());
					TestLog
							.info("[LastViewedPositionSuite][onGlobalSearchRetrieval()] Start Time: "
									+ xtvEvent.getEventStartTime());
					TestLog
							.info("[LastViewedPositionSuite][onGlobalSearchRetrieval()] Thumbnail URL: "
									+ xtvEvent.getThumbnailURL());
					TestLog
							.info("[LastViewedPositionSuite][onGlobalSearchRetrieval()] Star Rating: "
									+ xtvEvent.getStarRating());
					TestLog
							.info("[LastViewedPositionSuite][onGlobalSearchRetrieval()] Year Of Release: "
									+ xtvEvent.getYearOfRelease());

					xtvFirstEventLocator = ((XTVEventLocator) xtvEvent
							.getEventLocator());

					xtvLocator = xtvFirstEventLocator;

					TestLog
							.info("[LastViewedPositionSuite][onGlobalSearchRetrieval()] XTV Locator from suite lower case "
									+ xtvFirstEventLocator);
					stall(STALL_CLEAR);
				}

				if (globalSearchResultList != null
						&& globalSearchResultList.size() > 1) {
					SearchResultItem gsTwo = (SearchResultItem) globalSearchResultList
							.elementAt(2);
					Content contentTwo = gsTwo.getContent();
					if (contentTwo.getSource() == ContentSourceType.TYPE_RECORDED) {
						XTVEvent xtvEvent = (XTVEvent) contentTwo;
						TestLog
								.info("[LastViewedPositionSuite][onGlobalSearchRetrieval()] Name: "
										+ xtvEvent.getName());
						TestLog
								.info("[LastViewedPositionSuite][onGlobalSearchRetrieval()] Rating: "
										+ xtvEvent.getEventRating());
						TestLog
								.info("[LastViewedPositionSuite][onGlobalSearchRetrieval()] Content: "
										+ xtvEvent.getEventContent());
						TestLog
								.info("[LastViewedPositionSuite][onGlobalSearchRetrieval()] Duration: "
										+ xtvEvent.getEventDuration());
						TestLog
								.info("[LastViewedPositionSuite][onGlobalSearchRetrieval()] Start Time: "
										+ xtvEvent.getEventStartTime());
						TestLog
								.info("[LastViewedPositionSuite][onGlobalSearchRetrieval()] Thumbnail URL: "
										+ xtvEvent.getThumbnailURL());
						TestLog
								.info("[LastViewedPositionSuite][onGlobalSearchRetrieval()] Star Rating: "
										+ xtvEvent.getStarRating());
						TestLog
								.info("[LastViewedPositionSuite][onGlobalSearchRetrieval()] Year Of Release: "
										+ xtvEvent.getYearOfRelease());

						xtvSecondEventLocator = ((XTVEventLocator) xtvEvent
								.getEventLocator());

						TestLog
								.info("[LastViewedPositionSuite][onGlobalSearchRetrieval()] XTV Locator from suite lower case "
										+ xtvFirstEventLocator);

						try {
							globalSearchProvider.dispose();
							stall(20 * 6000);
						} catch (GlobalSearchException e) {
							TestLog
									.info("[LastViewedPositionSuite][unInit()] GlobalSearchException"
											+ e.getMessageId()
											+ " : "
											+ e.getMessage());
						}
					}
				}
			}

		}

		TestLog
				.info("[LastViewedPositionSuite][onGlobalSearchRetrieval()] Exit from onGlobalSearchRetrieval()");

	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchStart(com
	 * .nds.epg.globalsearch.GlobalSearchProvider, int)
	 */

	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog
				.info("[LastViewedPositionSuite][onGlobalSearchStart()] Inside onGlobalSearchStart()");

		RetrievalConfig retrievalConfig = null;

		TestLog
				.info(" [LastViewedPositionSuite][onGlobalSearchStart()] Status is "
						+ status);

		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& (retrieveInitiated == false)) {
			try {
				retrievalConfig = new RetrievalConfig();
				retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);
				globalSearchProvider.retrievePage(retrievalConfig);
				retrieveInitiated = true;
			} catch (GlobalSearchException e) {
				TestLog
						.info("[LastViewedPositionSuite][onGlobalSearchStart()] GlobalSearchException : "
								+ e.getMessageId() + " : " + e.getMessage());
			}

			if (retrieveInitiated == true)
				stall(STALL_SEARCH_RESULT_RETRIEVAL);
			else
				stall(STALL_CLEAR);
		}

	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchStop(com.
	 * nds.epg.globalsearch.GlobalSearchProvider, int)
	 */

	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog
				.info(" [LastViewedPositionSuite][onGlobalSearchStop()] Status is "
						+ status);

	}

	public static void destroyMDMSession(MetadataRequest metadataRequest,
			MetadataResponseEvent metadataResponse) {

		if (metadataRequest != null) {
			try {
				metadataRequest.destroy();
			} catch (MetadataException e) {

				TestLog
						.info(" [LastViewedPositionSuite][destroyMDMSession()] MetadataException whilr destroying  "
								+ e.getMessageId());
			}
		}

		if (metadataResponse != null) {
			metadataResponse.destroy();
		}

	}

	public static boolean compareLVP(MetadataResponseEvent metadataResponse,
			long streamPosition) {

		boolean success = false;

		MetadataRequestStatus metadataRequestStatus = null;
		MetadataDescriptorList metadataDescriptorList = null;
		MetadataDescriptor metadataDescriptor = null;
		Long lastPlaybackPosition = null;

		if (metadataResponse != null) {
			metadataRequestStatus = metadataResponse.getRequestStatus();
			TestLog
					.info("[LastViewedPositionSuite][compareLVP()]  Request Status: "
							+ metadataRequestStatus.getStatus());
		}

		if (metadataRequestStatus != null) {
			switch (metadataRequestStatus.getStatus()) {
			case MetadataRequestStatus.SUCCESS:
				// Get the metadatadescriptor list.
				metadataDescriptorList = metadataResponse.getDescriptorList();

				if (metadataDescriptorList != null) {

					TestLog
							.info("[LastViewedPositionSuite][compareLVP()] Size: "
									+ metadataDescriptorList.size());
					if (metadataDescriptorList.size() > 0) {

						for (int index = 0; index < metadataDescriptorList
								.size(); index++) {

							metadataDescriptor = (MetadataDescriptor) metadataDescriptorList
									.elementAt(index);

							try {
								lastPlaybackPosition = (Long) metadataDescriptor
										.getProperty(MetadataPropertyType.PROPERTY_LAST_PLAYBACK_POSITION);
								if (lastPlaybackPosition != null) {
									TestLog
											.info("[LastViewedPositionSuite][compareLVP()] Playback position before stopping : "
													+ streamPosition);
									TestLog
											.info("[LastViewedPositionSuite][compareLVP()] Last View Position : "
													+ lastPlaybackPosition
															.longValue());

									if (lastPlaybackPosition.longValue() == streamPosition) {
										success = true;
									} else {
										success = false;
									}

								}
							} catch (IllegalArgumentException e) {
								TestLog
										.info("[LastViewedPositionSuite][compareLVP()] IllegalArgumentException "
												+ e.getMessage());
								success = false;
							} catch (MetadataException e) {
								TestLog
										.info("[LastViewedPositionSuite][compareLVP()] MetadataException "
												+ e.getMessageId()
												+ " : "
												+ e.getMessage());
								success = false;
							}

						}

					}

				}
				break;
			case MetadataRequestStatus.TIMEDOUT:
			case MetadataRequestStatus.PARTIAL:
			case MetadataRequestStatus.FAILURE:

				success = false;
				break;
			}
		}

		return success;
	}

	public static MetadataRequest startMDMQueryForLastViewPosition(
			XTVEventLocator locator, MetadataRequestListener listener) {

		MetadataManager metadataManager = null;
		ParamBag paramBag = null;
		int[] paramArr;
		RequestInfo requestInfo = null;
		Hashtable hashtable = null;
		MetadataRequest metadataRequest = null;

		TestLog
				.info("[LastViewedPositionSuite][startMDMQueryForLastViewPosition()] Inside startMDMQueryForLastViewPosition()");

		if ((listener != null) && (locator != null)) {
			try {
				TestLog
						.info("[LastViewedPositionSuite][startMDMQueryForLastViewPosition()] MDM search started");
				metadataManager = MetadataManager.getInstance();
				requestInfo = metadataManager.createRequestInfo();

				hashtable = new Hashtable();

				hashtable
						.put(new Integer(MetadataFilterTypes.LOCATOR), locator);

				paramArr = new int[1];
				paramArr[0] = MetadataPropertyType.PROPERTY_LAST_PLAYBACK_POSITION;
				paramBag = metadataManager.createParamBag(paramArr);

				requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL,
						hashtable);

				// requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL,
				// hashtable);
				// status = true;

				metadataRequest = metadataManager.createMetadataRequest(
						requestInfo, paramBag);
				metadataRequest.registerMetadataRequestListener(listener);

				TestLog
						.info("[LastViewedPositionSuite][startMDMQueryForLastViewPosition()] Send MDM search request");
				metadataRequest.send();

			} catch (IllegalArgumentException e) {
				TestLog
						.info("[LastViewedPositionSuite][startMDMQueryForLastViewPosition()] IllegalArgumentException "
								+ e.getMessage());
			} catch (MetadataException e) {
				TestLog
						.info("[LastViewedPositionSuite][startMDMQueryForLastViewPosition()] MetadataException "
								+ e.getMessageId() + " : " + e.getMessage());
			}
		}

		TestLog
				.info("[LastViewedPositionSuite][startMDMQueryForLastViewPosition()] Exit from startMDMQueryForLastViewPosition()");

		return metadataRequest;

	}

}
