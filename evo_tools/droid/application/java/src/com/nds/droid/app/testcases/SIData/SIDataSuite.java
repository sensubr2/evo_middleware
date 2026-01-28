/*****************************************************************************
 *  
Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *  Project Name        :  EVENT/Droid
 *  Task/Module Name    :  EVENT(PF and GUIDE)
 *  File Name           :  EventSuite.java
 *  Author              :  Ajayk         
 *****************************************************************************/

package com.nds.droid.app.testcases.SIData;

import java.io.IOException;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.DroidConfig;

public class SIDataSuite extends Suite {

	public static final int GET_MAX_NUMBER_OF_EVENT_FOR_PF_VALIDATION = 3;
	public static int max_PF_RETRIVAL_TIME = 0;
	public static int max_GUIDE_RETRIVAL_TIME = 0;
	public static int maxEventsToValidate = 0;
	public static int dvbService = 0;
	public static int ipService = 0;
	public static int radioService = 0;
	public static int hybridService = 0;
	public static int eventStartDay = 0;
	public static int eventEndDay = 0;
	public static int day_1 = 0;
	public static int day_2 = 0;
	public static int day_3 = 0;
	public static int day_4 = 0;
	public static int day_5 = 0;
	public static int day_6 = 0;
	public static int day_7 = 0;
	public static int day_8 = 0;
	public static int numberOfDays = 0;
	private String suiteName = " SIDataSuite ";

	public void init(TestCaseParam param) {

		TestLog.debug("inside init of event Suite");
		/* read project specific cfg params from droid.cfg file */
		readDroidCfgParam();
		/* here we are waiting to acquire all the parameter from droid.cfg file*/
		stall(5000);
	}

	private void readDroidCfgParam() {
		DroidConfig droidConfig = new DroidConfig();
		try {
			int status = droidConfig.openDroidCfgFile();
			TestLog.debug(suiteName + " opening  status = " + status);

			max_PF_RETRIVAL_TIME = droidConfig.getInteger("SIDATA",
					"MAX_PF_TIME");
			max_GUIDE_RETRIVAL_TIME = droidConfig.getInteger("SIDATA",
					"MAX_GUIDE_TIME");
			maxEventsToValidate = droidConfig.getInteger("SIDATA",
					"MAX_EVENTS_TO_VALIDATE");
			dvbService = droidConfig.getInteger("SIDATA", "DVB_SERVICE");
			ipService = droidConfig.getInteger("SIDATA", "IP_SERVICE");
			radioService = droidConfig.getInteger("SIDATA", "RADIO_SERVICE");
			hybridService = droidConfig.getInteger("SIDATA", "HYBRID_SERVICE");
			eventStartDay = droidConfig.getInteger("SIDATA", "EVENT_START_DAY");
			eventEndDay = droidConfig.getInteger("SIDATA", "EVENT_END_DAY");
			day_1 = droidConfig.getInteger("SIDATA", "DAY_1");
			day_2 = droidConfig.getInteger("SIDATA", "DAY_2");
			day_3 = droidConfig.getInteger("SIDATA", "DAY_3");
			day_4 = droidConfig.getInteger("SIDATA", "DAY_4");
			day_5 = droidConfig.getInteger("SIDATA", "DAY_5");
			day_6 = droidConfig.getInteger("SIDATA", "DAY_6");
			day_7 = droidConfig.getInteger("SIDATA", "DAY_7");
			day_8 = droidConfig.getInteger("SIDATA", "DAY_8");
			numberOfDays = droidConfig.getInteger("SIDATA", "NUM_DAYS");
			
			//s.o.p. so we can see that these variables have initialize successfully
			System.out.println(suiteName + " max_PF_RETRIVAL_TIME = "
					+ max_PF_RETRIVAL_TIME);
			System.out.println(suiteName + " max_GUIDE_RETRIVAL_TIME = "
					+ max_GUIDE_RETRIVAL_TIME);
			System.out.println(suiteName + " maxEventsToValidate = "
					+ maxEventsToValidate);
			System.out.println(suiteName + " radioService = " + radioService);
			System.out.println(suiteName + " dvbService = " + dvbService);
			System.out.println(suiteName + " ipService = " + ipService);
			System.out.println(suiteName + " hybridService = " + hybridService);
			System.out.println(suiteName + " eventStartDay = " + eventStartDay);
			System.out.println(suiteName + " eventEndDay = " + eventEndDay);
			System.out.println(suiteName + " day_1 = " + day_1);
			System.out.println(suiteName + " day_2 = " + day_2);
			System.out.println(suiteName + " day_3 = " + day_3);
			System.out.println(suiteName + " day_4 = " + day_4);
			System.out.println(suiteName + " day_5 = " + day_5);
			System.out.println(suiteName + " day_6 = " + day_6);
			System.out.println(suiteName + " day_7 = " + day_7);
			System.out.println(suiteName + " day_8 = " + day_8);

			status = droidConfig.closeFile();

			TestLog.debug(suiteName + " file is closed and status  = " + status);

		} catch (IllegalArgumentException e) {
			TestLog.debug("" + suiteName + ", init"
					+ ", IllegalArgumentException is occured !!!!!"
					+ e.getMessage());
			e.printStackTrace();
		} catch (IOException e1) {
			TestLog.debug("" + suiteName + ", init"
					+ ", IOException is occured !!!!!" + e1.getMessage());

			e1.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.debug("" + suiteName + ", init"
					+ ", InvalidParameterException is occured !!!!!"
					+ e.getMessage());

			e.printStackTrace();
		}

	}

	public void unInit() {
		TestLog.debug("" + suiteName + "inside uninit of event suite");

	}

}
