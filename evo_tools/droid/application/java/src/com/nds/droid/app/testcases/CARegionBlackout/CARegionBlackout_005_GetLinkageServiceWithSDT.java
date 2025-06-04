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
 *  File Name           	:  CARegionBlackout_005_getLinkageServiceWithSDT.java
 *  Description				:  To get linkage service with table identifier SDT.
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.CARegionBlackout;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.SIManager;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.LinkageService;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.si.SITableIdentifiers;

/**
 * Get linkage services with proper input values Steps: 1. Get the
 * DVBServiceLocator first and assign it to linkageRequestInfo 2.
 * getLinkageServices with SDT_TABLE_ID table identifier and service locator as
 * part of linkageRequestInfo. 3. If proper linkageServices are received then
 * test case passes
 */

public class CARegionBlackout_005_GetLinkageServiceWithSDT extends TestCase {

	boolean status;
	int servIndx;
	SIManager siManager;
	TestCaseParam tcp;
	ServiceList serviceList;
	ServiceLocator serviceLocator;
	ServiceSelector serviceSelector;
	LinkageService linkageServices[];
	private int linkageType = 0xEE; 		// CA replacement service
	DVBServiceLocator linkageReqInfo;
	DVBServiceLocator dvbserviceLocator;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("CARegionBlackout_005_GetLinkageServiceWithSDT : init() start");

		tcp = param;
		siManager = SIManager.getInstance();
		serviceSelector = new ServiceSelector();

		return true;
	}

	public void execute() {
		TestLog.info("CARegionBlackout_005_GetLinkageServiceWithSDT : execute() start");

		// get service list
		serviceList = serviceSelector.getServiceList();

		try {
			servIndx = serviceList.findService(ParameterExtractor.getIntParamValue(tcp, "SERVICE"));
			linkageReqInfo = (DVBServiceLocator) serviceList.getServiceLocatorAt(servIndx);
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
			// get LinkageServices for SDT table
			linkageServices = siManager.getLinkageServices(linkageReqInfo,
					SITableIdentifiers.SDT_TABLE_ID, linkageType);
			if (linkageServices.length > 0) {
				TestLog.info("getLinkageServices returns one or more services");

				serviceLocator = (ServiceLocator) linkageServices[0].getLocator();
				dvbserviceLocator = (DVBServiceLocator) serviceLocator;
				TestLog.info("linkageService: service_id "
						+ dvbserviceLocator.getServiceId() + "nw_id "
						+ dvbserviceLocator.getOriginalNetworkId() + "ts_id "
						+ dvbserviceLocator.getTransportStreamId());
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
		TestLog.info("CARegionBlackout_005_GetLinkageServiceWithSDT : unInit() start");

		if (status) {
			TestLog.info("Expected test case out put is acheived");
			setResult(PASS);
		} else {
			TestLog.info("getLinkageServices FAILS to return services");
			setResult(FAIL);
		}

	}

}
