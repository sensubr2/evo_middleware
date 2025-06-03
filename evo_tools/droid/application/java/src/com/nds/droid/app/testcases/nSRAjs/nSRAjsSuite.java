/* ***************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   MHC Droid
 *  Task/Module Name        :   com.nds.droid.app.testcases.nSRAjsSuite
 *  File Name               :   nSRAjsSuite.java
 *  Author                  :   Sunil H
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.nSRAjs;

import com.nds.core.FeatureNotSupportedException;
import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.EnhancedServiceFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;

public class nSRAjsSuite extends Suite {

	private ServiceSelector serviceSelector;
	public static EPGServiceList epgSerList = null;
	public static int noOfTuners;
	public static final int WAIT_FOR_FOUR_MIN = 4 * 60 * 1000;
	public static final int WAIT_FOR_TWO_MIN = 2 * 60 * 1000;
	public static final int WAIT_TIME_FOR_FIVE_MINUTE = 5 * 60 * 1000;
	public static final int WAIT_FOR_ONE_MIN = 60 * 1000;
	public static final int WAIT_FOR_20_SEC = 20 * 1000;
	public static final int WAIT_FOR_30_SEC = 30 * 1000;
	public static final int WAIT_CLEAR_TIME = 0;

	public void init(TestCaseParam param) {
		TestLog.info("nSRAjsSuite init() : start");

		noOfTuners = ParameterExtractor.getIntParamValue(param, "noOfTuners");
		TestLog.info("noOfTuners " + noOfTuners);
		/* Wait for five to acquire EIT */
		TestLog.info("Wating for 5 minute to acquire EIT");
		serviceSelector = new ServiceSelector();

		try {
			ServiceList serviceList = serviceSelector
					.createServiceList(EnhancedServiceFilter.SVC_TYPE_DIGITAL_TV_MASK);

			if (serviceList.size() > 0)
				serviceSelector.tuneToChannelByIndex(0);

			stall(WAIT_TIME_FOR_FIVE_MINUTE);
			TestLog.info("Tune is sucess in suite ");
		} catch (FeatureNotSupportedException e) {
			TestLog.info("FeatureNotSupportedException " + e.getExceptionId());
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException");
		} catch (InvalidServiceFilterException e) {
			TestLog.info("InvalidServiceFilterException");
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException");
		} catch (ServiceNotFoundException e) {
			TestLog.info("ServiceNotFoundException " + e.getMessageId());
		} catch (InvalidLocatorException e) {
			TestLog.info("InvalidLocatorException " + e.getMessageId());
		} catch (StreamException e) {
			TestLog.info("StreamException " + e.getMessageId());
		}

	}

	// returning All Services as BROADCASTER_NETWORK
	public static EPGServiceList getEpgServiceList() {
		TestLog.info("nSRAjsSuite : getEpgServiceList() start");

		try {
			// creating ServiceListFactory object using getInstance()API
			ServiceListFactory factory = ServiceListFactory.getInstance();

			/*
			 * creating CompositeServiceFilter object using
			 * getCompositeServiceFilter()API
			 */
			CompositeServiceFilter compSerfit = CompositeServiceFilter
					.getCompositeServiceFilter();

			/*
			 * creating EPGServiceListFilter object for all BAT services using
			 * getEPGServiceListFilter()API
			 */
			EPGServiceListFilter epgSerfitForBAT = (EPGServiceListFilter) EPGServiceListFilter
					.getEPGServiceListFilter();

			/*
			 * setting TypeMask,NetworkType,ListType in EPGServiceListFilter
			 * object
			 */
			epgSerfitForBAT
					.setDVBServiceTypeMask(EnhancedServiceFilter.SVC_TYPE_DIGITAL_TV_MASK);
			epgSerfitForBAT
					.setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_BROADCASTER_NETWORK);
			epgSerfitForBAT.setListType(EPGServiceListFilter.LIST_TYPE_AUTO);
			compSerfit.add(epgSerfitForBAT);

			// getting EpgServiceList using getEPGServiceList() API
			epgSerList = factory.getEPGServiceList(compSerfit);

		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException in getCurrentEvent() : "
					+ e.getMessageId());
		} catch (ObjectNotCreatedException e) {
			TestLog.info("ObjectNotCreatedException in getCurrentEvent() : "
					+ e.getMessage());
		}

		TestLog.info("nSRAjsSuite : getEpgServiceList() end");

		return epgSerList;
	}

	public void unInit() {
		TestLog.info("nSRAjsSuite unInit() : start");

		serviceSelector = null;
	}

}
