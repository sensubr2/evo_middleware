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
 *  File Name               :   GenericTestCase44.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.masterList;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/**
 * Added favorite should be retained after coming back from standby
 * 
 * @author prathikr
 * 
 */
public class GenericTestCase44 extends TestCase {

	ServiceListHelper serviceListHelper = new ServiceListHelper();
	private EPGServiceList availableDigitalServices;
	private SystemManager systemManager = SystemManager.getInstance();
	private StreamManager streamManager = StreamManager.getInstance();

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean errorConditionReached = true;
		try {
			availableDigitalServices = serviceListHelper
					.getDigitalTvServiceList();
			errorConditionReached = availableDigitalServices.size() <= 0 ? true
					: false;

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
		DVBService serviceToBeAdded = (DVBService) availableDigitalServices
				.get(0);
		try {
			int initialFavoriteServiceListSize = serviceListHelper
					.getFavoriteServiceList().size();
			serviceListHelper.addServiceToFavoriteList(serviceToBeAdded);
			if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL) {
				TestLog.debug("Now STB in Normal Mode");
				Stream currentStream = streamManager.getStream();
				currentStream.stop();
				systemManager
						.setSTBOperatingMode(SystemManager.OPERATING_MODE_STANDBY);
				if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_STANDBY) {
					TestLog.debug("Now STB in StandBy Mode");
					systemManager
							.setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);

					if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL) {
						TestLog
								.debug("Now STB come back from StandBy mode to Normal Mode");
						if (serviceListHelper.getFavoriteServiceList().size() == initialFavoriteServiceListSize + 1) {
							setResult(PASS);
							new ServiceSelector().tuneToChannel(101);
							stall(2 * 1000);
						} else {
							TestLog
									.debug("[GenericTestCase44] [execute] Mismatch in the favorite list size after coming back from standby"
											+ serviceListHelper
													.getFavoriteServiceList()
													.size());
							setResult(FAIL);
						}
					}
				}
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

		} catch (StreamException e) {
			TestLog.info("Err: StreamException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} catch (IllegalArgumentException e) {
			TestLog.info("Err: IllegalArgumentException" + e.getMessage());
			setResult(FAIL);

		} catch (ServiceNotFoundException e) {
			TestLog.info("Err: ServiceNotFoundException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		} catch (InvalidLocatorException e) {
			TestLog.info("Err: InvalidLocatorException" + e.getMessage()
					+ e.getMessageId());
			setResult(FAIL);

		}
	}

	public void unInit() {
		try {
			availableDigitalServices.destroy();
			serviceListHelper.removeAllFavorites();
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
