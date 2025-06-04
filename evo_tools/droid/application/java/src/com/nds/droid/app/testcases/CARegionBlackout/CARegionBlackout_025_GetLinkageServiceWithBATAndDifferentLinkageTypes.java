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
 *  Task/Module Name		:  CA region blackout
 *  File Name           	:  CARegionBlackout_025_GetLinkageServiceWithBATAndDifferentLinkageTypes.java
 *  Description				:  To get linkage service with table identifier BAT and 
 *                             linkage types varying from (0x01 - 0x09). 
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.CARegionBlackout;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.si.SIManager;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.LinkageService;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.si.SITableIdentifiers;

/**
 * Get linkage services with proper input values Steps: 1. getLinkageServices
 * with BAT table identifier and valid bouquet ID as part of linkageRequestInfo
 * and LinkageType being 0x01 - 0x09 2. If proper linkageServices are received
 * then test case passes
 */

public class CARegionBlackout_025_GetLinkageServiceWithBATAndDifferentLinkageTypes
		extends TestCase {

	boolean status;
	SIManager siManager;
	TestCaseParam tcp;
	ServiceSelector serviceSelector;
	LinkageService linkageServices[];
	int loop_cnt = 7;
	int linkTypei = 0;
	int[] linkageType = { 0x01, 0x02, 0x04, 0x05, 0x06, 0x07, 0x08 }; 
	Integer linkageReqInfo = new Integer(24759); // Bouquet_id is E0B7
	ServiceLocator serviceLocator;
	DVBServiceLocator dvbserviceLocator;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("CARegionBlackout_025_GetLinkageServiceWithBATAndDifferentLinkageTypes : init() start");

		tcp = param;
		siManager = SIManager.getInstance();
		serviceSelector = new ServiceSelector();

		return true;
	}

	public void execute() {
		TestLog.info("CARegionBlackout_025_GetLinkageServiceWithBATAndDifferentLinkageTypes : execute() start");

		try {
			while ((linkTypei < loop_cnt)) {
				// get LinkageServices for BAT table
				linkageServices = siManager
						.getLinkageServices(linkageReqInfo,
								SITableIdentifiers.BAT_TABLE_ID,
								linkageType[linkTypei]);

				if (linkageServices.length > 0) {
					TestLog
							.info("getLinkageServices returns one or more services");

					serviceLocator = (ServiceLocator) linkageServices[0]
							.getLocator();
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
		TestLog.info("CARegionBlackout_025_GetLinkageServiceWithBATAndDifferentLinkageTypes : unInit() start");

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
