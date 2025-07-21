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
 *  File Name           	:  CARegionBlackout_007_GetLinkageServiceWithNITAndLinkageType01.java
 *  Description				:  To get linkage service with table identifier NIT and 
 *                             linkage type being Information service (0x01). 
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
 * with NIT table identifier and valid network ID as part of linkageRequestInfo
 * and LinkageType being 0x01 2. If proper linkageServices are received then
 * test case passes
 * NOTE: This TC runs with sequencing by getting different linkageType from .xml
 * 		 in every iteration
 */

public class CARegionBlackout_007_GetLinkageServiceWithNITAndLinkageType01
		extends TestCase {

	boolean status;
	SIManager siManager;
	TestCaseParam tcp;
	ServiceSelector serviceSelector;
	LinkageService linkageServices[];
	private int linkageType;
	Integer linkageReqInfo = new Integer(01); // NW_ID is 01
	ServiceLocator serviceLocator;
	DVBServiceLocator dvbserviceLocator;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("CARegionBlackout_007_GetLinkageServiceWithNITAndLinkageType01 : init() start");

		tcp = param;
		siManager = SIManager.getInstance();
		serviceSelector = new ServiceSelector();

		return true;
	}

	public void execute() {
		TestLog.info("CARegionBlackout_007_GetLinkageServiceWithNITAndLinkageType01 : execute() start");

		// getting linkage type from .xml file
		linkageType = ParameterExtractor.getIntParamValue(tcp, "LINKAGE_TYPE", 16);

		try {
			// get LinkageServices for NIT table
			linkageServices = siManager.getLinkageServices(linkageReqInfo,
					SITableIdentifiers.NIT_TABLE_ID, linkageType);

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
		TestLog.info("CARegionBlackout_007_GetLinkageServiceWithNITAndLinkageType01 : unInit() start");

		if (status) {
			TestLog.info("Expected test case output is acheived");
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
