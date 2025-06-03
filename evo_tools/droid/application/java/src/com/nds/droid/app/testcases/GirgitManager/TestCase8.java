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
 *  File Name           	:  TestCase8.java
 *  Author              	:  Praveen P. Sabade.
 *  Test Desc               :  EMM - DU Pending/Load Pending update
 *****************************************************************************
 */
package com.nds.droid.app.testcases.GirgitManager;

import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.testapp.TestHarnessController;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.UpdateControl;
import com.nds.epg.system.SystemManager;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.core.epg.girgitmanager.UpdateManager;
import com.nds.core.epg.girgitmanager.UpdateInfo;
import com.nds.core.epg.girgitmanager.GirgitUpdateListener;
import com.nds.epg.droid.SelfEventPoster;
import com.nds.core.epg.girgitmanager.SkinLoader;
import com.nds.core.epg.girgitmanager.UpdateManager;
import com.nds.core.epg.girgitmanager.SkinLoaderEvent;
import com.nds.core.epg.girgitmanager.SkinLoaderStatusListener;
import com.nds.core.epg.girgitmanager.HouseKeepingActivity;
import com.nds.core.epg.girgitmanager.HouseKeepingLoader;
import com.nds.core.epg.girgitmanager.HouseKeepingLoaderStatusListener;
import com.nds.core.epg.girgitmanager.HouseKeepingLoaderEvent;
import com.nds.core.epg.girgitmanager.GirgitException;


public class TestCase8 extends TestCase {
	
	private TestCaseParam    tcp 				  = null;

	private TestCase8		 currTestcase		  = null;

	UpdateManager 			 UMMGR 				  = UpdateManager.getInstance();

	GirgitUpdateListener 	 updateListener		  = null;
	
	HouseKeepingLoaderStatusListener loaderStatusListener = null;
	
	SelfEventPoster 		 selfEventPoster	  = null;
	
	UpdateControl			 emmPayload           = null;
	
	SystemManager            sysManagerInst       = SystemManager.getInstance();

	public boolean init(String SequenceId, TestCaseParam param) {
		TestLog.info("Entering TestCase8: init ");

		tcp = param;

		currTestcase = this;	
		
		setResult(FAIL);
		
		return true;
	}
	
	public void execute() {
		TestLog.info("Entering TestCase8: execute");
		emmPayload 	= new UpdateControl(tcp);
		
		selfEventPoster = new SelfEventPoster();
		
		/* Send snooze mode DU */
		selfEventPoster.post(0x0006100F,emmPayload);
		
		UMMGR.addGirgitUpdateListener(updateListener = new UpdateListener());
		
		stall(30000);
	}
	
	public class UpdateListener implements GirgitUpdateListener {
		public void notifyUpdate(UpdateInfo updateInfo) {
			
			int status;
			try {

				System.out.println("Inside Notify Update");
				
				if(updateInfo.getUpdateMode() == updateInfo.UPDATE_MODE_SNOOZE)
				{
					updateInfo.setUpdateMode(updateInfo.UPDATE_MODE_STANDBY_REBOOT);

					System.out.println("Setting Snooze --> Standby/Reboot");
				}		
			
				HouseKeepingActivity hActivity = new HouseKeepingActivity(HouseKeepingActivity.ACTIVITY_HANDLE_PENDING_UPDATES);
				
				HouseKeepingLoader hLoader = new HouseKeepingLoader(hActivity);
				
				if(hLoader != null) {

					System.out.println("Load Girgit Action");
					
					status = hLoader.load();

					System.out.println("Loader Status is" + status);

					System.out.println("Output of status == UpdateManager.STATUS_SUCCUESS is " + (status == UpdateManager.STATUS_SUCCUESS));
					
					if(status == UpdateManager.STATUS_SUCCUESS) {
						setResult(PASS);
						stall(0);						
						}
					else if(status == UpdateManager.STATUS_PENDING)	{	

						System.out.println("Status Pending");
						hLoader.registerHouseKeepingLoaderStatusListener(loaderStatusListener = new LoaderStatusListener());				
						stall(30000);
					}	
					}
			} catch (GirgitException e){
				// Do nothing
			}
		}
	}
	
	public class LoaderStatusListener implements HouseKeepingLoaderStatusListener {
		
		public void notifyHouseKeepingLoaderStatus(HouseKeepingLoaderEvent event) {
			if(event != null) {

				System.out.println("HouseKeepingLoaderStatus is" + event.getStatus());
				
				if(event.getStatus() == UpdateManager.STATUS_SUCCUESS) {
					setResult(PASS);
					stall(0);
				}
			}
		}
	}
	
	public void unInit() {
		TestLog.info("Entering TestCase8: unInit");
		if(updateListener != null) {
			TestLog.info("De-Registering ResourcePoolStatusListener");

			UMMGR.removeGirgitUpdateListener(updateListener);

			updateListener = null;
		}
		currTestcase = null;
	}
}