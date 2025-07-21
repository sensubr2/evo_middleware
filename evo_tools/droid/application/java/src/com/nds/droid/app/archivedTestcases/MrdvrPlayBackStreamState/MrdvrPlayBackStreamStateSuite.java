/*****************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            : MHC_DROID        
 *  Task/Module Name   		: com.nds.droid.app.testcases.MrdvrPlayBackSuite    	  
	Author  				: AJITH JOSEPH
 *   
 *****************************************************************************
 */
package com.nds.droid.app.testcases.MrdvrPlayBackStreamState;

import com.nds.core.FeatureNotSupportedException;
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
import com.nds.core.dlna.SortCriteria;
import com.nds.core.ip.IPDiagnostics;
import com.nds.core.ip.IPException;
import com.nds.core.ip.IPManager;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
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
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;
import com.nds.epg.xtvsi.rcm.ConflictException;

/**
 * @author SunilH
 * 
 */
public class MrdvrPlayBackStreamStateSuite extends Suite implements
		BrowseResponseListener, DLNADeviceUpdateListener, GlobalSearchListener,
		TimerListener, RecordListener {

	public static int STALL_TIME = 3 * 60 * 1000;
	public static int TIMER_WAIT_TIME = 30 * 1000;
	public static int STALL_TIME_FOR_PLAYBACK = 30 * 1000;
	public static int STALL_TIME_FOR_STOP_STREAM = 30 * 1000;
	private DLNAManager dlnaManger;
	private DLNADeviceHandler dlnaDeviceHandler;
	private boolean deviceGot;
	private DeviceBrowserSettings browserSettings;
	private DLNADevice dlnaDevice;
	private String deviceUdn;
	private DLNABrowseHandler dlnaBrowseHandler;
	private DLNADeviceBrowser dlnaDeviceBrowser;
	private BrowseRequestParams browseRequestParameters;
	private boolean gotControlUrl;
	private String controlURL;
	private String objectId;
	private HNDObjectList hndObjList;
	private GlobalSearchManager gsManager;
	private GlobalSearchFilter gsFilter;
	private GlobalSearchProvider gsProvider;
	private boolean retrieveInitiated;
	private RetrievalConfig retrievalConfig;
	private GlobalSearchResultList gsResultList;
	private SearchResultItem gsResult;
	private TimerManager timerManager;
	private IPDiagnostics ipDiagnostics;
	private int connectionStatus;
	private boolean ipAcquired;
	private int acqCount;
	private RecordHelper firstRecordHelper;
	private RecordHelper secondRecordHelper;
	private ServiceSelector serviceSelector;
	private ServiceList serviceList;
	private DVBService firstService;
	private DVBService secondService;
	private DVBEventFilter eventFilter;
	private DVBEventList firstEventList;
	private DVBEventList secondEventList;
	private DVBEvent firstServiceEvent;
	private DVBEvent secondServiceEvent;
	private boolean gotRecordStartNotification;
	private XTVEventFilter xEventFilter;
	private XTVEventList xtvEventList;
	private XTVEvent xtvEvent;
	private Service service;
	/**
	 * To hold first event locator from GSA result.
	 * */
	public static XTVEventLocator xtvFirstEventLocator;

	/**
	 * To hold second event locator from GSA result.
	 * */
	public static XTVEventLocator xtvSecondEventLocator;
	/**
	 * To hold first event locator from GSA result.
	 * */
	public static XTVEventLocator xtvThirdEventLocator;

	/**
	 * To hold first event locator local event list.
	 * */
	public static XTVEventLocator localXtvEventLocator1;

	/**
	 * To hold second event locator local event list.
	 * */
	public static XTVEventLocator localXtvEventLocator2;

	/**
	 * To hold second event locator local event list.
	 * */
	public static ServiceLocator serviceLocator1;

	/**
	 * To hold second event locator local event list.
	 * */
	public static ServiceLocator serviceLocator2;

	boolean isRecordingStarted;

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.droid.framework.testapp.Suite#init(com.nds.droid.framework.testapp
	 * .TestCaseParam)
	 */
	public void init(TestCaseParam param) {
		TestLog.info(" MrdvrPlayBackStreamStateSuite :init() started() ");
		timerManager = new TimerManager();
		TestLog.info("AVJ AVJ init");
		try {
			timerManager.registerTimerListener(this);
			timerManager.setWaitTime(TIMER_WAIT_TIME);
			stall(STALL_TIME);
		} catch (InvalidParameterException e1) {
			TestLog.info("init(): InvalidParameterException: "
					+ e1.getMessageId());
		}
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.Suite#unInit()
	 */
	public void unInit() {
		firstRecordHelper = null;
		secondRecordHelper = null;
		serviceSelector = null;
		serviceList = null;
		firstService = null;
		secondService = null;
		eventFilter = null;
		firstEventList = null;
		secondEventList = null;
		firstServiceEvent = null;
		secondServiceEvent = null;
		xEventFilter = null;
		xtvEventList = null;
		xtvEvent = null;
		try {
			dlnaDeviceHandler.stopDeviceDiscovery();
		} catch (DLNAException e1) {
			TestLog.info("DLNAException while dispose " + e1.getExceptionId());
			e1.printStackTrace();
		}

		dlnaBrowseHandler.removeDeviceBrowser(dlnaDevice);

		try {
			gsProvider.dispose();
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException while dispose "
					+ e.getMessageId());
			e.printStackTrace();
		}
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.core.dlna.BrowseResponseListener#browseResponseReceived(com.nds
	 * .core.dlna.BrowseResponseEvent)
	 */
	public void browseResponseReceived(BrowseResponseEvent browseResponseEvent) {

		TestLog.info(" got browseResponseReceived notification");
		TestLog.info("AVJ browseResponseReceived start");
		if (browseResponseEvent.getRequestStatus() == BrowseResponseListener.BROWSE_REQUEST_SUCCEEDED) {
			TestLog.info("request status :"
					+ browseResponseEvent.getRequestStatus());

			try {
				hndObjList = browseResponseEvent.getHNDObjectList();
				TestLog.info("AVJ browseResponseReceived size"
						+ hndObjList.size());
				if (hndObjList.size() > 0) {
					TestLog.info("size of object list :" + hndObjList.size());
					for (int i = 0; i < hndObjList.size(); i++) {
						HNDObject hndObject = (HNDObject) hndObjList.get(i);
						TestLog.info("Title of container "
								+ hndObject.getTitle());
						if (hndObject.getTitle() == "PVR") {
							// udn = hndObject.getDeviceUDN();
							objectId = hndObject.getLocator().getHNDObjectId();
							controlURL = deviceUdn + "##" + objectId;
							gotControlUrl = true;
							TestLog.info("Controll URL FORM SUITE "
									+ controlURL);
							System.out
									.println("AVJ AVJ Controll URL FORM SUITE "
											+ controlURL);
							if (gotControlUrl) {

								gsManager = GlobalSearchManager.getInstance();
								gsFilter = GlobalSearchFilter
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

								gsFilter.setExtendedSearchParam(extendedSearchParam);

								gsFilter.setSource(SourceType.RECORDED);

								DVRFilter dvrFilter[] = new DVRFilter[1];
								dvrFilter[0] = DVRFilter.getDVRFilter();
								dvrFilter[0]
										.setBookingType(ContentFilterConstants.CONTENT_BOOKING_TYPE_FILTER_EXPLICIT);
								dvrFilter[0]
										.setEventStatus(ContentFilterConstants.EVENT_STATUS_RECORDED_MASK/*
																										 * |
																										 * ContentFilterConstants
																										 * .
																										 * EVENT_STATUS_PARTIAL_RECORDED_MASK
																										 */);
								gsFilter.setDVRFilters(dvrFilter);

								com.nds.epg.globalsearch.SortCriteria sortCriteria = new com.nds.epg.globalsearch.SortCriteria();
								sortCriteria
										.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
								sortCriteria
										.setType(SortCriteria.SORT_ORDER_ASCENDING);

								gsProvider = gsManager.getGlobalSearchProvider(
										gsFilter, sortCriteria, this);
								try {
									gsProvider.startSearch();
									stall(5 * 60 * 1000);
									TestLog.info("search start ");
								} catch (GlobalSearchException e) {
									TestLog.info("GlobalSearchException while starting search "
											+ e.getMessageId());
								}

							}
						}
					}
				} else {
					TestLog.info("hndObjList is lass zero ");
				}

			} catch (DLNAException e) {
				TestLog.info("DLNAException:" + e.getExceptionId());
			}
		}
		TestLog.info("AVJ browseResponseReceived exit");
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.core.dlna.DLNADeviceUpdateListener#deviceUpdateReceived(com.nds
	 * .core.dlna.DLNADeviceUpdateEvent)
	 */

	public void deviceUpdateReceived(DLNADeviceUpdateEvent deviceUpdateEvent) {
		TestLog.info("AVJ deviceUpdateReceived");
		TestLog.info(" Test suite :MrdvrPlayBackSuite: deviceUpdateReceived and status:"
				+ deviceUpdateEvent.getId());
		if (deviceUpdateEvent.getId() == DLNADeviceUpdateEvent.COMPATIBLE_DEVICE_ADDED) {
			TestLog.info("Test suite :MrdvrPlayBackSuite: got notification as COMPATIBLE_DEVICE_ADDED:");
			if ((((DLNADevice) deviceUpdateEvent.getDevice()).getFriendlyName())
					.startsWith("SERVER1")) {
				System.out
						.println("AVJ deviceUpdateReceived got start with MRDVR");
				TestLog.info("Test suite :MrdvrPlayBackSuite: got notification for server MRDVR");
				// deviceDiscoverySucess = true;
				if (deviceGot == false) {
					TestLog.info("Device got");
					dlnaDevice = (DLNADevice) deviceUpdateEvent.getDevice();
					String deviceType = dlnaDevice.getDeviceType();
					TestLog.info("Devcie type " + deviceType);
					String friendlyName = dlnaDevice.getFriendlyName();
					int deviceId = dlnaDevice.getDeviceID();
					TestLog.info(" Device ID " + deviceId + " Friendly name  "
							+ friendlyName);
					TestLog.info("UDNN  " + dlnaDevice.getUDN());
					TestLog.info("UDNN  " + dlnaDevice.getUDN());

					deviceUdn = dlnaDevice.getUDN();
					TestLog.info(" DEVICE UDN After Discovery sucess  "
							+ dlnaDevice.getUDN());
					deviceGot = true;
					try {
						/*
						 * TestLog.info("settting sort type as SORT_TYPE_TITLE");
						 * sortCriteria
						 * .setSortType(SortCriteria.SORT_TYPE_TITLE);
						 * TestLog.info
						 * ("settting sort order as SORT_ORDER_ASCENDING");
						 * sortCriteria
						 * .setSortOrder(SortCriteria.SORT_ORDER_ASCENDING);
						 */
						browserSettings = new DeviceBrowserSettings();
						TestLog.info("settting sortcriteria to BrowserSettings");
						// browserSettings.setSortCriteria(sortCriteria);
						// browserSettings.setAcceptLanguage("en");
						TestLog.info("setting dlnadevice to browserSetting:");
						browserSettings.setDLNADevice(dlnaDevice);

						deviceUdn = dlnaDevice.getUDN();

						TestLog.info("Device UDn " + deviceUdn);

						dlnaBrowseHandler = dlnaManger.getDLNABrowseHandler();
						dlnaDeviceBrowser = dlnaBrowseHandler
								.getDeviceBrowser(browserSettings);
						if (dlnaDeviceBrowser != null) {
							TestLog.info("dlna DeviceBrowser is not  nulll");
							browseRequestParameters = new BrowseRequestParams();
							TestLog.info("dlna DeviceBrowser is not  nulll");
							browseRequestParameters
									.setHNDObjectLoc(dlnaDeviceBrowser
											.getRootHNDObjectLocator());
							TestLog.info("setHND");
							browseRequestParameters.setCount(5);
							TestLog.info("setCount");
							browseRequestParameters.setStartIndex(0);
							System.out
									.println("AVJ deviceUpdateReceived browse");
							TestLog.info("registering browseRequest listner:");
							dlnaDeviceBrowser.browseRequest(
									browseRequestParameters, this);
							System.out
									.println("AVJ deviceUpdateReceived browse req");
							TestLog.info("wait for 4*60*1000 milisecond seconds");
							stall(4 * 60 * 1000);
						}
					} catch (DLNAException e) {
						TestLog.info("got DLNAException: " + e.getExceptionId());
					} catch (IllegalArgumentException e) {
						TestLog.info("got IllegalArgumentException:");
					}
				}
			}
		}

		TestLog.info("Device got status " + deviceGot);

		/**
		 * TODO: need to check how to validate devices are MRDVR ?.
		 * 
		 **/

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
		// TODO Auto-generated method stub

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
		TestLog.info(" MrdvrPlayBackSuite :onGlobalSearchError Notification : status is "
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
		TestLog.info(" MrdvrPlayBackSuite :onGlobalSearchExpand Notification : status is "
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
		TestLog.info("AVJ onGlobalSearchRetrieval start");
		TestLog.info(" MrdvrPlayBackSuite :onGlobalSearchRetrieval Notification : status is "
				+ status);
		try {
			gsResultList = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException : while getting results: "
					+ e.getMessageId());
			stall(0);
		}
		TestLog.info("AVJ onGlobalSearchRetrieval size"
				+ gsResultList.size());
		if (gsResultList != null && gsResultList.size() > 0) {
			TestLog.info("Global search Result Got " + gsResultList.size());
			for (int index = 0; index < gsResultList.size(); index++) {
				gsResult = (SearchResultItem) gsResultList.elementAt(index);
				TestLog.info("Is Collapsed: " + gsResult.isCollapsed());
				TestLog.info("Result Attributes: " + gsResult.getAttributes());
				TestLog.info("Relevency Score: " + gsResult.getRelevancyScore());
				TestLog.info("Content: " + gsResult.getContent());

				/**
				 * TODO: get Contian id from result
				 * */

			}

			if (gsResultList != null && gsResultList.size() > 0) {
				SearchResultItem gsOne = (SearchResultItem) gsResultList
						.elementAt(0);

				Content content = gsOne.getContent();

				if (content.getSource() == ContentSourceType.TYPE_RECORDED) {
					XTVEvent xtvEvent = (XTVEvent) content;
					TestLog.info("Name: " + xtvEvent.getName());
					TestLog.info("Rating: " + xtvEvent.getEventRating());
					TestLog.info("Content: " + xtvEvent.getEventContent());
					TestLog.info("Duration: " + xtvEvent.getEventDuration());
					TestLog.info("Start Time: " + xtvEvent.getEventStartTime());
					TestLog.info("Thumbnail URL: " + xtvEvent.getThumbnailURL());
					TestLog.info("Star Rating: " + xtvEvent.getStarRating());
					TestLog.info("Year Of Release: "
							+ xtvEvent.getYearOfRelease());

					xtvFirstEventLocator = ((XTVEventLocator) xtvEvent
							.getEventLocator());

					TestLog.info("XTV Locator from suite lower case "
							+ xtvFirstEventLocator);
					stall(0);
				}

				if (gsResultList != null && gsResultList.size() > 1) {
					SearchResultItem gsTwo = (SearchResultItem) gsResultList
							.elementAt(1);
					Content contentTwo = gsTwo.getContent();
					if (contentTwo.getSource() == ContentSourceType.TYPE_RECORDED) {
						XTVEvent xtvEvent = (XTVEvent) contentTwo;
						TestLog.info("Name: " + xtvEvent.getName());
						TestLog.info("Rating: " + xtvEvent.getEventRating());
						TestLog.info("Content: " + xtvEvent.getEventContent());
						TestLog.info("Duration: " + xtvEvent.getEventDuration());
						TestLog.info("Start Time: "
								+ xtvEvent.getEventStartTime());
						TestLog.info("Thumbnail URL: "
								+ xtvEvent.getThumbnailURL());
						TestLog.info("Star Rating: " + xtvEvent.getStarRating());
						TestLog.info("Year Of Release: "
								+ xtvEvent.getYearOfRelease());

						xtvSecondEventLocator = ((XTVEventLocator) xtvEvent
								.getEventLocator());

						TestLog.info("XTV Locator from suite lower case "
								+ xtvFirstEventLocator);
						stall(0);
					}
				} else {
					TestLog.info("result are only 1");
				}

				if (gsResultList != null && gsResultList.size() > 2) {
					SearchResultItem gsTwo = (SearchResultItem) gsResultList
							.elementAt(2);
					Content contentTwo = gsTwo.getContent();
					if (contentTwo.getSource() == ContentSourceType.TYPE_RECORDED) {
						XTVEvent xtvEvent = (XTVEvent) contentTwo;
						TestLog.info("Name: " + xtvEvent.getName());
						TestLog.info("Rating: " + xtvEvent.getEventRating());
						TestLog.info("Content: " + xtvEvent.getEventContent());
						TestLog.info("Duration: " + xtvEvent.getEventDuration());
						TestLog.info("Start Time: "
								+ xtvEvent.getEventStartTime());
						TestLog.info("Thumbnail URL: "
								+ xtvEvent.getThumbnailURL());
						TestLog.info("Star Rating: " + xtvEvent.getStarRating());
						TestLog.info("Year Of Release: "
								+ xtvEvent.getYearOfRelease());

						xtvThirdEventLocator = ((XTVEventLocator) xtvEvent
								.getEventLocator());

						TestLog.info("XTV Locator from suite lower case "
								+ xtvFirstEventLocator);
						stall(0);
					}
				} else {
					TestLog.info("result are only 2");
				}
			}

		}
		/* Start recording the normal assets which will be used for transition */
		xEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
		xEventFilter.setXTVFilterType(XTVFilterType.RECORD);
		System.out
				.println("AVJ AVJ onGlobalSearchRetrieval checkin for xtv events");
		try {
			xtvEventList = (XTVEventList) XTVManager
					.getInstance()
					.getXTVEventList(xEventFilter, XTVSortType.EVENT_START_TIME);
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException : " + e.getMessage());
		} catch (BookingException e) {
			TestLog.info("BookingException : " + e.getMessage());
		}

		TestLog.info("xtvEventList size : " + xtvEventList.size());
		if (xtvEventList.size() > 2) {
			System.out
					.println("AVJ onGlobalSearchRetrieval already presevt xtv events");
			populateXtvEventAndDvbEvent();
			stall(0);
		} else {
			TestLog.info("AVJ AVJ onGlobalSearchRetrieval new recording");
			TestLog.info("Initialise recording");
			firstRecordHelper = new RecordHelper();
			secondRecordHelper = new RecordHelper();
			isRecordingStarted = true;

			try {
				serviceSelector = new ServiceSelector();

				serviceList = serviceSelector
						.createServiceList(DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK);

				TestLog.info("serviceList size is : " + serviceList.size());

				firstRecordHelper.registerRecordListener(this, null);
				TestLog.info("registerRecordListener for first record event");

				if (serviceList.size() > 0) {

					firstService = (DVBService) serviceList.elementAt(0);

					eventFilter = (DVBEventFilter) DVBEventFilter
							.getDVBEventFilter();

					eventFilter.setEventFilterStartTime(EPGTime
							.getUTCCurrentTime());

					eventFilter.setEventFilterDuration(6 * 60 * 60);

					firstEventList = (DVBEventList) firstService
							.getServiceEventList(eventFilter);

					TestLog.info("firstEventList size is : "
							+ firstEventList.size());

					if (firstEventList.size() > 0) {
						firstServiceEvent = (DVBEvent) firstEventList
								.elementAt(0);

						firstRecordHelper.addXTVBooking(firstServiceEvent,
								BookingType.SCHEDULER_RECORD);

					}
				}

				if (serviceList.size() > 1) {
					secondService = (DVBService) serviceList.elementAt(1);

					secondEventList = (DVBEventList) secondService
							.getServiceEventList(eventFilter);
					TestLog.info("secondEventList size is : "
							+ secondEventList.size());

					if (secondEventList.size() > 0) {
						secondServiceEvent = (DVBEvent) secondEventList
								.elementAt(0);

						secondRecordHelper.addXTVBooking(secondServiceEvent,
								BookingType.SCHEDULER_RECORD);

					}
				}

			} catch (InvalidParameterException e) {
				TestLog.info("InvalidParameterException : " + e.getMessage());
			} catch (BookingException e) {
				TestLog.info("BookingException : " + e.getMessage());
			} catch (FeatureNotSupportedException e) {
				TestLog.info("FeatureNotSupportedException : " + e.getMessage());
			} catch (InvalidServiceFilterException e) {
				TestLog.info("InvalidServiceFilterException : "
						+ e.getMessage());
			} catch (InvalidServiceException e) {
				TestLog.info("InvalidServiceException : " + e.getMessage());
			} catch (InvalidEventFilterException e) {
				TestLog.info("InvalidEventFilterException : " + e.getMessage());
			} catch (ConflictException e) {
				TestLog.info("ConflictException : " + e.getMessage());
			}
			stall(300000);
		}
		TestLog.info("AVJ onGlobalSearchRetrieval exit");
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
		TestLog.info(" MrdvrPlayBackSuite :onGlobalSearchStart Notification : status is "
				+ status);

		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& (retrieveInitiated == false)) {
			try {
				retrievalConfig = new RetrievalConfig();
				TestLog.info("AVJ AVJ result count 3");
				retrievalConfig.setSize(3);
				retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);
				globalSearchProvider.retrievePage(retrievalConfig);
				retrieveInitiated = true;
			} catch (GlobalSearchException e) {
				TestLog.info("GlobalSearchException : while retrive page   "
						+ e.getMessageId());
			}

			if (retrieveInitiated == true)
				stall(10 * 60 * 1000);
			else
				stall(60 * 1000);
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
		TestLog.info(" MrdvrPlayBackSuite :onGlobalSearchStop Notification : status is "
				+ status);

	}

	public void waitTimeComplete() {
		TestLog.info("AVJ waitTimeComplete enter");
		if (isRecordingStarted == false) {
			System.out
					.println("AVJ waitTimeComplete first if recording not started");
			try {
				ipDiagnostics = IPManager.getInstance().getIPDiagnostics();
				connectionStatus = ipDiagnostics.getIPConnectionStatus();
				TestLog.info("waitTimeComplete(): connectionStatus: "
						+ connectionStatus);

				if (connectionStatus == IPDiagnostics.IP_STATUS_SUCCESS) {
					ipAcquired = true;
					TestLog.info("waitTimeComplete(): connectionStatus IPAcquired");
				}
			} catch (IPException e) {
				TestLog.info(" ==== init():IPException thrown === ");
				e.printStackTrace();
			}

			if (ipAcquired == true) {
				TestLog.info(" MrdvrPlayBackSuite :init() started() ");
				dlnaManger = DLNAManager.getInstance();

				dlnaDeviceHandler = dlnaManger
						.getDLNADeviceHandler(DLNADeviceHandler.DISCOVERY_DEVICE_TYPE_DMS);

				dlnaDeviceHandler
						.setDeviceDiscoveryFilter(DLNADeviceHandler.DISCOVERY_DEVICE_FILTER_MRDVR);

				try {
					System.out
							.println("AVJ waitTimeComplete discovery started");
					dlnaDeviceHandler.addDeviceUpdateListener(this);
					dlnaDeviceHandler.startDeviceDiscovery();
					TestLog.info(" MrdvrPlayBackSuite :discovery stated");
					stall(5 * 60 * 1000);
				} catch (DLNAException e) {
					TestLog.info(" MrdvrPlayBackSuite :DLNAException while starting device discovery "
							+ e.getExceptionId());
				}

				TestLog.info(" MrdvrPlayBackSuite :init() ends ");
			} else if (acqCount <= 10) {
				timerManager.setWaitTime(TIMER_WAIT_TIME);
				stall(STALL_TIME);
				acqCount++;
			}
		} else {
			TestLog.info("AVJ waitTimeComplete checkin record status");
			if (gotRecordStartNotification == true) {
				TestLog.info("AVJ waitTimeComplete recording");
				populateXtvEventAndDvbEvent();
				stall(0);
			}
		}
		TestLog.info("AVJ waitTimeComplete exit");
	}

	public void populateXtvEventAndDvbEvent() {
		TestLog.info("AVJ populateXtvEventAndDvbEvent enter");
		xEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
		xEventFilter.setXTVFilterType(XTVFilterType.RECORDED_ON_DISK);

		try {
			xtvEventList = (XTVEventList) XTVManager
					.getInstance()
					.getXTVEventList(xEventFilter, XTVSortType.EVENT_START_TIME);
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException : " + e.getMessage());
		} catch (BookingException e) {
			TestLog.info("BookingException : " + e.getMessage());
		}

		if ((firstRecordHelper != null) || (secondRecordHelper != null)) {
			TestLog.info("xtvEventList size : " + xtvEventList.size());

			for (int i = 0; i < xtvEventList.size(); i++) {
				xtvEvent = (XTVEvent) xtvEventList.elementAt(i);
				try {
					XTVManager.getInstance().cancelXTVEvent(
							xtvEvent.getEventLocator(),
							CancelOption.USER_RECORD_SUSPEND);

					TestLog.info("XTVManager.getInstance().cancelXTVEvent(xtvEvent.getEventLocator().CancelOption.USER_RECORD_SUSPEND)");
					TestLog.info(" CANCELLED SUCESSFULLY ");
				} catch (InvalidParameterException e) {
					TestLog.info("InvalidParameterException : "
							+ e.getMessage());
				} catch (BookingException e) {
					TestLog.info("BookingException : " + e.getMessage());
				}

			}

			try {
					firstRecordHelper.deRegisterRecordListener(this, null);
					secondRecordHelper.deRegisterRecordListener(this, null);
			} catch (InvalidParameterException e) {
				TestLog.info("InvalidParameterException : " + e.getMessage());
			}

		}

		TestLog.info("getting the xtv event and caching");
		xtvEvent = (XTVEvent) xtvEventList.elementAt(0);
		localXtvEventLocator1 = (XTVEventLocator) xtvEvent.getEventLocator();
		TestLog.info("MrdvrPlayBackSuite : got xtv locator 1");
		xtvEvent = (XTVEvent) xtvEventList.elementAt(1);
		localXtvEventLocator2 = (XTVEventLocator) xtvEvent.getEventLocator();
		TestLog.info("MrdvrPlayBackSuite : got xtv locator 2");
		timerManager.deRegisterTimerListener(this);
		TestLog.info("AVJ populateXtvEventAndDvbEvent filled xtv");
		/* Preparing the service locators */
		serviceSelector = new ServiceSelector();

		int serviceFilter = DVBServiceFilter.SVC_TYPE_ALL_MASK;

		try {
			serviceList = serviceSelector.createServiceList(serviceFilter);
			TestLog.info("MrdvrPlayBackSuite : init() : service list size "
					+ serviceList.size());

			serviceLocator1 = ((Service) serviceList.getCurrentElement())
					.getServiceLocator();
			TestLog.info("MrdvrPlayBackSuite : got service locator1");
			serviceLocator2 = ((Service) serviceList.next())
					.getServiceLocator();
			TestLog.info("AVJ populateXtvEventAndDvbEvent filled dvb");
			TestLog.info("MrdvrPlayBackSuite : got service locator2");
		} catch (FeatureNotSupportedException e) {
			TestLog.info("FeatureNotSupportedException while tuning to service "
					+ e.getExceptionId());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException while tuning to service ");
			e.printStackTrace();
		} catch (InvalidServiceFilterException e) {
			TestLog.info("InvalidServiceFilterException while tuning to service "
					+ e.getMessageId());
			e.printStackTrace();
		}
		TestLog.info("AVJ populateXtvEventAndDvbEvent exit");
	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {
		TestLog.info("AVJ recordNotification got");
		TestLog.info("Got recordNotification  : ");

		TestLog.info("Got recordNotification  : Event ID : "
				+ ((XTVEventLocator) eventLocator).getXTVEventId()
				+ ": type : " + type + "reason : " + reason);

		if (!gotRecordStartNotification
				&& type == RecordNotificationType.RECORD_STARTED) {
			TestLog.info("TimerManager : Wait for 1 min");
			timerManager.setWaitTime(200000);
			gotRecordStartNotification = true;
		}
		TestLog.info("AVJ recordNotification exit");
	}
}
