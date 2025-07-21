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
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name        :  Girgit Manager
 *  File Name           	:  TestCase15.java
 *  Author              	:  venkatag
 *  Test Desc               :  Resolution change
 *****************************************************************************
 */

package com.nds.droid.app.testcases.GirgitManager;

import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.testapp.TestHarnessController;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.core.epg.girgitmanager.UpdateManager;
import com.nds.core.epg.girgitmanager.HouseKeepingActivity;
import com.nds.core.epg.girgitmanager.HouseKeepingLoader;
import com.nds.core.epg.girgitmanager.HouseKeepingLoaderStatusListener;
import com.nds.core.epg.girgitmanager.HouseKeepingLoaderEvent;

public class TestCase15 extends TestCase {

	private TestCaseParam tcp 					= null;

	private TestCase15		currTestcase		= null;

	UpdateManager 			UMMGR 				= UpdateManager.getInstance();

	HouseKeepingLoaderStatusListener loaderStatusListener = null;

	HouseKeepingLoader   hLoader = null;

	public boolean init(String SequenceId, TestCaseParam param) {

		TestLog.info("Entering TestCase15: init ");

		tcp = param;

		currTestcase = this;
		setResult(FAIL);
		return true;
    }

	public void execute() {
		int status;

		try {
			HouseKeepingActivity hActivity = new HouseKeepingActivity(HouseKeepingActivity.ACTIVITY_RESOLUTION_CHANGE,
													ParameterExtractor.getIntParamValue(tcp, "Resolution"));

			hLoader = new HouseKeepingLoader(hActivity);

			if(hLoader != null)
			{
				status = hLoader.load();

				if(status == UpdateManager.STATUS_SUCCUESS) {
					setResult(PASS);
					stall(0);
				}
				else if(status == UpdateManager.STATUS_PENDING)
				{
					hLoader.registerHouseKeepingLoaderStatusListener(loaderStatusListener = new LoaderStatusListener());
					stall(30000);
				}
			}
		} catch (Exception e) {

		}
	}

	public class LoaderStatusListener implements HouseKeepingLoaderStatusListener {

		public void notifyHouseKeepingLoaderStatus(HouseKeepingLoaderEvent event) {
			if(event != null) {
				if(event.getStatus() == UpdateManager.STATUS_SUCCUESS) {
					setResult(PASS);
					stall(0);
				}
			}
		}
	}

	public void unInit() {

		TestLog.info("Entering TestCase15: unInit");
		if(loaderStatusListener != null)
		{
			TestLog.info("De-Registering ResourcePoolStatusListener");
			try {
				hLoader.deRegisterHouseKeepingLoaderStatusListener(loaderStatusListener);
			}catch (Exception e) {

			}
			loaderStatusListener = null;
		}

		currTestcase = null;

	}
}

