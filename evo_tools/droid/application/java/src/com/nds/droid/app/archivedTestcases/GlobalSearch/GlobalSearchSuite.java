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
 *  Project Name            :  NDS  EPG Engine DROID
 *  Task/Module Name   		:  GlobalSearch
 *  File Name               :  GlobalSearchSuite.java
 *  Author                  :  Sunil H
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.GlobalSearch;

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;

import com.nds.epg.globalsearch.CollapsedInfo;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalConfig;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SourceType;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.GroupContent;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.system.PVRControl;
import com.nds.epg.system.PVRException;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.DiskEvent;
import com.nds.epg.xtvsi.IPEvent;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.RecordReasonCode;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;
import com.nds.epg.xtvsi.rcm.ConflictException;

/**
 * Common functionalities/variables used in the package GSA
 * 
 */
public class GlobalSearchSuite extends Suite implements TimerListener,
		RecordListener {

	/*
	 * Wait period for search test cases to perform certain operations.
	 */
	public static final int SEARCH_STALL_TIME = 1 * 60 * 1000;

	/*
	 * DURATION offset for the end time operation.
	 */
	public static final int END_TIME_DURATION = 86400;

	/*
	 * Search String for source type Broad cast
	 */

	public static String SEARCH_STRING_FOR_BROADCAST;

	/*
	 * Global Search Max Results
	 */

	public static final int GS_MAX_RESULTS = 1000;

	/*
	 * Global Search Time Limit
	 */
	public static final int GS_TIME_LIMIT = 1 * 60 * 1000;

	/*
	 * Duration for Global Search Page retrieve
	 */

	public static final int GS_PAGE_RETRIEVE_STALL = 50000;

	/*
	 * DURATION to wait for record
	 */
	public static final int RECORD_WAITING_DURATION = 200000;

	/*
	 * DURATION to wait to Complete record
	 */
	public static final int WAIT_COMPLETE_DURATION = 120000;

	/*
	 * DURATION of record time
	 */
	private static final int RECORD_TIME = 60000;
	/*
	 * Filter duration
	 */
	private static final int FILTER_DURATION = 6 * 60 * 60;

	/*
	 * The guard time in milliSeconds
	 */
	public static final int GUARD_DURATION = 300 * 1000;

	/*
	 * to clear timer
	 */

	public static final int CLEAR_TIMER = 0;

	/*
	 * The retrieval page size
	 */
	public static final int PAGE_SIZE = 5;

	TimerManager timerManager = TimerManager.getInstace();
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
	private boolean initialisedRecording;
	private XTVEventFilter xEventFilter;
	private XTVEventList xtvEventList;
	private XTVEvent xtvEvent;
	private PVRControl pvrControl;

	private XTVManager xtvMgr;

	private DiskEvent firstEvent;

	

	private DiskEvent secondEvent;

	private String searchStringFirst;

	private String searchStringTwo;

	private String description;

	public static String GS_FIRST_SEARCH_STRING;

	public static String GS_FIRST_SEARCH_STRING_RECORDED;

	public static int catalogueId;

	public static int classificationId;

	public static String regionId;

	public static int source;

	public static String GS_LONG_DESCRIPTION_OF_EVENT;

	public static String GS_SECOND_SEARCH_STRING_RECORDED;

	/**
	 * 1) check for recorded events are available on HDD . 2) if not recored an
	 * two events and wait for record complete notification. 3) if recored fails
	 * read search string from Suite.XML
	 **/
	public void init(TestCaseParam param) {
		// Waiting for initializing the PVR
		stall(30000);
		enablePVR();
		init2(param);
	}

	// Enable the PVR Mode
	private void enablePVR()
	{
		try {
			SystemManager.getInstance().enablePVRMode();
		} catch (PVRException e) {
		
			e.printStackTrace();
		}
		
		waitDroid();
	}

	// Waiting for BDL events to download as crs time is 30 min, need to wait more than 30 min.
	private void waitDroid(){
		stall(60000 *35); //35 min
	}
	
	private void init2(TestCaseParam param){
		
		
		TestLog.info("Inside init");

		catalogueId = ParameterExtractor.getIntParamValue(param, "catalogueId");
		classificationId = ParameterExtractor.getIntParamValue(param,
				"classificationId");
		regionId = ParameterExtractor.getStringParamValue(param, "regionId");

		String searchStringForBroadCast = ParameterExtractor
				.getStringParamValue(param, "searchStringForBroadCast");

		SEARCH_STRING_FOR_BROADCAST = searchStringForBroadCast;
		source = SourceType.VOD;

		searchStringFirst = ParameterExtractor.getStringParamValue(param,
				"searchStringFirst");
		searchStringTwo = ParameterExtractor.getStringParamValue(param,
				"searchStringTwo");

		description = ParameterExtractor.getStringParamValue(param,
				"description");

		xEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
		xtvMgr = XTVManager.getInstance();
		xEventFilter.setXTVFilterType(XTVFilterType.RECORDED_ON_DISK);
		try {
			xtvEventList = (XTVEventList) xtvMgr.getXTVEventList(xEventFilter,
					XTVSortType.EVENT_START_TIME);
			TestLog.info("xtvEventList size-->" + xtvEventList.size());

		} catch (InvalidParameterException e2) {
			TestLog
					.info("InvalidParameterException while getting planner list "
							+ e2.getMessageId());
		} catch (BookingException e2) {
			TestLog.info("BookingException while getting planner list "
					+ e2.getMessageId());

		}

		if ((xtvEventList != null) && (xtvEventList.size() <= 0)) {
			TestLog.info("Recorded event list size is less than zero");
			try {
				pvrControl = SystemManager.getInstance().getXTVControl();
				pvrControl.setRecordGuardTime(GlobalSearchSuite.GUARD_DURATION,
						1);
				SystemManager.getInstance().setXTVControl(pvrControl);

				TestLog.info("Stall for 5 mins");
				stall(RECORD_WAITING_DURATION);

				timerManager.registerTimerListener(this);
				TestLog.info("TimerManager : Wait for 3 mins");
				timerManager.setWaitTime(WAIT_COMPLETE_DURATION);
			} catch (PersistentStoreException e1) {
				TestLog
						.info("PersistentStoreException while setting XTVControl: "
								+ e1.getExceptionID());
				/*
				 * Record initiation failed, hence read the search string from
				 * Suite.xml file.
				 */
				GS_FIRST_SEARCH_STRING = searchStringFirst;
				GS_SECOND_SEARCH_STRING_RECORDED = searchStringTwo;
				GS_LONG_DESCRIPTION_OF_EVENT = description;
			} catch (InvalidParameterException e) {
				TestLog
						.info(" InvalidParameterException while setting XTVControl: "
								+ e.getMessageId());
				/*
				 * Record initiation failed, hence read the search string from
				 * Suite.xml file.
				 */
				GS_FIRST_SEARCH_STRING = searchStringFirst;
				GS_SECOND_SEARCH_STRING_RECORDED = searchStringTwo;
				GS_LONG_DESCRIPTION_OF_EVENT = description;
			}
		} else {
			getSearchString();
		}
	}

	private void getSearchString() {
		firstEvent = (DiskEvent) (XTVEvent) xtvEventList.elementAt(0);
		GS_FIRST_SEARCH_STRING_RECORDED = firstEvent.getName();
		TestLog.info(" First event name from hard disk "
				+ GS_FIRST_SEARCH_STRING_RECORDED);
		GS_LONG_DESCRIPTION_OF_EVENT = firstEvent.getEventLongDescription();
		if (xtvEventList.size() > 1) {
			secondEvent = (DiskEvent) (XTVEvent) xtvEventList.elementAt(0);
			GS_SECOND_SEARCH_STRING_RECORDED = secondEvent.getName();
			TestLog.info("Second event name from hard disk "
					+ GS_SECOND_SEARCH_STRING_RECORDED);
		}
	}

	public void waitTimeComplete() {

		TestLog.info("Inside waitComplete()");

		if (!initialisedRecording) {
			initialisedRecording = true;
			TestLog.info("Initialise recording");
			firstRecordHelper = new RecordHelper();
			secondRecordHelper = new RecordHelper();

			try {
				firstRecordHelper.deleteAllRecords();
				TestLog.info("Deleted all recordings");

				serviceSelector = new ServiceSelector();

				serviceList = serviceSelector
						.createServiceList(DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK);

				TestLog.info("serviceList size is : " + serviceList.size());

				firstRecordHelper.registerRecordListener(this, null);
				TestLog.info("registerRecordListener for first record event");
				eventFilter = (DVBEventFilter) DVBEventFilter
						.getDVBEventFilter();

				eventFilter
						.setEventFilterStartTime(EPGTime.getUTCCurrentTime());

				eventFilter
						.setEventFilterDuration(GlobalSearchSuite.FILTER_DURATION);
				if (serviceList.size() > 0) {

					/* Getting the service reference at the 1st index. */
					firstService = (DVBService) serviceList.elementAt(0);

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
				TestLog
						.info("FeatureNotSupportedException : "
								+ e.getMessage());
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
		}

		if (gotRecordStartNotification) {
			xEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
			xEventFilter.setXTVFilterType(XTVFilterType.RECORDED_ON_DISK);

			try {
				xtvEventList = (XTVEventList) XTVManager.getInstance()
						.getXTVEventList(xEventFilter,
								XTVSortType.EVENT_START_TIME);
			} catch (InvalidParameterException e) {
				TestLog.info("InvalidParameterException : " + e.getMessage());
			} catch (BookingException e) {
				TestLog.info("BookingException : " + e.getMessage());
			}

			TestLog.info("xtvEventList size : " + xtvEventList.size());

			if (xtvEventList.size() > 0) {
				getSearchString();
			}

			for (int i = 0; i < xtvEventList.size(); i++) {
				xtvEvent = (XTVEvent) xtvEventList.elementAt(i);
				int duration = xtvEvent.getEventDuration();
				TestLog.info("duration : " + duration);

				try {
					XTVManager.getInstance().cancelXTVEvent(
							xtvEvent.getEventLocator(),
							CancelOption.USER_RECORD_SUSPEND);

					TestLog
							.info("XTVManager.getInstance().cancelXTVEvent(xtvEvent.getEventLocator().CancelOption.USER_RECORD_SUSPEND)");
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

			timerManager.deRegisterTimerListener(this);

			TestLog.info(" IF ENDS  ");
		}
	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		TestLog.info("Got recordNotification  : Event ID : "
				+ ((XTVEventLocator) eventLocator).getXTVEventId()
				+ ": type : " + type + "reason : " + reason);

		if (!gotRecordStartNotification
				&& type == RecordNotificationType.RECORD_STARTED) {
			TestLog.info("TimerManager : Wait for 1 min");
			timerManager.setWaitTime(RECORD_TIME);
			gotRecordStartNotification = true;
		}

	}

	public void unInit() {
		TestLog.info("Inside uninit");

		timerManager = null;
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

	}

	/**
	 * Method to display the test results for the global search result items.
	 * 
	 * @param gsResult
	 *            Global Search result Item
	 */
	public static void printGlobalSearchResult(SearchResultItem gsResult) {
		DVBEventLocator evtLoc = null;
		DVBServiceLocator svcLoc = null;
		XTVEventLocator xtvLoc = null;

		TestLog.info("");
		if (gsResult != null) {
			TestLog.info("Is Collapsed: " + gsResult.isCollapsed());
			TestLog.info("Result Attributes: " + gsResult.getAttributes());
			TestLog.info("Relevency Score: " + gsResult.getRelevancyScore());
			TestLog.info("Content: " + gsResult.getContent());

			Content content = gsResult.getContent();
			if ((content != null) && (gsResult.isCollapsed() != true)) {
				TestLog.info("Content Source: " + content.getSource());

				switch (content.getSource()) {
				case ContentSourceType.TYPE_BROADCAST:
					DVBEvent dvbEvent = (DVBEvent) content;
					
					TestLog.info("Name: " + dvbEvent.getEventName());
					TestLog.info("Rating: " + dvbEvent.getEventRating());
					TestLog.info("Content: " + dvbEvent.getEventContent());
					TestLog.info("Duration: " + dvbEvent.getEventDuration());
					TestLog.info("Start Time: " + dvbEvent.getEventStartTime());
					TestLog
							.info("Thumbnail URL: "
									+ dvbEvent.getThumbnailURL());
					TestLog.info("Star Rating: " + dvbEvent.getStarRating());
					TestLog.info("Year Of Release: "
							+ dvbEvent.getYearOfRelease());

					evtLoc = (DVBEventLocator) dvbEvent.getEventLocator();
					try {
						if (evtLoc != null) {
							svcLoc = (DVBServiceLocator) evtLoc
									.getServiceLocator();
							TestLog
									.info("Svc Id: " + svcLoc.getServiceId()
											+ " TSID: "
											+ svcLoc.getTransportStreamId()
											+ " ONID: "
											+ svcLoc.getOriginalNetworkId());

						} else {
							TestLog.info("NULL dvbLocator");
						}
					} catch (InvalidLocatorException e) {
						TestLog
								.info("InvalidLocatorException is thrown while retrieving the svcLoc");

					}
					break;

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
					xtvLoc = (XTVEventLocator) xtvEvent.getEventLocator();
					if (xtvLoc != null) {
						TestLog.info("XTV Prog Id: " + xtvLoc.getXTVEventId());
					} else {
						TestLog.info("NULL xtvLocator");
					}
					try {
						TestLog.info("Event Viewed Status: "
								+ xtvEvent.getEventViewedStatus());
					} catch (BookingException e) {
						TestLog.info("BookingException: " + e.getMessage());
					}
					TestLog.info("Event Booking Time: "
							+ xtvEvent.getEventBookingTime());
					break;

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
					TestLog.info("Group locator: " + grpContent.getLocator());
					TestLog.info("Parent Locator: " + grpContent.getParentLocator());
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

	/**
	 * Method to display the test results for the global search result items.
	 * 
	 * @param gsResultList
	 *            Global Search result List
	 */
	public static void printGlobalSearchResultList(
			GlobalSearchResultList gsResultList) {
		SearchResultItem gsResult = null;
		int size = 0;

		TestLog.info("");
		if (gsResultList != null) {
			TestLog.info("Result List size: " + gsResultList.size());
			while (size < gsResultList.size()) {
				TestLog.info("Result No " + gsResultList.getCurrentIndex());
				gsResult = (SearchResultItem) gsResultList.elementAt(size);
				TestLog.info("");

				printGlobalSearchResult(gsResult);
				size++;
			}
		}
	}

	/**
	 * Method to print the CollapsedInfo
	 * 
	 * @param collapsedInfo
	 *            :CollapsedInfo type
	 */
	public static void printCollapsedInfo(CollapsedInfo collapsedInfo) {
		if (collapsedInfo != null) {
			TestLog.info("Collapsed Title: "
					+ collapsedInfo.getCollapsedTitle());
			TestLog.info("Collapsed Id: " + collapsedInfo.getCollapseId());
		}
	}

	/**
	 * Method to compare GlobalSearchResults
	 * 
	 * @param gsResultOne
	 *            :GlobalSearchResultList type
	 * @param gsResultTwo
	 *            :GlobalSearchResultList type
	 */
	public static boolean compareGlobalSearchResults(
			GlobalSearchResultList gsResultOne,
			GlobalSearchResultList gsResultTwo) {
		SearchResultItem gsResult1 = null;
		SearchResultItem gsResult2 = null;

		boolean flag = false;
		int size = 0;

		if ((gsResultOne != null) && (gsResultTwo != null)) {
			if ((gsResultOne.size() > 0) && (gsResultTwo.size() > 0)) {
				if ((gsResultOne.size() == gsResultTwo.size())) {

					while (size < gsResultOne.size()) {

						gsResult1 = (SearchResultItem) gsResultOne
								.elementAt(size);
						gsResult2 = (SearchResultItem) gsResultTwo
								.elementAt(size);
						TestLog.info("");

						Content contentOne = gsResult1.getContent();
						Content contentTwo = gsResult2.getContent();
						if ((contentOne != null) && (contentTwo != null)) {
							TestLog.info("Content Source: "
									+ contentOne.getSource());
							TestLog.info("Content Source: "
									+ contentTwo.getSource());

							if (contentOne.getSource() == contentTwo
									.getSource()) {
								switch (contentOne.getSource()) {
								case ContentSourceType.TYPE_BROADCAST:
									DVBEvent dvbEvent1 = (DVBEvent) contentOne;
									DVBEvent dvbEvent2 = (DVBEvent) contentOne;
									TestLog.info("dvbEvent1 Name: "
											+ dvbEvent1.getEventName()
											+ "  dvbEvent1 Name: "
											+ dvbEvent2.getEventName());
									TestLog.info("dvbEvent1 Rating: "
											+ dvbEvent1.getEventRating()
											+ "dvbEvent2 Rating: "
											+ dvbEvent2.getEventRating());
									TestLog.info(" dvbEvent1 Content: "
											+ dvbEvent1.getEventContent()
											+ " dvbEvent2 Content: "
											+ dvbEvent2.getEventContent());
									TestLog.info("dvbEvent1 Duration: "
											+ dvbEvent1.getEventDuration()
											+ "dvbEvent2 Duration: "
											+ dvbEvent2.getEventDuration());
									TestLog.info("dvbEvent1 Start Time: "
											+ dvbEvent1.getEventStartTime()
											+ "dvbEvent2 Start Time: "
											+ dvbEvent2.getEventStartTime());

									String dvbOneName = dvbEvent1
											.getEventName();
									String dvbTwoName = dvbEvent2
											.getEventName();

									String dvbOneNameLowerCase = dvbOneName
											.toLowerCase();
									String dvbTwoNameLowerCase = dvbTwoName
											.toLowerCase();

									TestLog.info("dvbOneNameLowerCase "
											+ dvbOneNameLowerCase
											+ " dvbTwoNameLowerCase "
											+ dvbTwoNameLowerCase);

									if (dvbOneNameLowerCase
											.equals(dvbTwoNameLowerCase)) {
										flag = true;
									} else {
										flag = false;
										break;
									}

									break;

								case ContentSourceType.TYPE_RECORDED:
									XTVEvent xtvEventOne = (XTVEvent) contentOne;
									XTVEvent xtvEventTwo = (XTVEvent) contentTwo;
									TestLog.info("xtvEventOne  Name:  "
											+ xtvEventOne.getName()
											+ "  xtvEventTwo  Name:  "
											+ xtvEventTwo.getName());
									TestLog.info("xtvEventOne Rating: "
											+ xtvEventOne.getEventRating()
											+ "  xtvEventTwo Rating: "
											+ xtvEventTwo.getEventRating());
									TestLog.info("xtvEventOne Content: "
											+ xtvEventOne.getEventContent()
											+ " xtvEventTwo Content: "
											+ xtvEventTwo.getEventContent());
									TestLog.info("xtvEventOne Duration: "
											+ xtvEventOne.getEventDuration()
											+ " xtvEventTwo Duration: "
											+ xtvEventTwo.getEventDuration());
									TestLog.info("xtvEventOne Start Time: "
											+ xtvEventOne.getEventStartTime()
											+ " xtvEventTwo Start Time: "
											+ xtvEventTwo.getEventStartTime());

									String xtvOneName = xtvEventOne.getName();
									String xtvTwoName = xtvEventTwo.getName();

									if (xtvOneName.equals(xtvTwoName)) {
										flag = true;
									} else {
										flag = false;
										break;
									}

									break;

								case ContentSourceType.TYPE_VOD:
									IPEvent ipEventOne = (IPEvent) contentOne;
									IPEvent ipEventTwo = (IPEvent) contentTwo;
									TestLog.info("ipEventOne  Name:  "
											+ ipEventOne.getEventName()
											+ "  ipEventTwo  Name:  "
											+ ipEventTwo.getEventName());
									TestLog.info("ipEventOne Rating: "
											+ ipEventOne.getEventRating()
											+ "  ipEventTwo Rating: "
											+ ipEventTwo.getEventRating());
									TestLog.info("ipEventOne Content: "
											+ ipEventOne.getEventContent()
											+ " ipEventTwo Content: "
											+ ipEventTwo.getEventContent());
									TestLog.info("ipEventOne Duration: "
											+ ipEventOne.getEventDuration()
											+ " ipEventTwo Duration: "
											+ ipEventTwo.getEventDuration());
									TestLog.info("ipEventOne Start Time: "
											+ ipEventOne.getEventStartTime()
											+ " ipEventTwo Start Time: "
											+ ipEventTwo.getEventStartTime());

									String ipEventOneName = ipEventOne
											.getEventName().toLowerCase();
									String ipEventTwoName = ipEventTwo
											.getEventName().toLowerCase();

									if (ipEventOneName.equals(ipEventTwoName)) {
										flag = true;
									} else {
										flag = false;
										break;
									}

									break;

								case ContentSourceType.TYPE_PDL:
									IPEvent pdlEventOne = (IPEvent) contentOne;
									IPEvent pdlEventTwo = (IPEvent) contentTwo;
									TestLog.info("pdlEventOne  Name:  "
											+ pdlEventOne.getEventName()
											+ "  pdlEventTwo  Name:  "
											+ pdlEventTwo.getEventName());
									TestLog.info("pdlEventOne Rating: "
											+ pdlEventOne.getEventRating()
											+ "  pdlEventTwo Rating: "
											+ pdlEventTwo.getEventRating());
									TestLog.info("pdlEventOne Content: "
											+ pdlEventOne.getEventContent()
											+ " pdlEventTwo Content: "
											+ pdlEventTwo.getEventContent());
									TestLog.info("pdlEventOne Duration: "
											+ pdlEventOne.getEventDuration()
											+ " pdlEventTwo Duration: "
											+ pdlEventTwo.getEventDuration());
									TestLog.info("pdlEventOne Start Time: "
											+ pdlEventOne.getEventStartTime()
											+ " pdlEventTwo Start Time: "
											+ pdlEventTwo.getEventStartTime());

									String pdlEventOneName = pdlEventOne
											.getEventName().toLowerCase();
									String pdlEventTwoName = pdlEventTwo
											.getEventName().toLowerCase();

									if (pdlEventOneName.equals(pdlEventTwoName)) {
										flag = true;
									} else {
										flag = false;
										break;
									}

									break;

								default:
									break;
								}
							} else {
								TestLog.info("SOURCE NOT MATCHING");
								flag = false;
								break;
							}
						} else {
							TestLog.info("NULL SearchResultItem");
						}
						size++;
					}

				} else {
					TestLog.info("GSA RESULTS LIST SIZE ARE NOT EQUAL");
				}
			} else {
				TestLog.info("GSA RESULTS LIST SIZE ARE LESS THEN 0 ");
			}
		} else {
			TestLog.info("GSA RESULTS ARE NULL");
		}

		return flag;

	}

	/**
	 * Method to compare SourceAndResultSame
	 * 
	 * @param source_mask
	 *            :SOURCETYPE
	 * @param result_type
	 *            :C type
	 */

	public static boolean isSourceAndResultSame(int source_mask, int result_type) {
		boolean isSame = false;

		if (source_mask == SourceType.ALL) {
			return true;
		}

		switch (source_mask) {
		case SourceType.BROADCAST:
			if (result_type == ContentSourceType.TYPE_BROADCAST)
				isSame = true;
			break;
		case SourceType.RECORDED:
			if (result_type == ContentSourceType.TYPE_RECORDED)
				isSame = true;
			break;
		case SourceType.VOD:
			if (result_type == ContentSourceType.TYPE_VOD)
				isSame = true;
			break;
		case SourceType.PDL:
			if (result_type == ContentSourceType.TYPE_PDL)
				isSame = true;
			break;
		case SourceType.RESTART_TV:
			if (result_type == ContentSourceType.TYPE_RESTART_TV)
				isSame = true;
			break;
		case SourceType.CATCHUP_TV:
			if (result_type == ContentSourceType.TYPE_CATCHUP_TV)
				isSame = true;
			break;
		case SourceType.DLNA:
			if (result_type == ContentSourceType.TYPE_DLNA)
				isSame = true;
			break;
		/*case SourceType.GROUP:
			if (result_type == ContentSourceType.TYPE_GROUP)
				isSame = true;
			break;*/
		default:
			TestLog.info("SourceType: Not Matched");
			break;
		}
		return isSame;
	}

	/**
	 * Method to print Search Error compare SourceAndResultSame
	 * 
	 * @param status
	 *            :SearchStatus
	 */

	public static void printGlobalSearchErroStatus(int status) {

		TestLog.info("Error status  " + status);
		switch (status) {
		case SearchStatus.FAILED:
			TestLog.info("onSearchError: Search FAILED");
			break;
		case SearchStatus.INTERRUPTED:
			TestLog.info("onSearchError: Search INTERRUPTED");
			break;
		case SearchStatus.TIMEDOUT:
			TestLog.info("onSearchError: Search TIMEDOUT");
			break;
		case SearchStatus.TIMEDOUT_STOP_FAILED:
			TestLog.info("onSearchError: Search TIMEDOUT_STOP_FAILED");
			break;
		case SearchStatus.DISPOSE_FAILED:
			TestLog.info("onSearchError: Search DISPOSE_FAILED");
			break;
		case SearchStatus.RETRIEVAL_FAILED:
			TestLog.info("onSearchError: Search RETRIEVAL_FAILED");
			break;
		case SearchStatus.RETRIEVAL_INSUFFICIENT:
			TestLog.info("onSearchError: Search RETRIEVAL_INSUFFICIENT");
			break;
		case SearchStatus.STOP_FAILED:
			TestLog.info("onSearchError: Search STOP_FAILED");
			break;
		case SearchStatus.EXPAND_RESULT_FAILED:
			TestLog.info("onSearchError: Search EXPAND_RESULT_FAILED");
			break;
		}

	}

	/**
	 * Method to compare the source type.
	 * 
	 * @param1 resultSource : SourceType
	 * 
	 * @param1 searchSource : SourceType
	 * 
	 * @return true/false
	 */
	public static boolean compareSourceType(int resultSource, int searchSource) {
		if ((resultSource & searchSource) == searchSource) {
			return true;
		} else {
			return false;
		}
	}

	/**
	 * Method to compare the source type.
	 * 
	 * @param1 searchString : String
	 * 
	 * @param1 resultSearchString : String
	 * 
	 * @return true/false
	 */
	public static boolean compareSearchString(String searchString,
			String resultSearchString) {
		searchString = searchString.toLowerCase();
		resultSearchString = resultSearchString.toLowerCase();
		if ((resultSearchString != null)
				&& ((resultSearchString.equals(searchString)) == true)) {

			return true;
		} else {
			return false;
		}
	}

	public static boolean getPage(int retrievalSize, int retrievalDirection,
			GlobalSearchProvider globalSearchProvider) {
		boolean retrieveInitiated = false;

		TestLog.info("GlobalSearchSuite: getPage()  retrievalDirection is "
				+ retrievalDirection);

		if (globalSearchProvider != null) {
			try {
				int totalResultCount = globalSearchProvider.getResultCount();
				TestLog
						.info("GlobalSearchSuite: getPage() totalResultCount is :  "
								+ totalResultCount);

				RetrievalConfig retrievalConfig = new RetrievalConfig();

				retrievalConfig.setDirection(retrievalDirection);

				retrievalConfig.setSize(retrievalSize);

				globalSearchProvider.retrievePage(retrievalConfig);

				retrieveInitiated = true;
				TestLog.info("GlobalSearchSuite : retrive sucess "
						+ retrieveInitiated);
			} catch (GlobalSearchException e) {
				TestLog
						.info("GlobalSearchSuite: GlobalSearchException : while retrive page   "
								+ e.getMessageId());
			}
		} else {
			TestLog.info("GlobalSearchSuite :Globlas search provider is null");
		}

		return retrieveInitiated;
	}

	public static boolean isCriteriaFlagAndResultAttributesSame(
			int criteriaFlags, int resltAttrbs) {
		// TODO Auto-generated method stub
		return false;
	}

}
