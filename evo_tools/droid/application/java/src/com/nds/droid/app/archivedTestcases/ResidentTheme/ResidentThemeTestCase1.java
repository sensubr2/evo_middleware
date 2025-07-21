/* ***************************************************************************
 *  Created on Jan 4, 2010
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  Resident Theme
 *  File Name           :  ResidentThemeTestCase1.java
 *  Author              :  Gokula Krishnan
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.ResidentTheme;

import java.util.NoSuchElementException;

import com.nds.epg.ResPool.ResourceLoadListener;
import com.nds.epg.ResPool.ResourceManager;
import com.nds.epg.ResPool.ResourcePoolConstants;
import com.nds.epg.ResPool.ResourcePoolException;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;


/*TestCase Description - validating the string caption in base resource
 *
 * Note :  */

public class ResidentThemeTestCase1 extends TestCase {

    public boolean init(String id, TestCaseParam param) {
		TestLog.debug("DROID: init() Inside init ResidentThemeTestCase1... ");

		try {
			ResourceManager resManager = ResourceManager.getInstance();

			TestLog.debug("DROID: init() setting the link type....");
			resManager.setLinkType((byte) 1);

			TestLog.debug("DROID: init() Freeing the DU's string resource....");
			resManager.free(ResourcePoolConstants.RESOURCE_TYPE_DYNAMIC_UPDATES,
					ResourcePoolConstants.RESOURCE_POOL_LOCATION_FLASH,
					ResourcePoolConstants.RESOURCE_POOL_ID_STRINGS, (byte) 0);

			TestLog.debug("DROID: init() setting the link type....");
			resManager.setLinkType((byte) 1);

			TestLog.debug("DROID: init() Loading the Base Theme's string resource....");
			resManager.loadFlashResource(
					ResourcePoolConstants.RESOURCE_POOL_ID_STRINGS,
					"strings.bin", (byte) 0);

		} catch (ResourcePoolException e) {
			TestLog.debug("DROID: init() ResourcePoolException");
			e.printStackTrace();
		}
		return true;
    }

    public void execute() {
		TestLog.debug("DROID: execute() Inside execute ResidentThemeTestCase1... ");

		try {
			ResourceManager resManager = ResourceManager.getInstance();

			String strCaption = resManager.getStringResource(1000);
			TestLog.debug("DROID: execute() strCaption " +strCaption);

			if (strCaption.equals("Shows"))
			{
				setResult(PASS);
			}
			else
			{
				setResult(FAIL);
			}

		} catch (ResourcePoolException e) {
			TestLog.debug("DROID: execute() ResourcePoolException");
			e.printStackTrace();
		}
    }

    public void unInit() {
		TestLog.debug("DROID: unInit() Inside uninit ResidentThemeTestCase1... ");
		}
	}

