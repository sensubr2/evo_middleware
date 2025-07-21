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
 *  File Name           	:  TestCase5.java
 *  Author              	:  Praveen P. Sabade.
 *  Test Desc               :  EMM - DU1 Pending/DU2 Forced/DU1 Remove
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

public class TestCase5 extends TestCase {

	private TestCaseParam tcp 					= null;

	private TestCase5		currTestcase		= null;

	UpdateManager 			UMMGR 				= UpdateManager.getInstance();
	
	SkinLoader 				loader				= null;
	
	GirgitUpdateListener 	updateListener		= null;
	
	SkinLoaderStatusListener loaderStatusListener = null;
	
	SelfEventPoster 		selfEventPoster		= null;
	
	UpdateControl			emmPayload = null;
	
	public boolean init(String SequenceId, TestCaseParam param) {

		TestLog.info("Entering TestCase5: init ");

		tcp = param;

		currTestcase = this;	
		
		setResult(FAIL);
		
		return true;
    }

	public void execute() {
		TestLog.info("Entering TestCase5: execute");
		emmPayload 	= new UpdateControl(tcp);
		
		selfEventPoster = new SelfEventPoster();
		
		if(emmPayload.getGirgitAction() == 1)
		{
			setResult(PASS);
		}
		selfEventPoster.post(0x0006100F,emmPayload);
		
		UMMGR.addGirgitUpdateListener(updateListener = new UpdateListener());
		
		stall(30000);
	}

	public class UpdateListener implements GirgitUpdateListener {

		public void notifyUpdate(UpdateInfo updateInfo) {
			int status;
			
			if(updateInfo != null)
			{
				loader = updateInfo.getLoader();
	
				if(loader != null)
				{
					loader.registerSkinLoaderStatusListener(loaderStatusListener = new LoaderStatusListener());
					
					if(updateInfo.getUpdateMode() == updateInfo.UPDATE_MODE_FORCED)
					{
						if(updateInfo.getGirgitAction() == updateInfo.GIRGIT_ACTION_LOAD_DU)					
						{
							try {
								status = loader.load();
								
								if(status == UpdateManager.STATUS_SUCCUESS) {
									setResult(PASS);
									stall(0);									
								}
								else if(status == UpdateManager.STATUS_PENDING)
								{
									stall(30000);
								}
							}catch(GirgitException e) {}
						}
		
						if(updateInfo.getGirgitAction() == updateInfo.GIRGIT_ACTION_REMOVE_DU)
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
							}catch(GirgitException e) {}
						}
					}
					else {
						setResult(PASS);
						stall(0);
					}
				}
			}
		}
	}
	
	public class LoaderStatusListener implements SkinLoaderStatusListener {
		
		public void notifySkinLoaderStatus(SkinLoaderEvent event) {
			if(event != null) {
				if(event.getStatus() == UpdateManager.STATUS_SUCCUESS) {
					setResult(PASS);
					stall(0);
				}
			}
		}
	}
	public void unInit() {
			
		TestLog.info("Entering TestCase5: unInit");
		if(updateListener != null)
		{
			TestLog.info("De-Registering ResourcePoolStatusListener");

			UMMGR.removeGirgitUpdateListener(updateListener);

			updateListener = null;
		}
		
		if(loaderStatusListener != null)
		{
			TestLog.info("De-Registering loaderStatusListener");

			loader.deRegisterSkinLoaderStatusListener(loaderStatusListener);

			loaderStatusListener = null;
		}

		loader				= null;
		currTestcase = null;

	}
}

