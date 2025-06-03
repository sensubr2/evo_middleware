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
 *  File Name           :  SerInfo_002_RetrieveBootupSerwithInvalidParam.java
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

//Test to retrieve service collection on bootup with invalid filter
/**
 * Test to retrieve bootup service steps:- set all the required filterwith
 * invalid parameter and add it to composite filter Using serviceList factory
 * get the epg service list with the help of composite service filter.
 * 
 * If services have acquired(epgservice list size should be equal to zero) and
 * no any exception occured pass the test case else fail the test case
 * 
 */
public class SerInfo_002_RetrieveBootupSerwithInvalidParam extends TestCase {

	private String testcaseName = " SerInfo_002_RetrieveBootupSerwithInvalidParam ";
	private boolean exceptionCaught = false;

	private ServiceListFactory serviceListFactory;
	private CompositeServiceFilter compositeServiceFilter;
	private EPGServiceList epgServiceList;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(testcaseName + "init start");
		EPGServiceListFilter[] serviceFilter = new EPGServiceListFilter[2];
		serviceFilter[0] = (EPGServiceListFilter) EPGServiceListFilter
				.getEPGServiceListFilter();
		TestLog.debug(testcaseName + ", serviceFilter is got");
		compositeServiceFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		try {
			serviceFilter[0]
					.setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_BROADCASTER_NETWORK);
			// invalid value in setDVBServiceTypeMask
			serviceFilter[0].setDVBServiceTypeMask(-20);
			serviceFilter[0].setServiceFilterEndChannelNumber(ServiceInformationSuite.END_CHANNEL_NUMBER);
			//invalid value
			serviceFilter[0].setEPGInfoBits((byte) 7);
			compositeServiceFilter.add(serviceFilter[0]);

			serviceFilter[1] = (EPGServiceListFilter) EPGServiceListFilter
					.getEPGServiceListFilter();
			serviceFilter[1]
					.setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_OTHER_NETWORK);
			//invalid value
			serviceFilter[1].setDVBServiceTypeMask(300);
			serviceFilter[1]
					.setOtherNetworkServiceListSource(EnhancedServiceFilter.OTHER_NETWORK_SERVICE_LIST_SOURCE_STORED);
			serviceFilter[1].setEPGInfoBits((byte) 0);
			compositeServiceFilter.add(serviceFilter[1]);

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
		TestLog.debug(testcaseName + "execute start");
		serviceListFactory = ServiceListFactory.getInstance();
		try {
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
			TestLog.debug(testcaseName + "execute ,"
					+ ", ObjectNotCreatedException is occured !!!!!");
			e.printStackTrace();
		} catch (InvalidServiceException e) {
			exceptionCaught = true;
			TestLog.debug(testcaseName + ", execute"
					+ ", InvalidServiceException is occured !!!!!");
			e.printStackTrace();
		}
	}

	public void unInit() {
		TestLog.debug(testcaseName + "uninit start");
		TestLog.debug(testcaseName + " validation starts");
		TestLog.debug(testcaseName + " epgServiceList.size() = "
				+ epgServiceList.size());
		TestLog.debug(testcaseName + " exceptionCaught = " + exceptionCaught);
		TestLog.debug(testcaseName + " validation ends");
		if ((epgServiceList.size() == 0) && (exceptionCaught == false)) {
			TestLog.debug(testcaseName + " Test will pass");
			setResult(PASS);
		} else {
			TestLog.debug(testcaseName + " Test fail now");
			setResult(FAIL);
		}
		if (epgServiceList != null) {
			epgServiceList.destroy();
			epgServiceList = null;
		}
		serviceListFactory = null;
		compositeServiceFilter = null;

	}

}
