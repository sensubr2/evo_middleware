/*****************************************************************************
 *  Copyright (c) 2009  :  Cisco Video Technologies Pvt. Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  EPG Engine DROID
 *  Task/Module Name   		:  Astro6A_ExpndSetColInfoIsSer
 *  File Name               :  Astro6A_ExpndSetColInfoIsSerSuite.java
 *  Author                  :  Asif Kamal
 *
 ******************************************************************************/

package com.nds.droid.app.testcases.Astro6A_ExpndSetColInfoIsSer;

import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEventFilter;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.XTVSortType;

public class Astro6A_ExpndSetColInfoIsSerSuite extends Suite {
	/********************** constants for Astro6A_ExpndSetColInfoIsSerSuite feature **********************/
	/*
	 * mask for getting 0th index value
	 */
	public static final int ZERO_INDEX_MASK = 0;
	
	/*
	 * mask for getting 1th index value
	 */
	public static final int ONE_INDEX_MASK = 1;
	
	/*
	 * mask for getting 3rd index value
	 */
	public static final int THREE_INDEX_MASK = 3;
	
	/*
	 * mask for getting 5th index value
	 */
	public static final int FIVE_INDEX_MASK = 5;
	
	/*
	 * for search full string 
	 */
	public static final int SEARCH_FULL_STRING_MASK = 1;
	
	/*
	 * for search start string 
	 */
	public static final int SEARCH_START_STRING_MASK = 2;
	
	/*
	 * for sorting based on title
	 */
	public static final int TITLE_MASK = 1;
	
	/*
	 * for sorting based on sort_title
	 */
	public static final int SORT_TITLE_MASK = 2;
	
	/*
	 * for setting collapse false */
	public static final int COLLAPSE_FALSE_MASK = 0;
	
	/*
	 * for setting collapse true*/
	public static final int COLLAPSE_TRUE_MASK = 1;
	
	/*
	 * zero value mask */
	public static final int ZERO_VALUE = 0;
	
	/*
	 * Wait period for search test cases to perform certain operations.
	 */
	public static final int SEARCH_STALL_TIME = 1 * 60 * 1000;
	
	/*
	 * waiting for zero minute */
	public static final int ZERO_WAIT_TIME = 0;
	
	/*
	 * The retrieval page size
	 */
	public static final int PAGE_SIZE = 5;
	
	/*
	 *Series mask
	 */
	public static final int SERIES_MASK = 1;
	
	/*
	 * Explicit mask
	 */
	public static final int EXPLICIT_MASK = 2;
	
	/*
	 *Suite wait time to acquire SI and EIT
	 */
	public static final int SUITE_WAIT = 2 * 60 * 1000;
	/**********************************************************************************/
	
	public void init(TestCaseParam param) {
		TestLog.info("inside Astro6ASuite init()");
		stall(SUITE_WAIT);
		TestLog.info("leaving Astro6ASuite init()");
	}

	public void unInit() {
		TestLog.info("inside Astro6ASuite unInit()");
		TestLog.info("leaving Astro6ASuite unInit()");
	}
	
	/**
	 * @param dvbService
	 * @return DVBEventList for dvbService
	 * @throws InvalidParameterException
	 * @throws InvalidEventFilterException
	 * @throws InvalidServiceException
	 */
	public DVBEventList getEventList(DVBService dvbService)
		throws InvalidParameterException, InvalidEventFilterException, InvalidServiceException {
		TestLog.info("inside of getEventList");
		DVBEventFilter dvbEventFilter = null;
		DVBEventList dvbEventList = null;
		if (dvbService != null) {
			dvbEventFilter = (DVBEventFilter) DVBEventFilter
							.getDVBEventFilter();
			dvbEventFilter
				.setEventFilterMaxEvent(DVBEventFilter.EVT_DEFAULT_MAX_EVENTS);
			dvbEventList = (DVBEventList) dvbService
				.getServiceEventList(dvbEventFilter);
		} else {
			throw new NullPointerException("dvbService is null");
		}
		return dvbEventList;
	}
	
	/**
	 * @param filterType
	 * @return XTVEventList corresponding to filterType
	 * @throws InvalidParameterException
	 * @throws BookingException
	 */
	public XTVEventList getXTVEventListForType(int filterType)
			throws InvalidParameterException, BookingException {
		TestLog.info("inside of getXTVEventListForType");
		XTVEventFilter xEventFilter = (XTVEventFilter) XTVEventFilter
				.getXTVEventFilter();
		xEventFilter.setXTVFilterType(filterType);
		XTVEventList xEventList = (XTVEventList) XTVManager.getInstance()
								.getXTVEventList(xEventFilter, XTVSortType.EVENT_START_TIME_REVERSE);
		return xEventList;
	}
}
