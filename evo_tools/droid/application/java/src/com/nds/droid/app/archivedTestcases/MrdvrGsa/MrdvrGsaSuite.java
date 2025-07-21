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
 *  Task/Module Name   		: com.nds.droid.app.testcases.MrdvrGsa    	  
 * 	File Name  				: MrdvrGsaSuite.java             
 * 	Author  				: sunilh                 
 *   
 *****************************************************************************
 */
package com.nds.droid.app.testcases.MrdvrGsa;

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
import com.nds.core.dlna.DeviceDiscoveryStatus;
import com.nds.core.dlna.DeviceDiscoveryStatusListener;
import com.nds.core.dlna.HNDObject;
import com.nds.core.dlna.HNDObjectList;
import com.nds.core.dlna.SortCriteria;
import com.nds.core.ip.IPDiagnostics;
import com.nds.core.ip.IPException;
import com.nds.core.ip.IPManager;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.si.event.GroupContent;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.PDLEvent;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;


/**
 * <strong>
 * <li> wait for IP to be Acquire </li>
 * <li> Start Device discovery once IP Acquired </li>
 * <li> Browse once device  Got </li>
 * <li>After browse response search PVR container </li>
 * <li> create search URL using device UDN and PVR container object id  </li>
 * </strong>
 * */
public class MrdvrGsaSuite extends Suite implements BrowseResponseListener, DLNADeviceUpdateListener ,TimerListener , DeviceDiscoveryStatusListener {

	
	public static final int WAITING_TIME = 3*60*1000;
	
	public static final int WAITING_TIME_FOR_GS = 3*60*1000;
	
	public static final int DISPOSE_TIME = 20*1000;
	
	public static final int MAX_RESULTS = 100;
	
	public static int STALL_TIME = 2 * 60 * 1000;
	
	public static int TIMER_WAIT_TIME = 10 * 1000;
	
	public static int CLEAR_WAITING=0;
	
	private DLNAManager dlnaManger;
	
	private DLNADeviceHandler dlnaDeviceHandler;
	
	
	private DeviceBrowserSettings browserSettings = null;
	
	private DLNADevice dlnaDevice;
	
	private BrowseRequestParams browseRequestParameters = null;


	private SortCriteria sortCriteria = new SortCriteria();

	private DLNABrowseHandler dlnaBrowseHandler;

	private DLNADeviceBrowser dlnaDeviceBrowser;


	private HNDObjectList hndObjList;

	private String objectId;

	private boolean deviceGot;

	private String deviceUdn;

	private boolean browseSucess;

	public static String searchUrl;
	
	public static  boolean deviceDiscoveryFailed;
	
	public static String URL;

	private TimerManager timerManager;
	
	private IPDiagnostics ipDiagnostics;
	
	private int connectionStatus;
	
	private boolean ipAcquired;
	
	private int acqCount;

	/**
	 * wait for IP to acquire then start Device discovery.
	 * */

	public void init(TestCaseParam param) {
		TestLog.info(" MrdvrGsaSuite :init() started() ");
		timerManager = new TimerManager();
		try {
			timerManager.registerTimerListener(this);
			timerManager.setWaitTime(TIMER_WAIT_TIME);
			stall(STALL_TIME);
		} catch (InvalidParameterException e1) {
			TestLog.info("MrdvrGsaSuite init(): InvalidParameterException: "
					+ e1.getMessageId());
		}
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.Suite#unInit()
	 */
	public void unInit() {
		TestLog.info("Uninit");
		
		/**
		 * remove device update listener 
		 * */
		dlnaDeviceHandler.removeDeviceUpdateListener(this);
		
		/**
		 * remove device update listener 
		 * */
		dlnaDeviceHandler.removeDeviceDiscoveryStatusListener(this);
		
		
	    /**
	     *  remove device browser
	     * */	
		TestLog.info("remove dlnaBrowseHandler:");
		dlnaBrowseHandler.removeDeviceBrowser(dlnaDevice);
		
		/**
		 * stop device discovery
		 * */
		try {
			dlnaDeviceHandler.stopDeviceDiscovery();
		} catch (DLNAException e) {
			TestLog
					.info("DLNAException while stoping discovery :MrdvrGsaSuite "
							+ e.getExceptionId());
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
		TestLog.info(" got browseResponseReceived notification "+browseResponseEvent.getRequestStatus());
		if (browseResponseEvent.getRequestStatus() == BrowseResponseListener.BROWSE_REQUEST_SUCCEEDED) {
			TestLog.info("request status :"
					+ browseResponseEvent.getRequestStatus());

			try {
				hndObjList = browseResponseEvent.getHNDObjectList();
				if (hndObjList.size() > 0) {
					TestLog.info("size of HND object list :" + hndObjList.size());
					for (int i = 0; i < hndObjList.size(); i++) {
						HNDObject hndObject = (HNDObject) hndObjList.get(i);
						String titleOfContainer = hndObject.getTitle();
						TestLog
								.info("MrdvrGsaSuite :browseResponseReceived() : titleOfContainer "
										+ titleOfContainer);
						if (titleOfContainer == "PVR") {
							/**
							 * Device UDN discovery session
							 * */
							deviceUdn = dlnaDevice.getUDN();
							TestLog.info("UDN  " + deviceUdn);
							/**
							 * object id from browse session
							 * */
							objectId = hndObject.getLocator().getHNDObjectId();
							TestLog.info("objectId  " + objectId);

							/**
							 * concat both device UDN and OBJECT ID to foam a
							 * search URL which is input for Global search
							 * */
							searchUrl = deviceUdn + "##" + objectId;
							TestLog.info("Control URL " + searchUrl);
							browseSucess = true;
							stall(CLEAR_WAITING);
							break;

						}
					}
				} else {
					TestLog.info("hndObjList size is zero ");
				}

			} catch (DLNAException e) {
				TestLog.info("DLNAException:" + e.getExceptionId());
			}
		}else
		{
			TestLog.info("browse fails");
		}
	}

	/* (non-Javadoc)
	 * @see com.nds.core.dlna.DLNADeviceUpdateListener#deviceUpdateReceived(com.nds.core.dlna.DLNADeviceUpdateEvent)
	 */

	public void deviceUpdateReceived(DLNADeviceUpdateEvent deviceUpdateEvent) {

		TestLog
				.info(" Test case :MrdvrBrowseContentSuite: deviceUpdateReceived and status:"
						+ deviceUpdateEvent.getId());
		if (deviceUpdateEvent.getId() == DLNADeviceUpdateEvent.COMPATIBLE_DEVICE_ADDED) {
			TestLog
					.debug("Test case :MrdvrBrowseContentSuite: got notification as COMPATIBLE_DEVICE_ADDED:");
			if (deviceGot == false) {
				TestLog.info("Device got");
				dlnaDevice = (DLNADevice) deviceUpdateEvent.getDevice();
				String deviceType = dlnaDevice.getDeviceType();
				TestLog.info("Devcie type " + deviceType);
				String friendlyName = dlnaDevice.getFriendlyName();
				int deviceId = dlnaDevice.getDeviceID();
				TestLog.info(" Device ID " + deviceId + " Friendly name  "
						+ friendlyName);
				
				/**
				 * search for required  device using Device friendly name 
				 * */
				if (friendlyName.equals("SERVER1")) {
					deviceGot = true;
				}
				if (deviceGot) {
					try {
						TestLog.info("settting sort type as SORT_TYPE_TITLE");
						sortCriteria.setSortType(SortCriteria.SORT_TYPE_TITLE);
						TestLog
								.info("settting sort order as SORT_ORDER_ASCENDING");
						sortCriteria
								.setSortOrder(SortCriteria.SORT_ORDER_ASCENDING);
						browserSettings = new DeviceBrowserSettings();
						TestLog
								.info("settting sortcriteria to BrowserSettings");
						//browserSettings.setSortCriteria(sortCriteria);
					   // browserSettings.setAcceptLanguage("en");
						TestLog.info("setting dlnadevice to browserSetting:");
						browserSettings.setDLNADevice(dlnaDevice);

						TestLog.info("Device UDn " + dlnaDevice.getUDN());

						dlnaBrowseHandler = dlnaManger.getDLNABrowseHandler();
						dlnaDeviceBrowser = dlnaBrowseHandler
								.getDeviceBrowser(browserSettings);
						if (dlnaDeviceBrowser != null) {
							browseRequestParameters = new BrowseRequestParams();
							browseRequestParameters
									.setHNDObjectLoc(dlnaDeviceBrowser
											.getRootHNDObjectLocator());
							browseRequestParameters.setCount(5);
							browseRequestParameters.setStartIndex(0);
							TestLog.info("registering browseRequest listner:");
							dlnaDeviceBrowser.browseRequest(
									browseRequestParameters, this);
							TestLog
									.info("wait for 4*60*1000 milisecond seconds for browse");
							stall(WAITING_TIME);

						} else {
							TestLog.info("dlnaDeviceBrowser object is null :");

						}

					} catch (DLNAException e) {
						TestLog.info("got DLNAException:");
					} catch (IllegalArgumentException e) {
						TestLog.info("got IllegalArgumentException:");
					}
				}

			}
		}

	}

	public static void printGlobalSearchResultList(
			GlobalSearchResultList gsResultList) {
		SearchResultItem gsResult = null;
		int size = 0;
		if (gsResultList != null) {
			TestLog.info("MrdvrGsaSuite :printGlobalSearchResultList :Result List size: " + gsResultList.size());
			while (size < gsResultList.size()) {
				TestLog.info("Result No " + gsResultList.getCurrentIndex());
				gsResult = (SearchResultItem) gsResultList.elementAt(size);
				printGlobalSearchResult(gsResult);
				size++;
			}
		}
	}


	/**
	 * Method to display the test results for the global search result items.
	 * 
	 * @param gsResult
	 *            Global Search result Item
	 */
	public static void printGlobalSearchResult(SearchResultItem gsResult) {

		XTVEventLocator xtvLoc = null;

		TestLog.info("MrdvrGsaSuite :printGlobalSearchResult() block start");
		if (gsResult != null) {
			TestLog.info("Is Collapsed: " + gsResult.isCollapsed());
			TestLog.info("Result Attributes: " + gsResult.getAttributes());
			TestLog.info("Relevency Score: " + gsResult.getRelevancyScore());
			TestLog.info("Content: " + gsResult.getContent());

			Content content = gsResult.getContent();
			if ((content != null) && (gsResult.isCollapsed() != true)) {
				TestLog.info("Content Source: " + content.getSource());
				TestLog.info("Content Origin : " + content.getOrigin());
				switch (content.getSource()) {
				case ContentSourceType.TYPE_RECORDED:
					XTVEvent xtvEvent = (XTVEvent) content;
					TestLog.info("Name: " + xtvEvent.getName());
					TestLog.info("Rating: " + xtvEvent.getEventRating());
					TestLog.info("Content: " + xtvEvent.getEventContent());
					TestLog.info("Duration: " + xtvEvent.getEventDuration());
					TestLog.info("Start Time: " + xtvEvent.getEventStartTime());
					TestLog
							.info("Thumbnail URL: "
									+ xtvEvent.getThumbnailURL());
					TestLog.info("Star Rating: " + xtvEvent.getStarRating());
					TestLog.info("Year Of Release: "
							+ xtvEvent.getYearOfRelease());
					
					TestLog.info("is series event ?? : " + xtvEvent.isSeriesEvent());
					
					
					xtvLoc = (XTVEventLocator) xtvEvent.getEventLocator();
					
					
					
					if (xtvLoc != null) {
						TestLog.info("XTV Prog Id: " + xtvLoc.getXTVEventId());
					} else {
						TestLog.info("NULL xtvLocator");
					}
					try {
						TestLog.info("Event Viewed Status: "
								+ xtvEvent.getEventViewedStatus());
						
						TestLog.info("Disk storage type "
								+ xtvEvent.getEventDiskStoreType());

					/*	TestLog.info("Event booking status : "
								+ xtvEvent.getEventBookingStatus());*/
						TestLog.info("Event Record status : "
								+ xtvEvent.getEventRecordStatus());
					} catch (BookingException e) {
						TestLog.info("BookingException: " + e.getMessageId());
					}
					TestLog.info("Event Booking Time: "
							+ xtvEvent.getEventBookingTime());
					break;

				case ContentSourceType.TYPE_DOWNLOADED:
					PDLEvent pdlEvent = (PDLEvent) content;
					TestLog.info("Name: " + pdlEvent.getName());
					TestLog.info("Rating: " + pdlEvent.getEventRating());
					TestLog.info("Content: " + pdlEvent.getEventContent());
					TestLog.info("Duration: " + pdlEvent.getEventDuration());
					TestLog.info("Start Time: " + pdlEvent.getEventStartTime());
					TestLog
							.info("Thumbnail URL: "
									+ pdlEvent.getThumbnailURL());
					TestLog.info("Star Rating: " + pdlEvent.getStarRating());
					TestLog.info("Year Of Release: "
							+ pdlEvent.getYearOfRelease());
					xtvLoc = (XTVEventLocator) pdlEvent.getEventLocator();
					if (xtvLoc != null) {
						TestLog.info("XTV Prog Id: " + xtvLoc.getXTVEventId());
					} else {
						TestLog.info("NULL xtvLocator");
					}
					try {
						TestLog.info("Event Viewed Status: "
								+ pdlEvent.getEventViewedStatus());

					} catch (BookingException e) {
						TestLog.info("BookingException: " + e.getMessage());
					}
					TestLog.info("Event Booking Time: "
							+ pdlEvent.getEventBookingTime());
					break;

				case ContentSourceType.TYPE_VOD:
				case ContentSourceType.TYPE_RESTART_TV:
				case ContentSourceType.TYPE_GROUP:
					GroupContent groupContent = (GroupContent) content;
					
					TestLog.info("getEventName: " + groupContent.getTitle());
					TestLog
							.info("getNumberOfMembers: "
									+ groupContent.getNumberOfMembers());
					TestLog
							.info("getParentalRating: "
									+ groupContent.getParentalRating());
					TestLog.info("getType: " + groupContent.getType());
					
				
					TestLog.info("Star Rating: " + groupContent.getStarRating());
					TestLog.info("Year Of Release: "
							+ groupContent.getYearOfRelease());
					break;

				default:
					TestLog.info("Invalid content source type");
					break;
				}

			}
		} else {
			TestLog.info("NULL SearchResultItem");
		}
		TestLog.info("printGlobalSearchResult() block end");
	}
	
	/**
	 * Method to print Search Error compare SourceAndResultSame
	 * 
	 * @param status
	 *            :SearchStatus
	 */

	public static void printGlobalSearchStatus(int status) {

		TestLog.info("searchStatus  " + status);
		switch (status) {
		case SearchStatus.INITIATED:
			TestLog.info("searchStatus: Search INITIATED");
			break;
		case SearchStatus.IN_PROGRESS:
			TestLog.info("searchStatus: Search IN_PROGRESS");
			break;
		
		case SearchStatus.COMPLETED:
			TestLog.info("searchStatus: Search COMPLETED");
			break;
		case SearchStatus.RETRIEVAL_SUCCESS:
			TestLog.info("searchStatus: Search RETRIEVAL_SUCCESS");
			break;
		
		case SearchStatus.DISPOSE_SUCCESS:
			TestLog.info("searchStatus: Search DISPOSE_SUCCESS");
			break;
		
		
		case SearchStatus.FAILED:
			TestLog.info("searchStatus: Search FAILED");
			break;
		case SearchStatus.INTERRUPTED:
			TestLog.info("searchStatus: Search INTERRUPTED");
			break;
		case SearchStatus.TIMEDOUT:
			TestLog.info("searchStatus: Search TIMEDOUT");
			break;
		case SearchStatus.TIMEDOUT_STOP_FAILED:
			TestLog.info("searchStatus: Search TIMEDOUT_STOP_FAILED");
			break;
		case SearchStatus.DISPOSE_FAILED:
			TestLog.info("searchStatus: Search DISPOSE_FAILED");
			break;
		case SearchStatus.RETRIEVAL_FAILED:
			TestLog.info("searchStatus: Search RETRIEVAL_FAILED");
			break;
		case SearchStatus.RETRIEVAL_INSUFFICIENT:
			TestLog.info("searchStatus: Search RETRIEVAL_INSUFFICIENT");
			break;
		case SearchStatus.STOP_FAILED:
			TestLog.info("searchStatus: Search STOP_FAILED");
			break;
		case SearchStatus.EXPAND_RESULT_FAILED:
			TestLog.info("searchStatus: Search EXPAND_RESULT_FAILED");
			break;
		}

	}
	


	/**
	 * wait for IP to acquire,<br> 
	 * if IP acquired then proceed  with device discovery else not<br>  
	 * */
	
	public void waitTimeComplete() {
		try {
			ipDiagnostics = IPManager.getInstance().getIPDiagnostics();
			connectionStatus = ipDiagnostics.getIPConnectionStatus();
			TestLog.info("waitTimeComplete(): connectionStatus: "
					+ connectionStatus);

			if (connectionStatus == IPDiagnostics.IP_STATUS_SUCCESS) {
				ipAcquired = true;
				TestLog.info("MrdvrGsaSuite: waitTimeComplete(): connectionStatus IPAcquired");
			}
		} catch (IPException e) {
			TestLog.info(" ==== MrdvrGsaSuite :waitTimeComplete():IPException thrown === ");
			e.printStackTrace();
		}
		
        /**
         * if  ipAcquired == true<br> 
         *  startDeviceDiscovery<br>
         * */
		if (ipAcquired == true) {
			TestLog.info(" start device discovey ");
			 intiateDeviceDiscovery();
		} else if (acqCount <= 10) {
			stall(STALL_TIME);
			timerManager.setWaitTime(TIMER_WAIT_TIME);
			acqCount++;
		}
	}
	
	/**
	 * start device discovery 
	 * */
	private void intiateDeviceDiscovery()
	{
		
		TestLog.info(" MrdvrGsaSuite: () : start");
		dlnaManger = DLNAManager.getInstance();
		dlnaDeviceHandler = dlnaManger
				.getDLNADeviceHandler(DLNADeviceHandler.DISCOVERY_DEVICE_TYPE_DMS);
		dlnaDeviceHandler
				.setDeviceDiscoveryFilter(DLNADeviceHandler.DISCOVERY_DEVICE_FILTER_MRDVR);

		try {
			dlnaDeviceHandler.addDeviceUpdateListener(this);
			dlnaDeviceHandler.startDeviceDiscovery();
			TestLog.info("discovery stated");
			TestLog.info("Stall for 1 mins");
			stall(WAITING_TIME);
		} catch (DLNAException e) {
			TestLog.info("DLNAException while starting device discovery "
					+ e.getExceptionId());
		}
		TestLog.info(" MrdvrGsaSuite: intiateDeviceDiscovery() : end");
	}
	

	/**
	 * to handle  failure scenarios if device discovery it self fails
	 * */
	public void deviceDiscoveryStatusReceived(
			DeviceDiscoveryStatus deviceDiscoveryStatus) {
		TestLog.info("MrdvrGsaSuite:  deviceDiscoveryStatusReceived "
				+ deviceDiscoveryStatus.getDiscoveryStatus());

		if (deviceDiscoveryStatus.getDiscoveryStatus() == DeviceDiscoveryStatus.DEVICE_DISCOVERY_STATUS_DISCOVERY_FAILED) {
			deviceDiscoveryFailed = true;
		}

		

	}
}
