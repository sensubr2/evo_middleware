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
 *  File Name           	:  CARegionBlackout_020_GetLinkageServiceWithBATAndNWID.java
 *  Description				:  To get linkage service with BAT table type and 
 *                             linkage object filled with Network ID.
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
import com.nds.epg.si.SITableIdentifiers;

/**
 * Get linkage services with BAT table and linkage object Steps: 1.
 * getLinkageServices with BAT table but linkage object filled with Network ID
 * 2. If there is an exception then test case passes
 */

public class CARegionBlackout_020_GetLinkageServiceWithBATAndNWID extends
		TestCase {

	boolean status;
	SIManager siManager;
	TestCaseParam tcp;
	ServiceSelector serviceSelector;
	LinkageService linkageServices[];
	private int linkageType = 0xEE; // CA replacement service
	Integer linkageReqInfo = new Integer(01); // NW_ID is 01

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("CARegionBlackout_020_GetLinkageServiceWithBATAndNWID : init() start");

		tcp = param;
		siManager = SIManager.getInstance();
		serviceSelector = new ServiceSelector();

		return true;
	}

	public void execute() {
		TestLog.info("CARegionBlackout_020_GetLinkageServiceWithBATAndNWID : execute() start");

		try {
			// get LinkageServices for BAT table
			linkageServices = siManager.getLinkageServices(linkageReqInfo,
					SITableIdentifiers.BAT_TABLE_ID, linkageType);

			if (linkageServices.length > 0) {
				TestLog.info("getLinkageServices returns one or more services, which is unexpected");
			}
		} catch (ServiceNotFoundException e) {
			TestLog.info("ServiceNotFoundException");
			e.printStackTrace();
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException, expected behavior");
			e.printStackTrace();
		}

	}

	public void unInit() {
		TestLog.info("CARegionBlackout_020_GetLinkageServiceWithBATAndNWID : unInit() start");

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
