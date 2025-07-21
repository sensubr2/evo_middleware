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
 *  File Name           	:  TestCase13.java
 *  Author              	:  Praveen P Sabade
 *  Test Desc               :  EMM - Resolution check: supported Resolution but
 *                             not current Resolution
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.GirgitManager;

import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.testapp.TestHarnessController;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.UpdateControl;
import com.nds.core.epg.girgitmanager.UpdateManager;
import com.nds.core.epg.girgitmanager.UpdateInfo;
import com.nds.core.epg.girgitmanager.GirgitUpdateListener;
import com.nds.epg.droid.SelfEventPoster;
import com.nds.core.epg.girgitmanager.SkinLoader;
import com.nds.core.epg.girgitmanager.UpdateManager;
import com.nds.core.epg.girgitmanager.SkinLoaderEvent;
import com.nds.core.epg.girgitmanager.SkinLoaderStatusListener;
import com.nds.core.epg.girgitmanager.GirgitException;

/**
 *
 */

public class TestCase13 extends TestCase {

	private TestCaseParam tcp 					= null;

	private TestCase13		currTestcase		= null;

	UpdateManager 			UMMGR 				= UpdateManager.getInstance();

	GirgitUpdateListener 	updateListener		= null;

	SkinLoaderStatusListener loaderStatusListener = null;

	SelfEventPoster 		selfEventPoster		= null;

	UpdateControl			emmPayload = null;

	public boolean init(String SequenceId, TestCaseParam param) {

		TestLog.info("Entering TestCase13: init ");

		tcp = param;

		currTestcase = this;

		setResult(PASS);

		return true;
    }

	public void execute() {
		TestLog.info("Entering TestCase13: execute");
		emmPayload 	= new UpdateControl(tcp);

		selfEventPoster = new SelfEventPoster();

		selfEventPoster.post(0x0006100F,emmPayload);

		UMMGR.addGirgitUpdateListener(updateListener = new UpdateListener());

		stall(10000);
	}

	public class UpdateListener implements GirgitUpdateListener {

		public void notifyUpdate(UpdateInfo updateInfo) {
			//Nothing to be done as the EMM validation fails, no notification will be received.
			setResult(FAIL);
		}
	}

	public void unInit() {

		TestLog.info("Entering TestCase13: unInit");
		if(updateListener != null)
		{
			TestLog.info("De-Registering ResourcePoolStatusListener");

			UMMGR.removeGirgitUpdateListener(updateListener);

			updateListener = null;
		}

		currTestcase = null;

	}
}

