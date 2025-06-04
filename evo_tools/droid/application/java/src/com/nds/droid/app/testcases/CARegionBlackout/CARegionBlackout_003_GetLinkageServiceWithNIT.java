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
 *  File Name           	:  CARegionBlackout_003_getLinkageServiceWithNIT.java
 *  Description				:  To get linkage service with table identifier NIT.
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.CARegionBlackout;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.si.SIManager;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.LinkageService;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.si.SITableIdentifiers;

/**
 * Get linkage services with proper input values Steps: 1. getLinkageServices
 * with NIT table identifier and Network ID as part of linkageRequestInfo. 2. If
 * proper linkageServices are received then test case passes
 */

public class CARegionBlackout_003_GetLinkageServiceWithNIT extends TestCase {

	boolean status;
	SIManager siManager;
	TestCaseParam tcp;
	ServiceSelector serviceSelector;
	LinkageService linkageServices[];
	private int linkageType; 					// CA replacement service
	Integer linkageReqInfo = new Integer(01); 	// NW_ID is 01
	ServiceLocator serviceLocator;
	DVBServiceLocator dvbserviceLocator;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("CARegionBlackout_003_GetLinkageServiceWithNIT : init() start");

		tcp = param;
		siManager = SIManager.getInstance();
		serviceSelector = new ServiceSelector();

		return true;
	}

	public void execute() {
		TestLog.info("CARegionBlackout_003_GetLinkageServiceWithNIT : execute() start");

		try {
			// getting linkage type from .xml file
			linkageType = ParameterExtractor.getIntParamValue(tcp, "LINKAGE_TYPE", 16);

			TestLog.info(" value "
					+ ParameterExtractor.getIntParamValue(tcp, "LINKAGE_TYPE",16));
		} catch (Exception e) {
			TestLog.info("Exception e = " + e.getMessage());
		}

		try {
			// get LinkageServices for NIT table
			linkageServices = siManager.getLinkageServices(linkageReqInfo,
					SITableIdentifiers.NIT_TABLE_ID, linkageType);

			if (linkageServices.length > 0) {
				TestLog.info("getLinkageServices returns one or more services lenght "
								+ linkageServices.length);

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
		TestLog.info("CARegionBlackout_003_GetLinkageServiceWithNIT : unInit() start");

		if (status) {
			TestLog.info("Expected test case out put is acheived");
			setResult(PASS);
		} else {
			TestLog.info("getLinkageServices FAILS to return services");
			setResult(FAIL);
		}

		serviceLocator = null;
		dvbserviceLocator = null;
		serviceSelector = null;
		tcp = null;
		siManager = null;
	}

}
