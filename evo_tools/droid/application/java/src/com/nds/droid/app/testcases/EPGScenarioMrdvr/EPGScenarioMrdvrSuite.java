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
 * 	File Name  				: EPGScenarioSuite.java             
 * 	Author  				: sunilh                 
 *   
 *****************************************************************************
 */
package com.nds.droid.app.testcases.EPGScenarioMrdvr;

import java.util.Enumeration;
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
import com.nds.epg.metadata.AudioLang;
import com.nds.epg.metadata.AwardInfo;
import com.nds.epg.metadata.BaseContent;
import com.nds.epg.metadata.BaseOffer;
import com.nds.epg.metadata.Classification;
import com.nds.epg.metadata.ContentDRMDetails;
import com.nds.epg.metadata.ContentDelivery;
import com.nds.epg.metadata.Credit;
import com.nds.epg.metadata.CriticsReview;
import com.nds.epg.metadata.DRMDetails;
import com.nds.epg.metadata.ExtendedDescription;
import com.nds.epg.metadata.FECM;
import com.nds.epg.metadata.Genre;
import com.nds.epg.metadata.GroupInfo;
import com.nds.epg.metadata.Keyword;
import com.nds.epg.metadata.Media;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataList;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.OfferDRMDetails;
import com.nds.epg.metadata.RelatedMaterial;
import com.nds.epg.metadata.SubtitleLang;
import com.nds.epg.metadata.WebKey;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.IPEvent;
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
public class EPGScenarioMrdvrSuite extends Suite implements BrowseResponseListener, DLNADeviceUpdateListener ,TimerListener , DeviceDiscoveryStatusListener {

	
	public static final int WAITING_TIME = 5*60*1000;
	
	public static final int WAITING_TIME_FOR_GS = 5*60*1000;
	
	public static final int DISPOSE_TIME = 20*1000;
	
	public static final int MAX_RESULTS = 40;
	
	public static int STALL_TIME = 5 * 60 * 1000;
	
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
		System.out.println(" EPGScenarioSuite :init() started() ");
		
		try {
			TestLog.info("calling GC");
			TestLog.info("calling GC");
			System.gc();
			TestLog.info("called GC");
			TestLog.info("called GC");
		} catch (Exception e1) {
			TestLog.info("Exception while GC");
			TestLog.info("Exception while GC");
		}
		timerManager = new TimerManager();
		try {
			timerManager.registerTimerListener(this);
			timerManager.setWaitTime(TIMER_WAIT_TIME);
			stall(STALL_TIME);
		} catch (InvalidParameterException e1) {
			TestLog.info("EPGScenarioSuite init(): InvalidParameterException: "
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
					.info("DLNAException while stoping discovery :EPGScenarioSuite "
							+ e.getExceptionId());
		}
		
		
		browseRequestParameters=null;
		browserSettings=null;
		deviceUdn=null;
		dlnaBrowseHandler=null;
		dlnaDeviceBrowser=null;
		dlnaDevice=null;
		sortCriteria=null;
		dlnaManger=null;
		hndObjList=null;
		
		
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

		try {
			TestLog.info("before sucess calling GC");
			TestLog.info("calling GC");
			System.gc();
			TestLog.info("called GC");
			TestLog.info("called GC");
		} catch (Exception e1) {
			TestLog.info("Exception while GC");
			TestLog.info("Exception while GC");
		}
		if (browseResponseEvent.getRequestStatus() == BrowseResponseListener.BROWSE_REQUEST_SUCCEEDED) {
			TestLog.info("request status :"
					+ browseResponseEvent.getRequestStatus());

			
			try {
				TestLog.info("After browse sucess calling GC");
				TestLog.info("calling GC");
				System.gc();
				TestLog.info("called GC");
				TestLog.info("called GC");
			} catch (Exception e1) {
				TestLog.info("Exception while GC");
				TestLog.info("Exception while GC");
			}
			try {
				hndObjList = browseResponseEvent.getHNDObjectList();
				if (hndObjList.size() > 0) {
					TestLog.info("size of HND object list :" + hndObjList.size());
					for (int i = 0; i < hndObjList.size(); i++) {
						HNDObject hndObject = (HNDObject) hndObjList.get(i);
						String titleOfContainer = hndObject.getTitle();
						TestLog
								.info("EPGScenarioSuite :browseResponseReceived() : titleOfContainer "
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
							TestLog.info("Search URL " + searchUrl);
							browseSucess = true;
							try {
								TestLog.info("calling GC");
								TestLog.info("calling GC");
								System.gc();
								TestLog.info("called GC");
								TestLog.info("called GC");
							} catch (Exception e1) {
								TestLog.info("Exception while GC");
								TestLog.info("Exception while GC");
							}
							stall(CLEAR_WAITING);
							hndObjList=null;
							hndObject=null;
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
				if (friendlyName.equals("MRDVR")) {
					deviceGot = true;
				}
				if (deviceGot) {
					try {
						
						try {
							TestLog.info("calling GC");
							TestLog.info("calling GC");
							System.gc();
							TestLog.info("called GC");
							TestLog.info("called GC");
						} catch (Exception e1) {
							TestLog.info("Exception while GC");
							TestLog.info("Exception while GC");
						}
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
							
							try {
								TestLog.info("after browse request calling GC");
								TestLog.info("calling GC");
								System.gc();
								TestLog.info("called GC");
								TestLog.info("called GC");
							} catch (Exception e1) {
								TestLog.info("Exception while GC");
								TestLog.info("Exception while GC");
							}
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
			TestLog.info("EPGScenarioSuite :printGlobalSearchResultList :Result List size: " + gsResultList.size());
			while (size < gsResultList.size()) {
				TestLog.info("printGlobalSearchResultList Result No " + gsResultList.getCurrentIndex());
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

		TestLog.info("EPGScenarioSuite :printGlobalSearchResult() block start");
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

				case ContentSourceType.TYPE_PDL:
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
				TestLog.info("EPGScenarioSuite: waitTimeComplete(): connectionStatus IPAcquired");
			}
		} catch (IPException e) {
			TestLog.info(" ==== EPGScenarioSuite :waitTimeComplete():IPException thrown === ");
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
		
		TestLog.info(" EPGScenarioSuite: () : start");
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
		TestLog.info(" EPGScenarioSuite: intiateDeviceDiscovery() : end");
	}
	

	/**
	 * to handle  failure scenarios if device discovery it self fails
	 * */
	public void deviceDiscoveryStatusReceived(
			DeviceDiscoveryStatus deviceDiscoveryStatus) {
		TestLog.info("EPGScenarioSuite:  deviceDiscoveryStatusReceived "
				+ deviceDiscoveryStatus.getDiscoveryStatus());

		if (deviceDiscoveryStatus.getDiscoveryStatus() == DeviceDiscoveryStatus.DEVICE_DISCOVERY_STATUS_DISCOVERY_FAILED) {
			deviceDiscoveryFailed = true;
		}

		

	}
	
	/**
	 * Method to display the BaseContent details.
	 * 
	 * @param baseContent
	 *            BaseContent object.
	 */
	public static void printBaseContent(BaseContent baseContent) {
		TestLog.info("Displaying BaseContent details--->");
		if (baseContent != null) {
			TestLog.info("Locator : " + baseContent.getLocator());
			TestLog.info("Content type: " + baseContent.getType());
			TestLog.info("isAdult: " + baseContent.isAdult());
			TestLog.info("ContentSource: " + baseContent.getSource());
			TestLog.info("EventId: " + baseContent.getEventId());
			TestLog.info("ParentalRating: " + baseContent.getParentalRating());
			TestLog.info("ContentTitle: " + baseContent.getTitle());
			TestLog.info("GroupInfo: " + baseContent.getGroupInfo());
			TestLog.info("Service: " + baseContent.getService());
			TestLog.info("ContentDuration: " + baseContent.getDuration());
			TestLog.info("ContentStartTime: " + baseContent.getStartTime());
			TestLog.info("StarRating: " + baseContent.getStarRating());
			TestLog.info("AudioType: " + baseContent.getAudioType());
			TestLog.info("AspectRatio: " + baseContent.getAspectRatio());
			TestLog.info("VideoFormat: " + baseContent.getVideoFormat());
			TestLog.info("EndAvailibility: " + baseContent.getEndAvailibility());
			TestLog.info("ProductionYear: " + baseContent.getProductionYear());
			TestLog.info("ProductionLocation: "
					+ baseContent.getProductionLocation());
			TestLog.info("isCatchup: " + baseContent.isCatchup());
			if (baseContent.getUserNibbles() != null) {
				String userNibble = new String(baseContent.getUserNibbles());
				TestLog.info("UserNibble: " + userNibble);
			}
			printGroupInfo(baseContent.getGroupInfo());
		}
	}

	/**
	 * Method to display the GroupInfo details.
	 * 
	 * @param grpInfo
	 *            GroupInfo object.
	 */
	public static void printGroupInfo(GroupInfo grpInfo) {
		TestLog.info("Displaying GroupInfo details--->");
		if (grpInfo != null) {
			TestLog.info("SeriesId: " + grpInfo.getId());
			TestLog.info("Parent Locator: " + grpInfo.getParentLocator());
			TestLog.info("GroupType: " + grpInfo.getType());
			TestLog.info("EpisodeTitle: " + grpInfo.getEpisodeTitle());
			TestLog.info("SeasonNumber: " + grpInfo.getSeasonNumber());
			TestLog.info("EpisodeNumber: " + grpInfo.getEpisodeNumber());
			TestLog.info("MemberCount: " + grpInfo.getMemberCount());
		}
	}

	/**
	 * Method to display the DRMDetails details.
	 * 
	 * @param drmFlags
	 *            DRMDetails object.
	 */
	public static void printDRMDetails(DRMDetails drmDetails) {
		TestLog.info("Displaying DRMDetails details--->");
		if (drmDetails != null) {
			TestLog.info("isIPPV: " + drmDetails.isIPPV());
			TestLog.info("isOPPV: " + drmDetails.isOPPV());
			TestLog.info("isSubscription: " + drmDetails.isSubscription());
			TestLog.info("isFree: " + drmDetails.isFree());
			TestLog.info("Price: " + drmDetails.getPrice());
			TestLog.info("CurrencySymbol: " + drmDetails.getCurrencySymbol());
			TestLog.info("isISU: " + drmDetails.isISU());
			TestLog.info("rentalDuration: " + drmDetails.getRentalDuration());
		}
	}

	/**
	 * Method to display the ContentDRMDetails details.
	 * 
	 * @param contentDrmDetails
	 *            DRMDetails object.
	 */
	public static void printContentDRMFlags(ContentDRMDetails contentDrmDetails) {
		TestLog.info("Displaying ContentDRMDetails details--->");
		if (contentDrmDetails != null) {
			printDRMDetails(contentDrmDetails.getDRMDetails());
			TestLog.info("OfferEndDateTime: "
					+ contentDrmDetails.getOfferEndDateTime());
		}
	}

	/**
	 * Method to display the Media details.
	 * 
	 * @param media
	 *            Media object.
	 */
	public static void printExtendedDescription(ExtendedDescription extndDesc) {
		TestLog.info("Displaying ExtendedDescription details--->");
		if (extndDesc != null) {
			TestLog.info("Key: " + extndDesc.getKey());
			TestLog.info("Value: " + extndDesc.getValue());
		}
	}

	/**
	 * Method to display the ExtendedDescription list.
	 * 
	 * @param extdDescList
	 *            MetadataList object.
	 */
	public static void printExtendedDescriptionList(MetadataList extdDescList) {
		TestLog.info("Displaying ExtendedDescriptionList details--->");
		if (extdDescList != null) {
			TestLog.info("ListSize: " + extdDescList.size());
			if (extdDescList.size() > 0) {
				for (int count = 0; count < extdDescList.size(); count++) {
					TestLog.info("Media Item[" + count + "]--->");
					printExtendedDescription((ExtendedDescription) extdDescList
							.get(count));
				}
			}
		}
	}

	/**
	 * Method to display the OfferDRMDetails details.
	 * 
	 * @param offerDrmDetails
	 *            DRMDetails object.
	 */
	public static void printOfferDRMFlags(OfferDRMDetails offerDrmDetails) {
		TestLog.info("Displaying OfferDRMDetails details--->");
		if (offerDrmDetails != null) {
			printDRMDetails(offerDrmDetails.getDRMDetails());
			TestLog.info("hasFECM: " + offerDrmDetails.hasFECM());
		}
	}

	/**
	 * Method to display the Media details.
	 * 
	 * @param media
	 *            Media object.
	 */
	public static void printMedia(Media media) {
		TestLog.info("Displaying Media details--->");
		if (media != null) {
			TestLog.info("MediaUri: " + media.getUri());
			TestLog.info("MediaType: " + media.getType());
		}
	}

	/**
	 * Method to display the MediaList details.
	 * 
	 * @param mediaList
	 *            CreditList object.
	 */
	public static void printMediaList(MetadataList mediaList) {
		TestLog.info("Displaying MediaList details--->");
		if (mediaList != null) {
			TestLog.info("ListSize: " + mediaList.size());
			if (mediaList.size() > 0) {
				for (int count = 0; count < mediaList.size(); count++) {
					TestLog.info("Media Item[" + count + "]--->");
					printMedia((Media) mediaList.get(count));
				}
			}
		}
	}

	/**
	 * Method to display the Webkey details.
	 * 
	 * @param webKey
	 *            WebKey object.
	 */
	public static void printWebKey(WebKey webKey) {
		TestLog.info("Displaying WebKey details--->");
		if (webKey != null) {
			TestLog.info("Key: " + webKey.getKey());
			TestLog.info("SourceName: " + webKey.getSourceName());
			TestLog.info("SourceLogo: " + webKey.getSourceLogo());
			TestLog.info("SourceHomePage: " + webKey.getSourceHomePage());
			TestLog.info("Uri: " + webKey.getUri());
		}
	}

	/**
	 * Method to display the WebKeyList details.
	 * 
	 * @param webKeyList
	 *            WebKeyList object.
	 */
	public static void printWebKeyList(MetadataList webKeyList) {
		TestLog.info("Displaying WebKeyList details--->");
		if (webKeyList != null) {
			TestLog.info("ListSize: " + webKeyList.size());
			if (webKeyList.size() > 0) {
				for (int count = 0; count < webKeyList.size(); count++) {
					TestLog.info("WebKey Item[" + count + "]--->");
					printWebKey((WebKey) webKeyList.get(count));
				}
			}
		}
	}

	/**
	 * Method to display the Genre details.
	 * 
	 * @param genre
	 *            Genre object.
	 */
	public static void printGenre(Genre genre) {
		TestLog.info("Displaying Genre details--->");
		if (genre != null) {
			TestLog.info("Category: " + genre.getCategory());
			if (genre.getCategory() != null) {
				TestLog.info("CategoryValue: "
						+ genre.getCategory().getCategory());
				TestLog.info("CategoryMask: "
						+ genre.getCategory().getCategoryMask());
			}
			TestLog.info("GenreName: " + genre.getName());
		}
	}

	/**
	 * Method to display the GenreList details.
	 * 
	 * @param genreList
	 *            GenreList object.
	 */
	public static void printGenreList(MetadataList genreList) {
		TestLog.info("Displaying GenreList details--->");
		if (genreList != null) {
			TestLog.info("ListSize: " + genreList.size());
			if (genreList.size() > 0) {
				for (int count = 0; count < genreList.size(); count++) {
					TestLog.info("Genre Item[" + count + "]--->");
					printGenre((Genre) genreList.get(count));
				}
			}
		}
	}

	/**
	 * Method to display the Credit details.
	 * 
	 * @param credit
	 *            Credit object.
	 */
	public static void printCredits(Credit credit) {
		TestLog.info("Displaying Credit details--->");
		if (credit != null) {
			TestLog.info("CreditType: " + credit.getType());
			TestLog.info("PersonTitle: " + credit.getPersonTitle());
			TestLog.info("PersonGivenName: " + credit.getPersonGivenName());
			TestLog.info("PersonFamilyName: " + credit.getPersonFamilyName());
			TestLog.info("OrganisationName: " + credit.getOrganisationName());
			// Media List.
			try {
				printMediaList(credit.getMediaList());
			} catch (MetadataException e) {
				TestLog.info("Getting the Media List failed.");
			}
		}
	}

	/**
	 * Method to display the CreditList details.
	 * 
	 * @param creditList
	 *            CreditList object.
	 */
	public static void printCreditList(MetadataList creditList) {
		TestLog.info("Displaying CreditList details--->");
		if (creditList != null) {
			TestLog.info("ListSize: " + creditList.size());
			if (creditList.size() > 0) {
				for (int count = 0; count < creditList.size(); count++) {
					TestLog.info("Credit Item[" + count + "]--->");
					printCredits((Credit) creditList.get(count));
				}
			}
		}
	}

	/**
	 * Method to display the ContentDelivery details.
	 * 
	 * @param contentDelivery
	 *            ContentDelivery object.
	 */
	public static void printContentDelivery(ContentDelivery contentDelivery) {
		TestLog.info("Displaying ContentDelivery details--->");
		if (contentDelivery != null) {
			TestLog.info("Instance Locator: " + contentDelivery.getLocator());
			TestLog.info("Uri: " + contentDelivery.getUri());
			TestLog.info("PysicalContentId: "
					+ contentDelivery.getPysicalContentId());
			TestLog.info("KeyFileURL: " + contentDelivery.getKeyFileURL());
			TestLog.info("DeliveryType: " + contentDelivery.getDeliveryType());
		}
	}

	/**
	 * Method to display the ContentDeliveryList details.
	 * 
	 * @param contentDeliveryList
	 *            ContentDeliveryList object.
	 */
	public static void printContentDeliveryList(MetadataList contentDeliveryList) {
		TestLog.info("Displaying ContentDeliveryList details--->");
		if (contentDeliveryList != null) {
			TestLog.info("ListSize: " + contentDeliveryList.size());
			if (contentDeliveryList.size() > 0) {
				for (int count = 0; count < contentDeliveryList.size(); count++) {
					TestLog.info("ContentDelivery Item[" + count + "]--->");
					printContentDelivery((ContentDelivery) contentDeliveryList
							.get(count));
				}
			}
		}
	}

	/**
	 * Method to display the RelatedMaterial details.
	 * 
	 * @param relatedMaterial
	 *            RelatedMaterial object.
	 */
	public static void printRelatedMaterial(RelatedMaterial relatedMaterial) {
		TestLog.info("Displaying RelatedMaterial details--->");
		if (relatedMaterial != null) {
			TestLog.info("Material Classification Type: "
					+ relatedMaterial.getClassificationType());
			TestLog.info("Material Instance Locator: "
					+ relatedMaterial.getLocator());
			TestLog.info("Material ContentType: "
					+ relatedMaterial.getContentType());
		}
	}

	/**
	 * Method to display the RelatedMaterialList details.
	 * 
	 * @param relatedMaterialList
	 *            RelatedMaterialList object.
	 */
	public static void printRelatedMaterialList(MetadataList relatedMaterialList) {
		TestLog.info("Displaying RelatedMaterialList details--->");
		if (relatedMaterialList != null) {
			TestLog.info("ListSize: " + relatedMaterialList.size());
			if (relatedMaterialList.size() > 0) {
				for (int count = 0; count < relatedMaterialList.size(); count++) {
					TestLog.info("RelatedMaterial Item[" + count + "]--->");
					printRelatedMaterial((RelatedMaterial) relatedMaterialList
							.get(count));
				}
			}
		}
	}

	/**
	 * Method to display the AudioLang details.
	 * 
	 * @param audioLang
	 *            AudioLang object.
	 */
	public static void printAudioLang(AudioLang audioLang) {
		TestLog.info("Displaying AudioLang details--->");
		if (audioLang != null) {
			TestLog.info("Audio Language: " + audioLang.getAudioLang());
		}
	}

	/**
	 * Method to display the AudioLangList details.
	 * 
	 * @param audioLangList
	 *            AudioLangList object.
	 */
	public static void printAudioLangList(MetadataList audioLangList) {
		TestLog.info("Displaying AudioLangList details--->");
		if (audioLangList != null) {
			TestLog.info("ListSize: " + audioLangList.size());
			if (audioLangList.size() > 0) {
				for (int count = 0; count < audioLangList.size(); count++) {
					TestLog.info("AudioLang Item[" + count + "]--->");
					printAudioLang((AudioLang) audioLangList.get(count));
				}
			}
		}
	}

	/**
	 * Method to display the AwardInfo details.
	 * 
	 * @param awardInfo
	 *            AwardInfo object.
	 */
	public static void printAwardInfo(AwardInfo awardInfo) {
		TestLog.info("Displaying AwardInfo details--->");
		if (awardInfo != null) {
			TestLog.info("Award Info: " + awardInfo.getAwardInfo());
		}
	}

	/**
	 * Method to display the AwardInfoList details.
	 * 
	 * @param awardInfoList
	 *            AwardInfoList object.
	 */
	public static void printAwardInfoList(MetadataList awardInfoList) {
		TestLog.info("Displaying AwardInfoList details--->");
		if (awardInfoList != null) {
			TestLog.info("ListSize: " + awardInfoList.size());
			if (awardInfoList.size() > 0) {
				for (int count = 0; count < awardInfoList.size(); count++) {
					TestLog.info("AudioLang Item[" + count + "]--->");
					printAwardInfo((AwardInfo) awardInfoList.get(count));
				}
			}
		}
	}

	/**
	 * Method to display the CriticsReview details.
	 * 
	 * @param criticsReview
	 *            CriticsReview object.
	 */
	public static void printCriticsReview(CriticsReview criticsReview) {
		TestLog.info("Displaying CriticsReview details--->");
		if (criticsReview != null) {
			TestLog.info("Critics Review: " + criticsReview.getCriticsReview());
		}
	}

	/**
	 * Method to display the CriticsReviewList details.
	 * 
	 * @param criticsReviewList
	 *            CriticsReviewList object.
	 */
	public static void printCriticsReviewList(MetadataList criticsReviewList) {
		TestLog.info("Displaying CriticsReviewList details--->");
		if (criticsReviewList != null) {
			TestLog.info("ListSize: " + criticsReviewList.size());
			if (criticsReviewList.size() > 0) {
				for (int count = 0; count < criticsReviewList.size(); count++) {
					TestLog.info("CriticsReview Item[" + count + "]--->");
					printCriticsReview((CriticsReview) criticsReviewList
							.get(count));
				}
			}
		}
	}

	/**
	 * Method to display the Keyword details.
	 * 
	 * @param keyword
	 *            Keyword object.
	 */
	public static void printKeyword(Keyword keyword) {
		TestLog.info("Displaying Keyword details--->");
		if (keyword != null) {
			TestLog.info("Key word: " + keyword.getKeyword());
		}
	}

	/**
	 * Method to display the KeywordList details.
	 * 
	 * @param keywordList
	 *            KeywordList object.
	 */
	public static void printKeywordList(MetadataList keywordList) {
		TestLog.info("Displaying KeywordList details--->");
		if (keywordList != null) {
			TestLog.info("ListSize: " + keywordList.size());
			if (keywordList.size() > 0) {
				for (int count = 0; count < keywordList.size(); count++) {
					TestLog.info("Keyword Item[" + count + "]--->");
					printKeyword((Keyword) keywordList.get(count));
				}
			}
		}
	}

	/**
	 * Method to display the SubtitleLang details.
	 * 
	 * @param subtitleLang
	 *            SubtitleLang object.
	 */
	public static void printSubtitleLang(SubtitleLang subtitleLang) {
		TestLog.info("Displaying SubtitleLang details--->");
		if (subtitleLang != null) {
			TestLog.info("Sub title language: "
					+ subtitleLang.getSubtitleLang());
		}
	}

	/**
	 * Method to display the SubtitleLangList details.
	 * 
	 * @param subtitleLangList
	 *            SubtitleLangList object.
	 */

	public static void printSubtitleLangList(MetadataList subtitleLangList) {
		TestLog.info("Displaying SubtitleLangList details--->");
		if (subtitleLangList != null) {
			TestLog.info("ListSize: " + subtitleLangList.size());
			if (subtitleLangList.size() > 0) {
				for (int count = 0; count < subtitleLangList.size(); count++) {
					TestLog.info("SubtitleLangList Item[" + count + "]--->");
					printSubtitleLang((SubtitleLang) subtitleLangList
							.get(count));
				}
			}
		}
	}

	/**
	 * Method to display the Classification details.
	 * 
	 * @param classification
	 *            Classification object.
	 */
	public static void printClassification(Classification classification) {
		TestLog.info("Displaying Classification details--->");
		if (classification != null) {
			TestLog.info("Classification Key: "
					+ classification.getClassificationKey());
			TestLog.info("Name: " + classification.getName());
			TestLog.info("Parental Rating: "
					+ classification.getParentalRating());
			TestLog.info("Short Name: " + classification.getShortName());
			TestLog.info("Recommendation Attributes: "
					+ classification.getRecommendationAttributes());
			TestLog.info("Type: " + classification.getType());
			TestLog.info("Is Adult: " + classification.isAdult());
			TestLog.info("Is Default: " + classification.isDefault());
			TestLog.info("Is Hidden: " + classification.isHidden());
			// Media list
			try {
				printMediaList(classification.getMediaList());
			} catch (MetadataException e) {
				TestLog.info("Getting the Media List failed.");
			}
		}
	}

	/**
	 * Method to display the BaseOffer details.
	 * 
	 * @param baseOffer
	 *            BaseOffer object.
	 */
	public static void printBaseOffer(BaseOffer baseOffer) {
		TestLog.info("Displaying BaseOffer details--->");
		if (baseOffer != null) {
			TestLog.info("Offer ID: " + baseOffer.getOfferId());
			TestLog.info("Start Date Time: " + baseOffer.getStartDateTime());
			TestLog.info("Expiry Date Time: " + baseOffer.getExpiryDateTime());
			TestLog.info("Planner Retension: "
					+ baseOffer.getPlannerRetention());
			TestLog.info("Description: " + baseOffer.getDescription());
		}
	}

	/**
	 * Method to display the FECM details.
	 * 
	 * @param fecm
	 *            FECM object.
	 */
	public static void printFECM(FECM fecm) {
		TestLog.info("Displaying FECM details--->");
		if (fecm != null) {
			byte[] payload = fecm.getPayload();
			TestLog.info("Pay Load: " + fecm.getPayload());
			TestLog.info("Pay Load Length: " + payload.length);

			for (int i = 0; i < payload.length; i++) {
				TestLog.info("Payload byte[" + i + "]: " + payload[i]);
			}

			String payloadStr = new String(payload);
			TestLog.info("FECM Payload(in String): " + payloadStr);
		}
	}

	/**
	 * Method to display the Indivisual String properties.
	 * 
	 * @param propertyName
	 *            Name of the property.
	 * @param propertyValue
	 *            Property value.
	 */
	public static void printStringProperty(String propertyName,
			String propertyValue) {
		TestLog.info("Displaying " + propertyName + " details--->");
		if (propertyValue != null) {
			TestLog.info("Value: " + propertyValue);
		}
	}

	/**
	 * Method to display the Indivisual Integer properties.
	 * 
	 * @param propertyName
	 *            Name of the property.
	 * @param propertyValue
	 *            Property value.
	 */
	public static void printIntegerProperty(String propertyName,
			Integer propertyValue) {
		TestLog.info("Displaying " + propertyName + " details--->");
		if (propertyValue != null) {
			TestLog.info("Value: " + propertyValue.intValue());
		}
	}

	/**
	 * Method to display the Indivisual Long properties.
	 * 
	 * @param propertyName
	 *            Name of the property.
	 * @param propertyValue
	 *            Property value.
	 */
	public static void printLongProperty(String propertyName, Long propertyValue) {
		TestLog.info("Displaying " + propertyName + " details--->");
		if (propertyValue != null) {
			TestLog.info("Value: " + propertyValue.longValue());
		}
	}

	/**
	 * Method to display the Indivisual Boolean properties.
	 * 
	 * @param propertyName
	 *            Name of the property.
	 * @param propertyValue
	 *            Property value.
	 */
	public static void printBoolProperty(String propertyName,
			Boolean propertyValue) {
		TestLog.info("Displaying " + propertyName + " details--->");
		if (propertyValue != null) {
			TestLog.info("Value: " + propertyValue.booleanValue());
		}
	}

	/**
	 * Method to display the Property Hashtable.
	 * 
	 * @param propTable
	 *            Hashtable of property.
	 */
	public static void printPropertyTable(Hashtable propTable) {
		TestLog.info("Displaying Property table details--->");
		if (propTable != null) {
			Enumeration propKeys = propTable.keys();

			while (propKeys.hasMoreElements()) {
				Integer key = (Integer) propKeys.nextElement();

				switch (key.intValue()) {
				case MetadataPropertyType.PROPERTY_BASE_CONTENT:
					printBaseContent((BaseContent) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_SYNOPSIS:
					printStringProperty("Synopsis",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_SHORT_SYNOPSIS:
					printStringProperty("ShortSynopsis",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_LONG_SYNOPSIS:
					printStringProperty("LongSynopsis",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_MARKETING_MESSAGE:
					printStringProperty("MarketingMessage",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_BROADCASTER:
					printStringProperty("Broadcaster",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_SUBTITLE_LANGUAGE_LIST:
					printSubtitleLangList((MetadataList) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_KEYWORD_LIST:
					printKeywordList((MetadataList) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_AWARD_INFO_LIST:
					printAwardInfoList((MetadataList) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_CRITICS_REVIEW_LIST:
					printCriticsReviewList((MetadataList) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_COPY_PROTECTION:
					printIntegerProperty("CopyProtection",
							(Integer) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_HDCP:
					printBoolProperty("HDCP", (Boolean) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_MACROVISION:
					printBoolProperty("MacroVision",
							(Boolean) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_AUDIO_LANG_LIST:
					printAudioLangList((MetadataList) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_CONTENT_DRM_FLAGS:
					printContentDRMFlags((ContentDRMDetails) (propTable
							.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_AUDIO_DESCRIPTION:
					printBoolProperty("AudioDescription",
							(Boolean) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_SCORE:
					printLongProperty("Score", (Long) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_LOCATOR:
					printStringProperty("Locator",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_CONTENT_ID_EXPIRY:
					printLongProperty("ContentIdExpiry",
							(Long) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_SERIES_ID_EXPIRY:
					printLongProperty("SeriesIdExpiry",
							(Long) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_MIX_SOURCE:
					printBoolProperty("MixSource",
							(Boolean) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_MIX_CONTENT_ID:
					printBoolProperty("MixContentId",
							(Boolean) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_CREDIT_LIST:
					printCreditList((MetadataList) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_WEBKEY_LIST:
					printWebKeyList((MetadataList) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_MEDIA_LIST:
					printMediaList((MetadataList) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_COLLAPSING_LOCATOR:
					printStringProperty("CollapsingLocator",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_GENRE_LIST:
					printGenreList((MetadataList) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_RELATED_MATERIAL_LIST:
					printRelatedMaterialList((MetadataList) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_ORDER_NUM:
					printLongProperty("OrderNum", (Long) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_SUBTITLE_HOH:
					printBoolProperty("SubtitleHOH",
							(Boolean) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_CONTENT_USAGE:
					printIntegerProperty("Usage",
							(Integer) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_CONTENT_URI:
					printStringProperty("ContentURI",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_EXTENDED_DESCRIPTION_LIST:
					printExtendedDescriptionList((MetadataList) (propTable
							.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_CONTENT_INSTANCE_DELIVERY:
					printContentDelivery((ContentDelivery) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_OBJECT_ID:
					printStringProperty("ObjectID",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_PDL_ASSET_ID:
					printStringProperty("PDLAssetId",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_PDL_CATALOGUE_ID:
					printStringProperty("PDLCatalogueId",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_PDL_GROUP_ID:
					printStringProperty("PDLGroupId",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_PROGRAMME_ID:
					printStringProperty("ProgrammeId",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_CHANNEL_NUMBER:
					printIntegerProperty("ChannelNumber",
							(Integer) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_CHANNEL_NAME:
					printStringProperty("ChannelName",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_RECORDED_START_DATE_TIME:
					printLongProperty("RecordedStartDateTime",
							(Long) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_CONTENT_STATUS:
					printIntegerProperty("ContentStatus",
							(Integer) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_BOOKING_TYPE:
					printIntegerProperty("BookingType",
							(Integer) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_RECORD_STATUS:
					printIntegerProperty("RecordStatus",
							(Integer) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_BOOKING_TIME:
					printLongProperty("BookingTime",
							(Long) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_RECORDED_SIZE:
					printLongProperty("RecordedSize",
							(Long) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_LAST_PLAYBACK_POSITION:
					printLongProperty("LastPlaybackPosition",
							(Long) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_RECORDED_DURATION:
					printLongProperty("RecordedDuration",
							(Long) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_RECORD_ERROR_CODE:
					printIntegerProperty("RecordErrorCode",
							(Integer) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_REMIND_STATUS:
					printIntegerProperty("RemindStatus",
							(Integer) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_DISK_QUOTA_NAME:
					printStringProperty("DiskQuotaName",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_RESTRICTED_FLAG:
					printBoolProperty("RestrictedFlag",
							(Boolean) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_PLAYING_FLAG:
					printBoolProperty("PlayingFlag",
							(Boolean) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_KEEP_FLAG:
					printBoolProperty("KeepFlag",
							(Boolean) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_LOCKED_FLAG:
					printBoolProperty("LockedFlag",
							(Boolean) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_VIEWED_FLAG:
					printBoolProperty("ViewedFlag",
							(Boolean) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_DOWNLOAD_STATUS:
					printIntegerProperty("DownloadStatus",
							(Integer) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_PLAYBACK_AVAILABLE_STATUS:
					printBoolProperty("PlaybackAvailableStatus",
							(Boolean) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_DOWNLOAD_ERROR_CODE:
					printIntegerProperty("DownloadErrorCode",
							(Integer) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_PURCHASE_PACKETS:
					printFECM((FECM) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_ESTIMATED_DISK_SIZE:
					printLongProperty("EstimatedDiskSize",
							(Long) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_IS_FULLY_VIEWED:
					printBoolProperty("IsFullyViewed",
							(Boolean) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_MANUAL_RECORD_FREQUENCY:
					printIntegerProperty("ManualRecordFreq",
							(Integer) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_OPPV_EVENT_IDENTIFIER:
					printStringProperty("OPPVIdentifier",
							(String) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_SERVICE_TYPE:
					printIntegerProperty("ServiceType",
							(Integer) (propTable.get(key)));
					break;
				case MetadataPropertyType.PROPERTY_CONTENT_TYPE:
					printIntegerProperty("IPEventContentType",
							(Integer) (propTable.get(key)));
					break;
				default:
					TestLog.info("Unhandled Property Type: " + key.intValue());
					break;
				}
			}
		}
	}
}
