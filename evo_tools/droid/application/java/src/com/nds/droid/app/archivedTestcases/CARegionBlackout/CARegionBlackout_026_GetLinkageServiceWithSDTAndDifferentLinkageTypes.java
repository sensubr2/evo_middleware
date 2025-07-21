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
 *  File Name           	:  CARegionBlackout_026_GetLinkageServiceWithSDTAndDifferentLinkageTypes.java
 *  Description				:  To get linkage service with table identifier SDT and 
 *                             linkage types varying from (0x01 - 0x08). 
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.CARegionBlackout;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.epg.si.SIManager;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.LinkageService;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.si.SITableIdentifiers;

/**
 * Get linkage services with proper input values Steps: 1. getLinkageServices
 * with SDT table identifier and valid service_locator as part of
 * linkageRequestInfo and LinkageType varying from 0x01 - 0x09 2. If proper
 * linkageServices are received then test case passes
 */

public class CARegionBlackout_026_GetLinkageServiceWithSDTAndDifferentLinkageTypes
		extends TestCase {

	boolean status;
	int servIndx;
	SIManager siManager;
	TestCaseParam tcp;
	ServiceList serviceList;
	ServiceLocator serviceLocator;
	ServiceSelector serviceSelector;
	LinkageService linkageServices[];
	int loop_cnt = 7;
	int linkTypei = 0;
	int[] linkageType = { 0x01, 0x02, 0x04, 0x05, 0x06, 0x07, 0x08}; 
	DVBServiceLocator linkageReqInfo;
	DVBServiceLocator dvbserviceLocator;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("CARegionBlackout_026_GetLinkageServiceWithSDTAndDifferentLinkageTypes : init() start");

		tcp = param;
		siManager = SIManager.getInstance();
		serviceSelector = new ServiceSelector();

		return true;
	}

	public void execute() {
		TestLog.info("CARegionBlackout_026_GetLinkageServiceWithSDTAndDifferentLinkageTypes : execute() start");

		// get service list
		serviceList = serviceSelector.getServiceList();

		try {
			servIndx = serviceList.findService(ParameterExtractor.getIntParamValue(tcp, "SERVICE"));
			TestLog.info("servIndx " + servIndx);
			linkageReqInfo = (DVBServiceLocator) serviceList
					.getServiceLocatorAt(servIndx);

			TestLog.info("linkageReqInfo = " + linkageReqInfo.getServiceId()
					+ " networkId=" + linkageReqInfo.getOriginalNetworkId()
					+ " TransportStreamId="
					+ linkageReqInfo.getTransportStreamId());
		} catch (ServiceNotFoundException e1) {
			TestLog.info("ServiceNotFoundException");
			e1.printStackTrace();
		} catch (IndexOutOfBoundsException e) {
			TestLog.info("IndexOutOfBoundsException");
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.info("InvalidParameterException");
			e.printStackTrace();
		}

		try {
			while ((linkTypei < loop_cnt)) {
				// get LinkageServices for SDT table
				linkageServices = siManager
						.getLinkageServices(linkageReqInfo,
								SITableIdentifiers.SDT_TABLE_ID,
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

	public void unInit() {
		TestLog.info("CARegionBlackout_026_GetLinkageServiceWithSDTAndDifferentLinkageTypes : unInit() start");

		if (status) {
			TestLog.info("Expected test case output is acheived");
			setResult(PASS);
		} else {
			TestLog.info("getLinkageServices FAILS to return services");
			setResult(FAIL);
		}
		
		linkageReqInfo = null;
		serviceSelector = null;
		tcp = null;
		siManager = null;

	}

}
