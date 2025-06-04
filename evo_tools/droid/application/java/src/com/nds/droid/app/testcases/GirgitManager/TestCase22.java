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
 *  File Name           	:  TestCase22.java
 *  Author              	:  pranayj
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
import com.nds.core.epg.girgitmanager.ThemeCatalogLoaderStatusListener;
import com.nds.core.epg.girgitmanager.GirgitLoader;
import com.nds.core.epg.girgitmanager.GirgitLoaderEvent;
import com.nds.core.epg.girgitmanager.ThemeCatalogLoaderEvent;
import com.nds.core.epg.girgitmanager.ThemeCatalogLoader;

public class TestCase22 extends TestCase {

	private TestCaseParam tcp 					= null;

	private TestCase22		currTestcase		= null;

	ThemeCatalogLoaderStatusListener listener	= null;

	ThemeCatalogLoader			loader 			= null;
	
	public boolean init(String SequenceId, TestCaseParam param) {

		TestLog.info("Entering TestCase1: init ");

		tcp = param;

		currTestcase = this;
		setResult(FAIL);
		return true;
    }

	public void execute() {
		int status;
		
		try {
			loader = new ThemeCatalogLoader();
			loader.registerThemeCatalogLoaderStatusListener(listener = new ThemeCatalogrStatusListener()); 
			status = loader.load();
			
			if(status == UpdateManager.STATUS_SUCCUESS) {
				setResult(PASS);
				stall(0);							
			}
			else if(status == UpdateManager.STATUS_PENDING)
			{
				stall(30000);						
			}
		} catch (Exception e) {}
	}

	public class ThemeCatalogrStatusListener implements ThemeCatalogLoaderStatusListener {
		int status;
		public void notifyThemeCatalogLoaderStatus(ThemeCatalogLoaderEvent event){
			
			TestLog.info("Got ThemeCatalogLoaderStatusListener Callback" + event.getStatus());
			if (event.getAction() == GirgitLoaderEvent.ACTION_LOAD)
			{
				if ((event.getStatus() == UpdateManager.STATUS_SUCCUESS)||(event.getStatus() == UpdateManager.STATUS_PARTIAL))
				{
					try {
						status = loader.unload();
						if(status == UpdateManager.STATUS_SUCCUESS) {
							setResult(PASS);
							stall(0);							
						}
						else if(status == UpdateManager.STATUS_PENDING)
						{
							stall(30000);						
						}
					} catch (Exception e) {}
				}
				else if (event.getStatus() == UpdateManager.STATUS_FAILURE)
				{
					setResult(FAIL);
				}
			}
			else if (event.getAction() == GirgitLoaderEvent.ACTION_UNLOAD)
			{
				if (event.getStatus() == UpdateManager.STATUS_SUCCUESS)
				{
					setResult(PASS);
					stall(0);							
				}
				else if (event.getStatus() == UpdateManager.STATUS_FAILURE)
				{
					setResult(FAIL);
				}
			}
		}
	}

	public void unInit() {

		TestLog.info("Entering TestCase1: unInit");
		if(listener != null)
		{
			TestLog.info("De-Registering ResourcePoolStatusListener");

			try {
				loader.deRegisterThemeCatalogLoaderStatusListener(listener);
			} catch (Exception e) {}

			listener = null;
		}

		currTestcase = null;

	}
}

