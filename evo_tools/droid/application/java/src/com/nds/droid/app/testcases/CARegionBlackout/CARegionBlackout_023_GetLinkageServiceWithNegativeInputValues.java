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
 *  File Name           	:  CARegionBlackout_023_GetLinkageServiceWithNegativeInputValues.java
 *  Description				:  To get linkage service with negative input values
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.CARegionBlackout;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.si.SIManager;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.si.service.LinkageService;
import com.nds.epg.si.service.ServiceNotFoundException;

/**
 * Get linkage services with negative input values Steps: 1. getLinkageServices
 * with LinkageType and table type being negative values 2. If there is an
 * exception then test case passes
 */

public class CARegionBlackout_023_GetLinkageServiceWithNegativeInputValues extends TestCase {

	boolean status;
	SIManager siManager;
	TestCaseParam tcp;
	ServiceSelector serviceSelector;
	LinkageService linkageServices[];
	private int linkageType = -2; // deliberate negative value
	private int tableType = -2; // deliberate negative value
	Integer linkageReqInfo = new Integer(01); // Nw ID -01

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("CARegionBlackout_023_GetLinkageServiceWithNegativeInputValues : init() start");

		tcp = param;
		siManager = SIManager.getInstance();
		serviceSelector = new ServiceSelector();

		return true;
	}

	public void execute() {
		TestLog.info("CARegionBlackout_023_GetLinkageServiceWithNegativeInputValues : execute() start");

		try {
			// get LinkageServices for table
			linkageServices = siManager.getLinkageServices(linkageReqInfo,
					tableType, linkageType);

			if (linkageServices.length > 0) {
				TestLog
						.info("getLinkageServices returns one or more services, which is unexpected");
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
		TestLog.info("CARegionBlackout_023_GetLinkageServiceWithNegativeInputValues : unInit() start");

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
