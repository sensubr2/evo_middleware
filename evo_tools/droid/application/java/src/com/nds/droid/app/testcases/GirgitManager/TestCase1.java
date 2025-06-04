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
 *  File Name           	:  TestCase1.java
 *  Author              	:  venkatag
 *  Test Desc               :  STB BootUp -- GiM Init
 *****************************************************************************
 */

package com.nds.droid.app.testcases.GirgitManager;

import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.testapp.TestHarnessController;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.core.epg.girgitmanager.UpdateManager;
import com.nds.core.epg.girgitmanager.GirgitResourcePoolStatusListener;
import com.nds.core.epg.resourcepool.ResourcePool;

public class TestCase1 extends TestCase {

	private TestCaseParam tcp 					= null;

	private TestCase1		currTestcase		= null;

	UpdateManager 			UMMGR 				= UpdateManager.getInstance();

	GirgitResourcePoolStatusListener 		rpListener	= null;

	public boolean init(String SequenceId, TestCaseParam param) {

		TestLog.info("Entering TestCase1: init ");

		tcp = param;

		currTestcase = this;
		setResult(FAIL);
		return true;
    }

	public void execute() {

		try {
						
			UMMGR.addGirgitResourcePoolStatusListener(rpListener = new ResourcePoolStatusListener());
			
			UMMGR.getGirgitResourcePool();

			setResult(PASS);

		} catch (Exception e) {
			stall(30000);
		}

	}

	public class ResourcePoolStatusListener implements GirgitResourcePoolStatusListener {

		public void notifyResourcePoolStatus(ResourcePool resourcePool,byte resourcePoolStatus){

			TestLog.info("Got ResourcePoolStatusListener Callback" + resourcePoolStatus);

			if (resourcePoolStatus == GirgitResourcePoolStatusListener.RP_READY)
			{
				setResult(PASS);

			}
			else if (resourcePoolStatus == GirgitResourcePoolStatusListener.RP_NOT_AVAILABLE)
			{
				setResult(FAIL);
			}
		}
	}

	public void unInit() {

		TestLog.info("Entering TestCase1: unInit");
		if(rpListener != null)
		{
			TestLog.info("De-Registering ResourcePoolStatusListener");

			UMMGR.removeGirgitResourcePoolStatusListener(rpListener);

			rpListener = null;
		}

		currTestcase = null;

	}
}

