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
 *  Task/Module Name   	    :  AutoCompleteSearch
 *  File Name               :  AutoCompleteSearchSuite.java
 *  Author                  :  Sunil H & Manjunath
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.AutoCompleteSearch;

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
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.globalsearch.AutoCompleteSearchResultItem;
import com.nds.epg.globalsearch.AutoCompleteSearchResultList;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.system.PVRControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.BookingType;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.DiskEvent;
import com.nds.epg.xtvsi.RecordListener;
import com.nds.epg.xtvsi.RecordNotificationType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVFilterType;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;
import com.nds.epg.xtvsi.ContentStatus;
import com.nds.epg.xtvsi.rcm.ConflictException;

/**
 * Common functionalities/variables used in the package AutoCompleteSearch
 * 
 */

public class AutoCompleteSearchSuite extends Suite implements TimerListener,
		RecordListener {

	/*
	 * Wait period for auto complete test cases to perform certain operations.
	 */
	public static final int AC_STALL_TIME = 10000;

	/*
	 * Wait period for search test cases to perform certain operations.
	 */
	public static final int SEARCH_STALL_TIME = 50000;

	/*
	 * DURATION offset for the end time operation.
	 */
	public static final int END_TIME_DURATION = 86400;

	/*
	 * DURATION to wait for record
	 */
	public static final int RECORD_WAITING_DURATION = 250000;

	/*
	 * DURATION to wait to Complete record
	 */
	public static final int WAIT_COMPLETE_DURATION = 180000;

	/*
	 * Auto Complete Time limit
	 */
	public static final int AC_TIME_LIMIT = 50000;

	/*
	 * Max number of Results for Auto Complete
	 */
	public static final int AC_MAX_RESULT = 1000;

	/*
	 * Filter duration
	 */
	public static final int FILTER_DURATION = 6 * 60 * 60;

	/*
	 * First Search string for Auto Complete
	 */
	public static String AC_FIRST_SEARCH_STRING;

	/*
	 * Second Search string for Auto Complete
	 */
	public static String AC_SECOND_SEARCH_STRING;

	/*
	 * The guard time in milliSeconds
	 */
	public static final int GUARD_DURATION = 300 * 1000;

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
	private boolean gotFirstRecordStartNotification;
	private boolean initialisedRecording;
	private XTVEventFilter xEventFilter;
	private XTVEventList xtvEventList;
	private XTVEvent xtvEvent;
	private PVRControl pvrControl;

	private XTVManager xtvMgr;

	private DiskEvent firstEvent;

	private DiskEvent secondEvent;

	private boolean gotSecondRecordStartNotification;

	private String searchStringFirst;

	private String searchStringTwo;

	/**
	 * 1) check for recorded events are available on HDD . 
	 * 2) if not recored an two events and wait for record complete notification. 
	 * 3) if recored fails read search string from Suite.XML
	 **/

	public void init(TestCaseParam param) {

		TestLog.info("Inside init");

		searchStringFirst = ParameterExtractor.getStringParamValue(param,
				"searchStringFirst");
		searchStringTwo = ParameterExtractor.getStringParamValue(param,
				"searchStringTwo");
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

		/**
		 * check whether there is any recorded content present or not in HDD. If
		 * not record a content .
		 * */
		if ((xtvEventList == null) && (xtvEventList.size() <= 0)) {
			TestLog.info("recorded event list size is less than zero");
			try {
				pvrControl = SystemManager.getInstance().getXTVControl();
				pvrControl.setRecordGuardTime(
						AutoCompleteSearchSuite.GUARD_DURATION, 1);
				SystemManager.getInstance().setXTVControl(pvrControl);
				timerManager.registerTimerListener(this);
				TestLog.info("TimerManager : Wait for 3 mins");
				timerManager.setWaitTime(WAIT_COMPLETE_DURATION);
				TestLog.info("Stall for 5 mins");
				stall(RECORD_WAITING_DURATION);
			} catch (PersistentStoreException e1) {
				TestLog.info("PersistentStoreException " + e1.getExceptionID());
				AC_FIRST_SEARCH_STRING = searchStringFirst;
				AC_SECOND_SEARCH_STRING = searchStringTwo;
			} catch (InvalidParameterException e) {
				TestLog.info(" InvalidParameterException " + e.getMessageId());
				AC_FIRST_SEARCH_STRING = searchStringFirst;
				AC_SECOND_SEARCH_STRING = searchStringTwo;
			}

		} else {
			getSearchString();

		}

		stall(60 * 1000);

	}

	private void getSearchString() {

		firstEvent = (DiskEvent) (XTVEvent) xtvEventList.elementAt(0);
		AC_FIRST_SEARCH_STRING = firstEvent.getName();
		TestLog.info(" First event name from hard disk "
				+ AC_FIRST_SEARCH_STRING);
		if (xtvEventList.size() > 1) {
			secondEvent = (DiskEvent) (XTVEvent) xtvEventList.elementAt(1);
			AC_SECOND_SEARCH_STRING = secondEvent.getName();
			TestLog.info("Second event name from hard disk "
					+ AC_SECOND_SEARCH_STRING);
		}
	}

	/**
	 * 
	 * initiate first record
	 * */
	private void intiateFirstRecord() {

		initialisedRecording = true;
		TestLog.info("Initialise recording");
		firstRecordHelper = new RecordHelper();

		try {
			serviceSelector = new ServiceSelector();

			serviceList = serviceSelector
					.createServiceList(DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK);

			TestLog.info("serviceList size is : " + serviceList.size());

			firstRecordHelper.registerRecordListener(this, null);
			TestLog.info("registerRecordListener for first record event");

			if (serviceList.size() > 1) {

				firstService = (DVBService) serviceList.elementAt(1);

				eventFilter = (DVBEventFilter) DVBEventFilter
						.getDVBEventFilter();

				eventFilter
						.setEventFilterStartTime(EPGTime.getUTCCurrentTime());

				eventFilter
						.setEventFilterDuration(AutoCompleteSearchSuite.FILTER_DURATION);

				firstEventList = (DVBEventList) firstService
						.getServiceEventList(eventFilter);

				TestLog.info("firstEventList size is : "
						+ firstEventList.size());

				if (firstEventList.size() > 0) {
					firstServiceEvent = (DVBEvent) firstEventList.elementAt(0);

					firstRecordHelper.addXTVBooking(firstServiceEvent,
							BookingType.SCHEDULER_RECORD);
				}
			}

			if (serviceList.size() > 2) {
				secondRecordHelper = new RecordHelper();
				secondService = (DVBService) serviceList.elementAt(1);
				secondRecordHelper.registerRecordListener(this, null);
				TestLog
						.info("registerRecordListener for secondRecordHelper record event");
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
			TestLog.info("InvalidServiceFilterException : " + e.getMessage());
		} catch (InvalidServiceException e) {
			TestLog.info("InvalidServiceException : " + e.getMessage());
		} catch (InvalidEventFilterException e) {
			TestLog.info("InvalidEventFilterException : " + e.getMessage());
		} catch (ConflictException e) {
			TestLog.info("ConflictException : " + e.getMessage());
		}

	}

	/**
	 * 
	 * initiate second record
	 * */
	private void intiateSecondRecored() {
		try {
			serviceSelector = new ServiceSelector();

			serviceList = serviceSelector
					.createServiceList(DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK);

			TestLog.info("serviceList size is : " + serviceList.size());

			firstRecordHelper.registerRecordListener(this, null);
			TestLog.info("registerRecordListener for first record event");

			if (serviceList.size() > 2) {
				secondRecordHelper = new RecordHelper();
				secondService = (DVBService) serviceList.elementAt(2);
				secondRecordHelper.registerRecordListener(this, null);
				TestLog
						.info("registerRecordListener for secondRecordHelper record event");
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
			TestLog.info("InvalidServiceFilterException : " + e.getMessage());
		} catch (InvalidServiceException e) {
			TestLog.info("InvalidServiceException : " + e.getMessage());
		} catch (InvalidEventFilterException e) {
			TestLog.info("InvalidEventFilterException : " + e.getMessage());
		} catch (ConflictException e) {
			TestLog.info("ConflictException : " + e.getMessage());
		}
	}

	/**
	 * 
	 * suspend both recordings
	 * */
	private void suspendRecording() {

		xEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
		xEventFilter.setXTVFilterType(XTVFilterType.RECORD);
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
				TestLog.info("InvalidParameterException : " + e.getMessage());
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

	public void waitTimeComplete() {

		TestLog.info("Inside waitComplete()");

		if (!initialisedRecording) {
			intiateFirstRecord();
			TestLog.info("Initialise First recording");
		} else if (gotFirstRecordStartNotification) {
			intiateSecondRecored();
			TestLog.info("Initialise Second recording");
		} else if (gotSecondRecordStartNotification) {
			suspendRecording();
			TestLog.info(" recording suspended");
		}
	}

	public void recordNotification(EventLocator eventLocator, int type,
			int reason) {

		TestLog.info("Got recordNotification  : ");

		TestLog.info("Got recordNotification  : Event ID : "
				+ ((XTVEventLocator) eventLocator).getXTVEventId()
				+ ": type : " + type + "reason : " + reason);

		if (!gotFirstRecordStartNotification
				&& type == RecordNotificationType.RECORD_STARTED) {
			TestLog.info("TimerManager : Wait for 1 min");
			timerManager.setWaitTime(60000);
			gotFirstRecordStartNotification = true;
		}

		if (gotFirstRecordStartNotification
				&& !gotSecondRecordStartNotification
				&& type == RecordNotificationType.RECORD_STARTED) {
			TestLog.info("TimerManager : Wait for 1 min");
			timerManager.setWaitTime(60000);
			gotSecondRecordStartNotification = true;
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
	 * Method to display the test results for the auto complete result items.
	 * 
	 * @param acResult
	 *            Auto complete result item.
	 */
	public static void printAutoCompleteResult(
			AutoCompleteSearchResultItem acResult) {

		if (acResult != null) {
			TestLog.info("AutoCompleted String: "
					+ acResult.getAutoCompletedString());
			TestLog.info("Number of Instances for this result: "
					+ acResult.getNumInstance());
			TestLog.info("SourceMask from which this result is retrieved: "
					+ acResult.getResultSource());
			TestLog.info("Attribute: " + acResult.getResultAttributes());
		}
	}

	/**
	 * Method to display the test results for the auto complete result items.
	 * 
	 * @param acResult
	 *            Auto complete result item.
	 */
	public static void printAutoCompleteResultList(
			AutoCompleteSearchResultList acResultList) {
		AutoCompleteSearchResultItem acResult = null;

		if (acResultList != null) {
			TestLog.info("Result List size: " + acResultList.size());
			while (acResultList.hasMoreElements()) {
				TestLog.info("Result No " + acResultList.getCurrentIndex());
				acResult = (AutoCompleteSearchResultItem) acResultList.next();
				TestLog.info("");
				if (acResult != null) {
					printAutoCompleteResult(acResult);
				}
			}
		}
	}

	/**
	 * Method to compare the search result lists.
	 * 
	 * @param list1
	 * @param list2
	 * @return true/false
	 */
	public static boolean compare(AutoCompleteSearchResultList list1,
			AutoCompleteSearchResultList list2) {
		boolean status = true;
		if ((list1 != null) && (list2 != null)) {
			if ((list1.size() > 0) && (list2.size() > 0)) {
				if ((list1.size() == list2.size())) {
					while (list1.hasMoreElements()) {
						String str1 = null;
						String str2 = null;
						AutoCompleteSearchResultItem acResult1 = (AutoCompleteSearchResultItem) list1
								.next();
						AutoCompleteSearchResultItem acResult2 = (AutoCompleteSearchResultItem) list2
								.next();

						str1 = acResult1.getAutoCompletedString();
						TestLog.info("Str1: " + str1);
						str2 = acResult2.getAutoCompletedString();
						TestLog.info("Str2: " + str2);

						if (str1.equals(str2) == false) {
							TestLog.info("equal: false");
							status = false;
							break;
						}
					}
				} else
					return false;
			} else
				return true;
		}else
			return false;
		
		return status;
	}

	/**
	 * Method to print the search Status.
	 * 
	 * @param staus
	 *            : SearchStatus
	 * 
	 */

	public static void printAutoCompleteSearchStatus(int status) {

		TestLog.info("printAutoCompleteSearchStatus() start " + status);

		switch (status) {
		case SearchStatus.FAILED:
			TestLog.info("onSearchError: Search FAILED");
			break;
		case SearchStatus.DISPOSE_FAILED:
			TestLog.info("onSearchError: Search DISPOSE_FAILED");
			break;
		case SearchStatus.STOP_FAILED:
			TestLog.info("onSearchError: Search STOP_FAILED");
			break;
		case SearchStatus.TIMEDOUT:
			TestLog.info("onSearchError: Search TIMEDOUT");
		case SearchStatus.DISPOSE_SUCCESS:
			TestLog.info("onSearchError: Search DISPOSE_SUCCESS");
		case SearchStatus.INTERRUPTED:
			TestLog.info("onSearchError: Search INTERRUPTED");
		case SearchStatus.TIMEDOUT_STOP_FAILED:
			TestLog.info("onSearchError: Search TIMEDOUT_STOP_FAILED");

			break;

		}
		TestLog.info("printAutoCompleteSearchStatus() end");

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

	/**
	 * Method to compare the source type.
	 * 
	 * @param1 searchString : String
	 * 
	 * @param1 resultSearchString : String
	 * 
	 * @param1 searchFields : SearchFields
	 * 
	 * @return true/false
	 */
	public static boolean compareSearchString(String searchString,
			String resultSearchString, int searchFields) {
		if ((resultSearchString != null && searchString != null)) {
			int returnValue = resultSearchString.indexOf(searchString);

			if (returnValue == -1) {
				return false;
			} else {
				return true;
			}
		} else
			return false;
	}

	/**
	 * Method to Print Auto Complete Next Chars
	 * 
	 * @param1 nextChars : String
	 * 
	
	 */
	public static void printAutoCompleteNextChars(String nextChars) {
		
		
	}

	public static String getReqSearchString(int FilterType)
	{
		XTVManager 		xtvMgr 			= null;
		XTVEventFilter 	xEventFilter 	= null;
		XTVEventList 	xtvEventList 	= null;
		DiskEvent 		event 			= null;
		String          event_name      = null;
		int             i 				= 0;
		
		try 
		{
			xtvMgr = XTVManager.getInstance();
			xEventFilter = (XTVEventFilter) XTVEventFilter.getXTVEventFilter();
			xEventFilter.setXTVFilterType(FilterType);
			
			xtvEventList = (XTVEventList) xtvMgr.getXTVEventList(xEventFilter, XTVSortType.EVENT_START_TIME);
			TestLog.info("[AutoComplete000Suite][getReqSearchString] - xtvEventList size:" +xtvEventList.size());
		} 
		catch (InvalidParameterException e2)
		{
			TestLog.info("[AutoComplete000Suite][getReqSearchString] - getXTVEventList - !!!!! InvalidParameterException, " +e2.getMessageId());
		} 
		catch (BookingException e2)
		{
			TestLog.info("[AutoComplete000Suite][getReqSearchString] - getXTVEventList - !!!!! BookingException, " +e2.getMessageId());
		}

		if ((xtvEventList == null) || (xtvEventList.size() <= 0))
		{
			TestLog.info("[AutoComplete000Suite][getReqSearchString] - !!!!! Your requested record content isn't present on the disk");
		}

		
		if(xtvEventList.size() > 0)
		{
			/*
			* This loop is to print all request related events
			*/
			for(i = 0; i < xtvEventList.size(); i++)
			{
				event = (DiskEvent) (XTVEvent) xtvEventList.elementAt(i);

				if(true == searchForReqString(event, FilterType))
				{
					event_name = event.getName();
					TestLog.info("[AutoComplete000Suite][getReqSearchString] - [CONTENT:"+i+"]:" +event_name);
					break;
				}
			}
		}
		
		return event_name;
	}

	private static boolean searchForReqString(DiskEvent event, int FilterType)
	{
		boolean retStatus = false;
		
		try
		{
			if(FilterType == XTVFilterType.RECORDED_FULL_PARTIAL)
			{
				if(ContentStatus.PARTIAL == event.getContentStatus())
				{
					TestLog.info("[AutoComplete000Suite][getReqSearchString] - RECORDED_FULL_PARTIAL is present:"+event.getName());
					retStatus = true;
				}
			}
			else
			if(FilterType == XTVFilterType.SERIES_LINK_RECORDED_ALL)
			{
				if(event.isSeriesEvent())
				{
					TestLog.info("[AutoComplete000Suite][getReqSearchString] - SERIES_LINK_RECORDED_ALL is present:"+event.getName());
					retStatus = true;
				}
			}
			else
			if(FilterType == XTVFilterType.RECORDED_ON_DISK)
			{
				if(ContentStatus.COMPLETE == event.getContentStatus())
				{
					TestLog.info("[AutoComplete000Suite][getReqSearchString] - RECORDED_ON_DISK COMPLETE is present:"+event.getName());
					retStatus = true;
				}
			}
			else
				retStatus = true;
		}
		catch(Exception e)
		{
			TestLog.debug(" [BookRecordingTestCase3][searchForReqString] !!!! getContentStatus() exception:" +e.getMessage());
		}

		return retStatus;
	}
}
