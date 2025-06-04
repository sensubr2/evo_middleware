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
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   com.nds.droid.app.testcases.masterList
 *  File Name               :   GenericTestCase38.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.masterList;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EPGServiceList;

/**
 * Validate the availability of the services in the service list
 * 
 * @author prathikr
 * 
 */
public class GenericTestCase38 extends TestCase {

	private EPGServiceList serviceListWithAllservices;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("[GenericTestCase38] [init] ");
		return true;
	}

	public void execute() {

		ServiceListHelper serviceListHelper = new ServiceListHelper();
		try {
			serviceListWithAllservices = serviceListHelper
					.getServiceListWithAllServices();
			int sizeOfTheList = serviceListWithAllservices.size();
			if (sizeOfTheList > 0) {
				TestLog.debug("[GenericTestCase38] [execute] All services size"
						+ sizeOfTheList);
				setResult(PASS);
			} else {
				TestLog
						.debug("[GenericTestCase38] [execute] No service present in the stream please check the signal");
				setResult(FAIL);
			}

		} catch (InvalidParameterException e) {
			TestLog.info("Err: InvalidParameterException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);
		} catch (ObjectNotCreatedException e) {
			TestLog.info("Err: ObjectNotCreatedException" + e.getMessage());
			setResult(FAIL);
		}

	}

	public void unInit() {
		serviceListWithAllservices.destroy();
		TestLog.debug("[GenericTestCase38] [unInit] ");
	}

}
