/*****************************************************************************
 *  
 *	Copyright (c) 2025  : Synamedia Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  ServiceGenre
 *  File Name           :  ServiceGenreSuite.java
 *  Author              :  Basavant         
 *****************************************************************************/

package com.nds.droid.app.testcases.ServiceGenre;

import java.io.IOException;

import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.servicequery.EnhancedServiceFilter;

public class ServiceGenreSuite extends Suite {

	private String suiteName = " ServiceGenreSuite ";
	public static int CATEGORY_HAVING_EMPTY_SERVICE_LIST = 0;
	public static int CATEGORY_HAVING_VALID_SERVICE_LIST = 0;
	public static int MAIN_GENRE = 0;
	public static int SUB_GENRE = 0;
	//public static final int DVB_SERVICE_GUIDE_MASK = -8763;
	public static final int DVB_SERVICE_GUIDE_MASK = EnhancedServiceFilter.SVC_TYPE_ALL_MASK;
	public static final int END_CHANNEL_NUMBER = 5999;
	public static String iso639Lang;

	public void init(TestCaseParam param) {
		try {
			TestLog.debug("inside init of event Suite");

			DroidConfig drcfg = new DroidConfig();

			drcfg.openDroidCfgFile();

			CATEGORY_HAVING_EMPTY_SERVICE_LIST = drcfg.getInteger(
					"SERVICE_GENRE", "EMPTY_SERVICE_GENRE");
			CATEGORY_HAVING_VALID_SERVICE_LIST = drcfg.getInteger(
					"SERVICE_GENRE", "VALID_SERVICE_GENRE");
			MAIN_GENRE = drcfg.getInteger(
					"SERVICE_GENRE", "MAIN_GENRE");
			SUB_GENRE = drcfg.getInteger(
					"SERVICE_GENRE", "SUB_GENRE");
			iso639Lang = drcfg.getString("SERVICE_GENRE", "ISO639LANG");
			TestLog.debug(suiteName + " CATEGORY_HAVING_EMPTY_SERVICE_LIST = "
					+ CATEGORY_HAVING_EMPTY_SERVICE_LIST);
			TestLog.debug(suiteName + " CATEGORY_HAVING_VALID_SERVICE_LIST = "
					+ CATEGORY_HAVING_VALID_SERVICE_LIST);
			TestLog.debug(suiteName + " MAIN_GENRE = "+ MAIN_GENRE);
			drcfg.closeFile();

			TestLog.debug(suiteName + " file closed successfully");
		} catch (IOException e) {
			TestLog.debug(suiteName
					+ "ObjectNotCreatedException ocured !! id= "
					+ e.getMessage());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.debug(suiteName
					+ "ObjectNotCreatedException ocured !! id= "
					+ e.getMessage());
			e.printStackTrace();
		}
		stall(20000);
	}

	public void unInit() {
		TestLog.debug("" + suiteName + "inside uninit of event suite");
	}
}
