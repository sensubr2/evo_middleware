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
 *  File Name               :   GenericTestCase42.java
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
 * Add a service to favorite list using master list
 * 
 * @author prathikr
 * 
 */
public class GenericTestCase42 extends TestCase {

	private ServiceListHelper serviceListHelper = new ServiceListHelper();

	private boolean errorConditionReached;

	private EPGServiceList availableDigitalServiceList;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			availableDigitalServiceList = serviceListHelper
					.getDigitalTvServiceList();
			if (availableDigitalServiceList.size() == 0) {
				TestLog
						.debug("[GenericTestCase42] [init] Not enough services to perform the operation");
				errorConditionReached = true;
			}
		} catch (InvalidParameterException e) {
			TestLog.info("Err: InvalidParameterException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} catch (ObjectNotCreatedException e) {
			TestLog.info("Err: ObjectNotCreatedException" + e.getMessage());
			setResult(FAIL);

		}
		return !errorConditionReached;
	}

	public void execute() {
		DVBService DVBServiceToBeAdded = (DVBService) availableDigitalServiceList
				.listIterator().next();
		try {
			EPGServiceList initalFavoriteServiceList = serviceListHelper
					.getFavoriteServiceList();

			int intialFavoriteSize = initalFavoriteServiceList.size();
			TestLog
					.debug("[GenericTestCase42] [execute] Inital size of the list"
							+ intialFavoriteSize);
			serviceListHelper.addServiceToFavoriteList(DVBServiceToBeAdded);
			EPGServiceList favoriteListAfterAddition = serviceListHelper
					.getFavoriteServiceList();
			int favoriteListCountAfterAddition = favoriteListAfterAddition
					.size();

			if (favoriteListCountAfterAddition == intialFavoriteSize + 1) {
				setResult(PASS);

				stall(10 * 1000);
			} else {
				TestLog
						.debug("[GenericTestCase42] [execute] Failed to add service to favorite list favoriteListCountAfterAddition"
								+ favoriteListCountAfterAddition
								+ "Before addition" + intialFavoriteSize);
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
			serviceListHelper.removeAllFavorites();
			TestLog.debug("[GenericTestCase42] [unInit] Final size of the list"
					+ serviceListHelper.getFavoriteServiceList().size());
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
