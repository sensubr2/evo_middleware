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
 *  File Name           	:  CARegionBlackout_019_GetLinkageServiceWithNITAndServiceLoc.java
 *  Description				:  To get linkage service with NIT table type and 
 *                             linkage object filled with Service locator.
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
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.si.SITableIdentifiers;

/**
 * Get linkage services with NIT table and linkage object Steps: 1.
 * getLinkageServices with NIT table but linkage object filled with service
 * locator 2. If there is an exception then test case passes
 */

public class CARegionBlackout_019_GetLinkageServiceWithNITAndServiceLoc extends
		TestCase {

	boolean status;
	int servIndx;
	SIManager siManager;
	ServiceList serviceList;
	TestCaseParam tcp;
	ServiceSelector serviceSelector;
	LinkageService linkageServices[];
	private int linkageType = 0xEE; // CA replacement service
	DVBServiceLocator linkageReqInfo = null; 
	DVBServiceLocator linkageReqInfo1 = null;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("CARegionBlackout_019_GetLinkageServiceWithNITAndServiceLoc : init() start");

		tcp = param;
		siManager = SIManager.getInstance();
		serviceSelector = new ServiceSelector();

		return true;
	}

	public void execute() {
		TestLog.info("CARegionBlackout_019_GetLinkageServiceWithNITAndServiceLoc : execute() start");

		// get Service List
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
			// get LinkageServices for NIT table
			linkageServices = siManager.getLinkageServices(linkageReqInfo,
					SITableIdentifiers.NIT_TABLE_ID, linkageType);

			if (linkageServices.length > 0) {
				TestLog.info("getLinkageServices returns one or more services, which is unexpected");
			}
		} catch (ServiceNotFoundException e) {
			TestLog.info("ServiceNotFoundException");
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException, expected behavior");
			e.printStackTrace();
			status = true;
		}

	}

	public void unInit() {
		TestLog.info("CARegionBlackout_019_GetLinkageServiceWithNITAndServiceLoc : unInit() start");

		if (status) {
			TestLog.info("Expected test case output is acheived");
			setResult(PASS);
		} else {
			TestLog.info("getLinkageServices FAILS to return services");
			setResult(FAIL);
		}

		serviceSelector = null;
		tcp = null;
		siManager = null;
	}

}
