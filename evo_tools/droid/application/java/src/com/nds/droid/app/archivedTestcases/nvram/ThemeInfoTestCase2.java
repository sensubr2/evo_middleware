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
 *  Task/Module Name    :  Engine NVRAM
 *  File Name           :  ThemeInfoTestCase2.java
 *  Author              :  Gokula Krishnan
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.nvram;

import java.util.NoSuchElementException;

import com.nds.epg.girgit.GirgitManager;
import com.nds.epg.girgit.ThemeInfo;
import com.nds.epg.system.persistentstore.PersistentStoreException;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ReminderOperartion;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;


/*TestCase Description - validating the value of current theme id without commit
 *
 * Note :  */

public class ThemeInfoTestCase2 extends TestCase {

    public boolean init(String id, TestCaseParam param) {
		TestLog.debug("DROID: init() Inside init ThemeInfoTestCase2... ");

		try {
			ThemeInfo themeInfo = GirgitManager.getInstance().getThemeInfo();

			TestLog.debug("DROID: init() set the current theme ID....");
			themeInfo.setCurrentThemeID(0);

			TestLog.debug("DROID: init() Commit the current theme ID....");
			themeInfo.commit();

			TestLog.debug("DROID: init() change the current theme ID....");
			themeInfo.setCurrentThemeID(10);

			/* Do not commit the changes here */

		} catch (PersistentStoreException e) {
			TestLog.debug("DROID: init() PersistentStoreException");
			e.printStackTrace();
		}
		return true;
    }

    public void execute() {
		TestLog.debug("DROID: execute() Inside execute ThemeInfoTestCase2... ");

		try {
			ThemeInfo themeInfo = GirgitManager.getInstance().getThemeInfo();


			if( 0 == themeInfo.getCurrentThemeID())
			{
				setResult(PASS);
			}
			else
			{
				setResult(FAIL);
			}
		} catch (PersistentStoreException e) {
			TestLog.debug("DROID: execute() PersistentStoreException");
			e.printStackTrace();
		}
    }

    public void unInit() {
		TestLog.debug("DROID: unInit() Inside uninit ThemeInfoTestCase2... ");
	}
}

