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
 * 	File Name  				: MrdvrMDMSuite.java             
 * 	Author  				: SunilH                 
 *   
 *****************************************************************************
 */
package com.nds.droid.app.testcases.MrdvrPlayBack;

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
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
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
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;


/**
 * @author SunilH
 * 
 */
public class MrdvrPlayBackSuite extends Suite implements	BrowseResponseListener, DLNADeviceUpdateListener, GlobalSearchListener {

	
	
	
	
	
	private DLNAManager dlnaManger;
	private DLNADeviceHandler dlnaDeviceHandler;

	
	private boolean deviceGot;
	private SortCriteria sortCriteria;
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
	
	/**
	 * To hold  first event locator from GSA result.
	 * */
	public static XTVEventLocator xtvFirstEventLocator;

	/**
	 * To hold  seconf event locator from GSA result.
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
		TestLog.info(" MrdvrPlayBackSuite :init() started() ");
		dlnaManger = DLNAManager.getInstance();

		dlnaDeviceHandler = dlnaManger
				.getDLNADeviceHandler(DLNADeviceHandler.DISCOVERY_DEVICE_TYPE_DMS);

		dlnaDeviceHandler
				.setDeviceDiscoveryFilter(DLNADeviceHandler.DISCOVERY_DEVICE_FILTER_MRDVR);

		try {
			dlnaDeviceHandler.addDeviceUpdateListener(this);
			dlnaDeviceHandler.startDeviceDiscovery();
			TestLog.info(" MrdvrPlayBackSuite :discovery stated");
			stall(2 * 60 * 1000);
		} catch (DLNAException e) {
			TestLog.info(" MrdvrPlayBackSuite :DLNAException while starting device discovery "
					+ e.getExceptionId());
		}
		
		TestLog.info(" MrdvrPlayBackSuite :init() ends ");

	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.Suite#unInit()
	 */
	public void unInit() {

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

		if (browseResponseEvent.getRequestStatus() == BrowseResponseListener.BROWSE_REQUEST_SUCCEEDED) {
			TestLog.info("request status :"
					+ browseResponseEvent.getRequestStatus());

			try {
				hndObjList = browseResponseEvent.getHNDObjectList();
				if (hndObjList.size() > 0) {
					TestLog.info("size of object list :" + hndObjList.size());
					for (int i = 0; i < hndObjList.size(); i++) {
						HNDObject hndObject = (HNDObject) hndObjList.get(i);
						TestLog.info("Title of container "+hndObject.getTitle());
						if (hndObject.getTitle() == "PVR") {
							// udn = hndObject.getDeviceUDN();
							objectId = hndObject.getLocator().getHNDObjectId();
							controlURL = deviceUdn + "##" + objectId;
							gotControlUrl = true;
							TestLog.info("Controll URL FORM SUITE " + controlURL);
							System.out.println("Controll URL FORM SUITE " + controlURL);
							if (gotControlUrl) {
								
								 gsManager=GlobalSearchManager.getInstance();
								 gsFilter=GlobalSearchFilter.getGlobalSearchFilter();
								
								 ExtendedSearchParam extendedSearchParam = ExtendedSearchParam.getExtendedSearchParam(); 
								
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
								
								/*DVRFilter dvrFilter[]=DVRFilter.getInstance();
								DVRFilter drvFilterOne = dvrFilters[0];
								drvFilterOne.setEventStatus(ContentFilterConstants.EVENT_STATUS_FAILED_DOWNLOAD_MASK); 
								gsFilter.setDVRFilters(dvrFilters);
								*/
								com.nds.epg.globalsearch.SortCriteria sortCriteria = new com.nds.epg.globalsearch.SortCriteria();
								sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
								sortCriteria.setType(SortCriteria.SORT_ORDER_ASCENDING);

								gsProvider = gsManager.getGlobalSearchProvider(gsFilter,
										sortCriteria, this);
								try {
									gsProvider.startSearch();
									stall(2*60*1000);
								  TestLog.info("search start ");	
								} catch (GlobalSearchException e) {
									TestLog.info("GlobalSearchException while starting search "+e.getMessageId());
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
				.info(" Test suite :MrdvrPlayBackSuite: deviceUpdateReceived and status:"
						+ deviceUpdateEvent.getId());
		if (deviceUpdateEvent.getId() == DLNADeviceUpdateEvent.COMPATIBLE_DEVICE_ADDED) {
			TestLog
					.info("Test suite :MrdvrPlayBackSuite: got notification as COMPATIBLE_DEVICE_ADDED:");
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
				TestLog.info(" DEVICE UDN After Discovery sucess  " + dlnaDevice.getUDN());
				deviceGot = true;
					try {
					/*	TestLog.info("settting sort type as SORT_TYPE_TITLE");
						sortCriteria.setSortType(SortCriteria.SORT_TYPE_TITLE);
						TestLog.info("settting sort order as SORT_ORDER_ASCENDING");
						sortCriteria
								.setSortOrder(SortCriteria.SORT_ORDER_ASCENDING);*/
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
							
							TestLog.info("registering browseRequest listner:");
							dlnaDeviceBrowser.browseRequest(
									browseRequestParameters, this);
							
							TestLog.info("wait for 4*60*1000 milisecond seconds");
							stall(3*60*1000);
						} 
					} catch (DLNAException e) {
						TestLog.info("got DLNAException: "+e.getExceptionId());
					} catch (IllegalArgumentException e) {
						TestLog.info("got IllegalArgumentException:");
					}
				}
			}

		TestLog.info("Device got status "+deviceGot);
		
			/**
			 * TODO: need to check how to validate devices are MRDVR ?.
			 * 
			 **/

		}

	

	/* (non-Javadoc)
	 * @see com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchClose(com.nds.epg.globalsearch.GlobalSearchProvider, int)
	 */
	
	public void onGlobalSearchClose(GlobalSearchProvider globalSearchProvider,
			int status) {
		// TODO Auto-generated method stub
		
	}

	/* (non-Javadoc)
	 * @see com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchError(com.nds.epg.globalsearch.GlobalSearchProvider, int)
	 */
	
	public void onGlobalSearchError(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(" MrdvrPlayBackSuite :onGlobalSearchError Notification : status is "+status);
		
	}

	/* (non-Javadoc)
	 * @see com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchExpand(com.nds.epg.globalsearch.GlobalSearchProvider, int)
	 */
	
	public void onGlobalSearchExpand(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(" MrdvrPlayBackSuite :onGlobalSearchExpand Notification : status is "+status);
		
	}

	/* (non-Javadoc)
	 * @see com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchRetrieval(com.nds.epg.globalsearch.GlobalSearchProvider, int)
	 */
	
	public void onGlobalSearchRetrieval(
			GlobalSearchProvider globalSearchProvider, int status) {

		TestLog.info(" MrdvrPlayBackSuite :onGlobalSearchRetrieval Notification : status is "+status);
		try {
			gsResultList = globalSearchProvider.getSearchResultList();
		} catch (GlobalSearchException e) {
			TestLog.info("GlobalSearchException : while getting results: "
					+ e.getMessageId());
			stall(0);
		}
		
		if (gsResultList != null && gsResultList.size()>0) {
			TestLog.info("Global search Result Got "+gsResultList.size());	
			for(int index =0; index<gsResultList.size(); index++){
			gsResult = (SearchResultItem) gsResultList.elementAt(index);
			TestLog.info("Is Collapsed: " + gsResult.isCollapsed());
			TestLog.info("Result Attributes: " + gsResult.getAttributes());
			TestLog.info("Relevency Score: " + gsResult.getRelevancyScore());
			TestLog.info("Content: " + gsResult.getContent());
			
			/**
			 * TODO:
			 * get Contian id from result 
			 * */
			
			}			
		
		   if(gsResultList != null && gsResultList.size() >0)
		   {
			   SearchResultItem gsOne= (SearchResultItem)gsResultList.elementAt(0);
			   
			            Content content= gsOne.getContent();
			            
			            
			            if(content.getSource() == ContentSourceType.TYPE_RECORDED)
			            {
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
			            	
			            	xtvFirstEventLocator=((XTVEventLocator)xtvEvent.getEventLocator());
			            
			            	TestLog.info("XTV Locator from suite lower case "+xtvFirstEventLocator);
			            	stall(0);
			            }
			            
			       if(gsResultList != null && gsResultList.size() >1){            
			       SearchResultItem gsTwo= (SearchResultItem)gsResultList.elementAt(1);
						Content contentTwo= gsTwo.getContent();
			            if(contentTwo.getSource() == ContentSourceType.TYPE_RECORDED)
			            {
			            	XTVEvent xtvEvent = (XTVEvent) contentTwo;  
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
			            	
			            	xtvSecondEventLocator=((XTVEventLocator)xtvEvent.getEventLocator());
			            
			            	TestLog.info("XTV Locator from suite lower case "+xtvFirstEventLocator);
			            	stall(0);
			            }         
			       }else{
			    	 	TestLog.info("result are only 1");
			       }
		   }
		
		}
		
	}

	/* (non-Javadoc)
	 * @see com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchStart(com.nds.epg.globalsearch.GlobalSearchProvider, int)
	 */
	
	public void onGlobalSearchStart(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(" MrdvrPlayBackSuite :onGlobalSearchStart Notification : status is "+status);
		
		if (((status == SearchStatus.IN_PROGRESS) || (status == SearchStatus.COMPLETED))
				&& (retrieveInitiated == false)) {
			try {
				retrievalConfig = new RetrievalConfig();
				retrievalConfig.setDirection(RetrievalDirection.FIRST_PAGE);
				globalSearchProvider.retrievePage(retrievalConfig);
				retrieveInitiated = true;
			} catch (GlobalSearchException e) {
				TestLog.info("GlobalSearchException : while retrive page   "
						+ e.getMessageId());
			}

			if (retrieveInitiated == true)
				stall(2*60*1000);
			else
				stall(0);
		}
		
		
	}

	/* (non-Javadoc)
	 * @see com.nds.epg.globalsearch.GlobalSearchListener#onGlobalSearchStop(com.nds.epg.globalsearch.GlobalSearchProvider, int)
	 */
	
	public void onGlobalSearchStop(GlobalSearchProvider globalSearchProvider,
			int status) {
		TestLog.info(" MrdvrPlayBackSuite :onGlobalSearchStop Notification : status is "+status);
		
	}
}
