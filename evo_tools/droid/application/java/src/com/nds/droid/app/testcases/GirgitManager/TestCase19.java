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
 *  File Name           	:  TestCase19.java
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
import com.nds.core.epg.girgitmanager.ThemeCatalog;
import com.nds.core.epg.girgitmanager.ThemeCatalogLoader;
import com.nds.core.epg.girgitmanager.ThemeCatalogLoaderStatusListener;
import com.nds.core.epg.girgitmanager.ThemeCatalogLoaderEvent;
import com.nds.core.epg.girgitmanager.SkinLoader;
import com.nds.core.epg.girgitmanager.UpdateManager;
import com.nds.core.epg.girgitmanager.SkinLoaderEvent;
import com.nds.core.epg.girgitmanager.SkinLoaderStatusListener;
import com.nds.core.epg.girgitmanager.GirgitException;

/**
 *
 */

public class TestCase19 extends TestCase {

	private TestCase19		    currTestcase		  = null;

	UpdateManager 			    UMMGR 				  = UpdateManager.getInstance();

	GirgitUpdateListener 	    updateListener		  = null;

	//ThemeCatalogLoaderListener  loaderStatusListener  = null;
	ThemeCatalogLoaderStatusListener  tcLoaderStatusListener = null;

	SelfEventPoster 		    selfEventPoster		  = null;

	ThemeCatalogLoader          tcLoader              = null;

	ThemeCatalog                themeCatalog          = null;

	public boolean init(String SequenceId, TestCaseParam param) {

		TestLog.info("Entering TestCase19: init ");

		currTestcase = this;

		setResult(FAIL);

		return true;
    }

	public void execute() {
		int status;
		try {
			System.out.println("Inside execute");
			
			tcLoader = new ThemeCatalogLoader();
			status = tcLoader.load();
			if(status == UpdateManager.STATUS_SUCCUESS) {
				
				System.out.println("TC successfully loaded");
				status = tcLoader.unload();
				
				if(status == UpdateManager.STATUS_SUCCUESS) {
						
						System.out.println("TC successfully UNloaded");
						setResult(PASS);
						stall(0);
				}
			}
			else if(status == UpdateManager.STATUS_PENDING)
			{
				System.out.println("Status is STATUS_PENDING");
				tcLoader.registerThemeCatalogLoaderStatusListener(tcLoaderStatusListener = new catalogLoaderStatusListener());
				stall(30000);
			}
		} catch (GirgitException e){}

	}

	public class catalogLoaderStatusListener implements ThemeCatalogLoaderStatusListener {
		public void notifyThemeCatalogLoaderStatus(ThemeCatalogLoaderEvent event) {

				int status;
  				if((event != null) && (tcLoader != null)) {
						try {
							
							System.out.println("TC UNload after pending");
							status = tcLoader.unload();
							System.out.println("TC loader status is "+status);
							if(status == UpdateManager.STATUS_SUCCUESS) {
								setResult(PASS);
								stall(0);
							}
						}
						catch (GirgitException e){}
				}
		}
	}

	public void unInit() {
		if((tcLoader != null) && (tcLoaderStatusListener != null)) {
			try {
				tcLoader.deRegisterThemeCatalogLoaderStatusListener(tcLoaderStatusListener);
			}catch (GirgitException e){}
		}
		currTestcase = null;
	}
}