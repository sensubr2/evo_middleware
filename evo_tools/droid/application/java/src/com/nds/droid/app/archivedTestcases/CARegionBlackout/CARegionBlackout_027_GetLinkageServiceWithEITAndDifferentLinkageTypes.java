/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name		:  Embratel CA region blackout
 *  File Name           	:  CARegionBlackout_027_GetLinkageServiceWithEITAndDifferentLinkageTypes.java
 *  Description				:  To get linkage service with table identifier EIT and 
 *                             linkage types varying from (0x01 - 0x09). 
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.CARegionBlackout;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.EnhancedServiceFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.SIManager;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.LinkageService;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.si.SITableIdentifiers;

/**
 * Get linkage services with proper input values Steps: 1. getLinkageServices
 * with EIT table identifier and valid DVB event locator as part of
 * linkageRequestInfo and LinkageType varying from 0x01 - 0x09 2. If proper
 * linkageServices are received then test case passes
 * NOTE: This TC is not tested as HE configuration was not done
 */

public class CARegionBlackout_027_GetLinkageServiceWithEITAndDifferentLinkageTypes
		extends TestCase {

	boolean status;
	int servIndx;
	SIManager siManager;
	TestCaseParam tcp;
	EPGServiceList serviceList;
	Service service;
	ServiceLocator serviceLocator;
	ServiceSelector serviceSelector;
	LinkageService linkageServices[];
	int loop_cnt = 8;
	int linkTypei = 0;
	int[] linkageType = { 0x01, 0x02, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09 };
	DVBEventLocator linkageReqInfo;
	RecordHelper recordHelper;
	DVBServiceLocator dvbserviceLocator;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("CARegionBlackout_027_GetLinkageServiceWithEITAndDifferentLinkageTypes : init() start");

		tcp = param;
		siManager = SIManager.getInstance();
		serviceSelector = new ServiceSelector();

		return true;
	}

	public void execute() {
		TestLog.info("CARegionBlackout_027_GetLinkageServiceWithEITAndDifferentLinkageTypes : execute() start");

		int indexOfService = 0;
		DVBService service1 = null;
		DVBEventList eventList1 = null;
		Event event1 = null;

		recordHelper = new RecordHelper();

		try {
			/* Piece of code to get event locator */
			serviceList = getEpgServiceList();

			// get DVBEventFilter object using getDVBEventFilter() API
			DVBEventFilter eventFilter = (DVBEventFilter) DVBEventFilter
					.getDVBEventFilter();
			eventFilter.setEventFilterStartTime(EPGTime.getUTCCurrentTime());

			try {
				indexOfService = serviceList.findService(ParameterExtractor.getIntParamValue(tcp, "SERVICE"));
			} catch (IllegalArgumentException e) {
				TestLog.info("IllegalArgumentException in getIntParamValue() : "
								+ e.getMessage());
			}
			service1 = (DVBService) serviceList.get(indexOfService);
			TestLog.info("CARegionBlackout_027 : execute() Service1 name = "
							+ service1.getServiceName());

			eventList1 = (DVBEventList) service1.getServiceEventList(eventFilter);
			TestLog.info("CARegionBlackout_027 : execute() Size of Event List1 is = "
							+ eventList1.size());

			if ((eventList1 != null) && (eventList1.size() > 0)) {
				/*
				 * getting current event1 from eventList using getCurrentEvent()
				 * API
				 */
				event1 = recordHelper.getCurrentEvent(eventList1);
				linkageReqInfo = (DVBEventLocator) event1.getEventLocator();
				TestLog.info("event1: event_id : " + linkageReqInfo.getEventId());
			} else {
				TestLog.info("There is no event in eventList1 ..");
			}
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException in getCurrentEvent() : "
					+ e.getMessageId());
		} catch (InvalidServiceException e) {
			TestLog.info("InvalidServiceException in getCurrentEvent() : "
					+ e.getMessageId());
		} catch (InvalidEventFilterException e) {
			TestLog.info("InvalidEventFilterException in getCurrentEvent() : "
					+ e.getMessageId());
		}

		try {
			while ((linkTypei < loop_cnt)) {
				// get LinkageServices for EIT table
				linkageServices = siManager.getLinkageServices(linkageReqInfo,
						SITableIdentifiers.EIT_PF_TABLE_ID,
						linkageType[linkTypei]);

				if (linkageServices.length > 0) {
					TestLog.info("getLinkageServices returns one or more services");

					serviceLocator = (ServiceLocator) linkageServices[0].getLocator();
					dvbserviceLocator = (DVBServiceLocator) serviceLocator;
					TestLog.info("linkageService: service_id "
							+ dvbserviceLocator.getServiceId() + "nw_id "
							+ dvbserviceLocator.getOriginalNetworkId()
							+ "ts_id "
							+ dvbserviceLocator.getTransportStreamId());
				}
				linkTypei++;
			}
			if (linkTypei == loop_cnt) {
				TestLog.info("For all combinations it works");
				status = true;
			}
		} catch (ServiceNotFoundException e) {
			TestLog.info("ServiceNotFoundException");
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException");
			e.printStackTrace();
		}

	}

	/* returning All Services as BROADCASTER_NETWORK and OTHER_NETWORK */
	public static EPGServiceList getEpgServiceList() {
		TestLog.info("getEpgServiceList() start");

		EPGServiceList epgSerList = null;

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
					.setDVBServiceTypeMask(EnhancedServiceFilter.SVC_TYPE_ALL_MASK);
			epgSerfitForBAT
					.setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_BROADCASTER_NETWORK);
			epgSerfitForBAT.setListType(EPGServiceListFilter.LIST_TYPE_AUTO);

			/*
			 * creating EPGServiceListFilter object for OtherNetwork services
			 * using getEPGServiceListFilter()API
			 */
			EPGServiceListFilter epgSerfitForOtherNetwork = (EPGServiceListFilter) EPGServiceListFilter
					.getEPGServiceListFilter();

			/*
			 * setting TypeMask,NetworkType,ListType in EPGServiceListFilter
			 * object
			 */
			epgSerfitForOtherNetwork
					.setDVBServiceTypeMask(EnhancedServiceFilter.SVC_TYPE_ALL_MASK);
			epgSerfitForOtherNetwork
					.setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_OTHER_NETWORK);
			epgSerfitForOtherNetwork
					.setListType(EPGServiceListFilter.LIST_TYPE_AUTO);
			epgSerfitForOtherNetwork
					.setOtherNetworkServiceListSource(EPGServiceListFilter.OTHER_NETWORK_SERVICE_LIST_SOURCE_STORED);

			compSerfit.add(epgSerfitForBAT);
			compSerfit.add(epgSerfitForOtherNetwork);

			// getting EpgServiceList using getEPGServiceList() API
			epgSerList = factory.getEPGServiceList(compSerfit);

		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException in getCurrentEvent() : "
					+ e.getMessageId());
		} catch (ObjectNotCreatedException e) {
			TestLog.info("ObjectNotCreatedException in getCurrentEvent() : "
					+ e.getMessage());
		}

		TestLog.info("getEpgServiceList() end");

		return epgSerList;
	}

	public void unInit() {
		TestLog.info("CARegionBlackout_027_GetLinkageServiceWithEITAndDifferentLinkageTypes : unInit() start");

		if (status) {
			TestLog.info("Expected test case output is acheived");
			setResult(PASS);
		} else {
			TestLog.info("getLinkageServices FAILS to return services");
			setResult(FAIL);
		}

		serviceList = null;
		dvbserviceLocator = null;
		linkageReqInfo = null;
		serviceSelector = null;
		tcp = null;
		siManager = null;
	}

}
