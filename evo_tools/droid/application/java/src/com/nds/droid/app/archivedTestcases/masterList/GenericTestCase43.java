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
 *  File Name               :   GenericTestCase43.java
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
import com.nds.epg.si.service.DVBService;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/**
 * Add a service to Blocked list using master list
 * 
 * @author prathikr
 * 
 */
public class GenericTestCase43 extends TestCase {

	private ServiceListHelper serviceListHelper = new ServiceListHelper();

	private boolean errorConditionReached;

	private EPGServiceList availableDigitalServiceList;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			serviceListHelper.removeAllBlockedServices();
			availableDigitalServiceList = serviceListHelper
					.getDigitalTvServiceList();
			if (availableDigitalServiceList.size() == 0) {
				TestLog
						.debug("[GenericTestCase43] [init] Not enough services to perform the operation");
				errorConditionReached = true;
			}
		} catch (InvalidParameterException e) {
			TestLog.info("Err: InvalidParameterException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} catch (ObjectNotCreatedException e) {
			TestLog.info("Err: ObjectNotCreatedException" + e.getMessage());
			setResult(FAIL);

		} catch (PersistentStoreException e) {
			TestLog.info("Err: PersistentStoreException" + e.getMessage());
			setResult(FAIL);

		}
		return !errorConditionReached;
	}

	public void execute() {
		DVBService DVBServiceToBeAdded = (DVBService) availableDigitalServiceList
				.listIterator().next();
		try {
			EPGServiceList initalBlockedServiceList = serviceListHelper
					.getBlockedServiceList();

			int intialBlockedSize = initalBlockedServiceList.size();
			TestLog
					.debug("[GenericTestCase43] [execute] Inital size of the list"
							+ intialBlockedSize);
			serviceListHelper.addServiceToBlockedList(DVBServiceToBeAdded);
			EPGServiceList blockedListAfterAddition = serviceListHelper
					.getBlockedServiceList();
			int blockedListCountAfterAddition = blockedListAfterAddition.size();

			if (blockedListCountAfterAddition == intialBlockedSize + 1) {
				setResult(PASS);
				stall(10 * 1000);
			} else {
				TestLog
						.debug("[GenericTestCase43] [execute] Failed to add service to favorite list favoriteListCountAfterAddition"
								+ blockedListCountAfterAddition
								+ "Before addition" + intialBlockedSize);
			}
		} catch (InvalidParameterException e) {
			TestLog.info("Err: InvalidParameterException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} catch (ObjectNotCreatedException e) {
			TestLog.info("Err: ObjectNotCreatedException" + e.getMessage());
			setResult(FAIL);

		} catch (PersistentStoreException e) {
			TestLog.info("Err: PersistentStoreException" + e.getMessage());
			setResult(FAIL);

		}

	}

	public void unInit() {
		try {
			availableDigitalServiceList.destroy();
			serviceListHelper.removeAllBlockedServices();
			TestLog.debug("[GenericTestCase43] [unInit] Final size of the list"
					+ serviceListHelper.getBlockedServiceList().size());
		} catch (InvalidParameterException e) {
			TestLog.info("Err: InvalidParameterException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} catch (ObjectNotCreatedException e) {
			TestLog.info("Err: ObjectNotCreatedException" + e.getMessage());
			setResult(FAIL);

		} catch (PersistentStoreException e) {
			TestLog.info("Err: PersistentStoreException" + e.getMessage());
			setResult(FAIL);

		}
	}
}
