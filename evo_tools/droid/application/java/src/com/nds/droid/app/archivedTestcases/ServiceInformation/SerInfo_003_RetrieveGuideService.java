/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Service/Droid
 *  Task/Module Name    :  Service Information
 *  File Name           :  SerInfo_003_RetrieveGuideService.java
 *  Author              :  Ajayk
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.ServiceInformation;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.EnhancedServiceFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;

/**
 * Test to retrive the service in Guide launch steps:- set all the filters with
 * correct parameter. Add it to composite service filter. using service list
 * factory get epg service list if epgserviceList is greater than 0 and no any
 * exception occured pass the test case else fail.
 * 
 */
public class SerInfo_003_RetrieveGuideService extends TestCase {
	private String testcaseName = " SerInfo_003_RetrieveGuideService ";
	private boolean exceptionCaught = false;

	private ServiceListFactory serviceListFactory;
	private CompositeServiceFilter compositeServiceFilter;
	private EPGServiceList epgServiceList;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug(testcaseName + "init start");
		EPGServiceListFilter[] serviceFilter = new EPGServiceListFilter[1];
		serviceFilter[0] = (EPGServiceListFilter) EPGServiceListFilter
				.getEPGServiceListFilter();
		compositeServiceFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		try {
			serviceFilter[0]
					.setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_BROADCASTER_NETWORK);
			serviceFilter[0].setDVBServiceTypeMask(ServiceInformationSuite.DVB_SERVICE_GUIDE_MASK);
			serviceFilter[0].setServiceFilterEndChannelNumber(ServiceInformationSuite.END_CHANNEL_NUMBER);
			compositeServiceFilter.add(serviceFilter[0]);
			TestLog.debug(testcaseName + ", compositeServiceFilter is added");
		} catch (InvalidParameterException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName
					+ "InvalidParameterException ocured !! id= "
					+ e.getMessageId());
			e.printStackTrace();
		}
		TestLog.debug(testcaseName + "init ends");
		return true;
	}

	public void execute() {
		TestLog.debug(testcaseName + "execute starts");
		try {
			serviceListFactory = ServiceListFactory.getInstance();
			epgServiceList = serviceListFactory
					.getEPGServiceList(compositeServiceFilter);
			TestLog.debug(testcaseName + " EpgServiceList size = " + epgServiceList.size());

			for (int index = 0; index < epgServiceList.size(); index++) {
				Service service = (Service) epgServiceList.get(index);
				TestLog.debug(testcaseName + " service at index [" + index
						+ "] = " + service.getServiceName());
			}
		} catch (ObjectNotCreatedException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName
					+ "InvalidParameterException ocured !! id= ");
			e.printStackTrace();
		} catch (InvalidServiceException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName
					+ "InvalidParameterException ocured !! id= ");
			e.printStackTrace();
		}
		TestLog.debug(testcaseName + " validation starts");
		TestLog.debug(testcaseName + " epgServiceList.size() = "
				+ epgServiceList.size());
		TestLog.debug(testcaseName + " exceptionCaught = " + exceptionCaught);
		TestLog.debug(testcaseName + " validation ends");
		if ((epgServiceList.size() > 0) && (exceptionCaught == false)) {
			TestLog.debug(testcaseName + " Test will pass");
			setResult(PASS);
		} else {
			TestLog.debug(testcaseName + " Test will Fail now");
			setResult(FAIL);
		}
		TestLog.debug(testcaseName + "execute ends");
	}

	public void unInit() {
		TestLog.debug(testcaseName + "uninit starts");
		if (epgServiceList != null) {
			epgServiceList.destroy();
			epgServiceList = null;
		}
		serviceListFactory = null;
		compositeServiceFilter = null;
		TestLog.debug(testcaseName + "uninit ends");

	}

}
