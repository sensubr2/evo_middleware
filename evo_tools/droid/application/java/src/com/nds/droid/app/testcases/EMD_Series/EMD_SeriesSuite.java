/**
 * **************************************************************************
 * <p/>
 * Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 * <p/>
 * P R O P R I E T A R Y        C O N F I D E N T I A L
 * <p/>
 * The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 * whose prior written permission its contents must not be published,adapted
 * or reproduced in any form or disclosed or issued to any third party.
 * ****************************************************************************
 * <p/>
 * Project Name   		:	 EMD
 * Task/Module Name 	:	 PVR
 * File Name			:	 EMD_SeriesSuite.java
 * Author				:	 ajayk
 * Date					:	 oct 23, 2015
 * ***************************************************************************
 */
package com.nds.droid.app.testcases.EMD_Series;

import java.io.IOException;

import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.xtvsi.BookingException;

public class EMD_SeriesSuite extends Suite {

	static final int WAIT_TIME_40_SEC = 40000;
	private String SN = "EMD_SeriesSuite";
	private RecordHelper recordHelper;
	public static int SERIES_SERVICE;
	public static int SECOND_SERIES_SERVICE;

	public void init(TestCaseParam param) {
		log("init start");
		DroidConfig droidCfg = new DroidConfig();
		try {
			droidCfg.openDroidCfgFile();
			SERIES_SERVICE = droidCfg.getInteger("SERVICE_NUMBER", "SERIES_SERVICE");
			TestLog.info(SN + "init, SERIES_SERVICE = " + SERIES_SERVICE);
			SECOND_SERIES_SERVICE = droidCfg.getInteger("SERVICE_NUMBER", "SECOND_SERIES_SERVICE");
			TestLog.info(SN + "init, SECOND_SERIES_SERVICE = " + SECOND_SERIES_SERVICE);
			droidCfg.closeFile();
			recordHelper = new RecordHelper();
			recordHelper.deleteAllSeriesRecords();
			recordHelper.deleteAllRecords();
			recordHelper = null;
		} catch (IOException e) {
			TestLog.info(SN
					+ "init, IOException while openDroidCfgFile or closeFile call "
					+ e.getMessage());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.info(SN + "init, InvalidParameterException while reading "
					+ e.getMessage());
			e.printStackTrace();
		} catch (BookingException e) {
			TestLog.info(SN + "init, BookingException while deleting old record  "
					+ e.getMessage());
			e.printStackTrace();
		}
		// waiting here for box bootup
		stall(WAIT_TIME_40_SEC);
		log("init end");
	}

	public void unInit() {
		log("uninit start");
		log("unInit end");
	}

	private void log(String msg) {
		System.out.println(SN +" : "+ msg);		
	}
}
