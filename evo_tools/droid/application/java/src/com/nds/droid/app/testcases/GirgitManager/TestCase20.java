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
 *  File Name           	:  TestCase20.java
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
import com.nds.droid.app.testcases.GirgitManager.TestCase5.LoaderStatusListener;
import com.nds.core.epg.girgitmanager.UpdateManager;
import com.nds.core.epg.girgitmanager.UpdateInfo;
import com.nds.core.epg.girgitmanager.GirgitUpdateListener;
import com.nds.epg.droid.SelfEventPoster;
import com.nds.core.epg.girgitmanager.ThemeInfo;
import com.nds.core.epg.girgitmanager.ThemeCatalog;
import com.nds.core.epg.girgitmanager.ThemeCatalogLoader;
import com.nds.core.epg.girgitmanager.ThemeCatalogLoaderStatusListener;
import com.nds.core.epg.girgitmanager.ThemeCatalogLoaderEvent;
import com.nds.core.epg.girgitmanager.SkinLoader;
import com.nds.core.epg.girgitmanager.UpdateManager;
import com.nds.core.epg.girgitmanager.GirgitLoaderEvent;
import com.nds.core.epg.girgitmanager.SkinLoaderEvent;
import com.nds.core.epg.girgitmanager.SkinLoaderStatusListener;
import com.nds.core.epg.girgitmanager.GirgitException;

/**
 *
 */

public class TestCase20 extends TestCase {

	private TestCase20		    currTestcase		  = null;

	UpdateManager 			    UMMGR 				  = UpdateManager.getInstance();

	GirgitUpdateListener 	    updateListener		  = null;

	ThemeCatalogLoaderStatusListener  tcLoaderStatusListener = null;

	SkinLoaderStatusListener loaderStatusListener = null;

	SelfEventPoster 		    selfEventPoster		  = null;

	SkinLoader 				    loader				  = null;

	ThemeCatalogLoader          tcLoader              = null;

	ThemeCatalog                themeCatalog          = null;

	public boolean init(String SequenceId, TestCaseParam param) {

		TestLog.info("Entering TestCase5: init ");

		currTestcase = this;

		setResult(FAIL);

		return true;
    }

	public void execute() {
		int status;
		try {
			tcLoader = new ThemeCatalogLoader();
			status = tcLoader.load();
			if(status == UpdateManager.STATUS_SUCCUESS) {
				setResult(PASS);
				stall(0);
			}
			else if(status == UpdateManager.STATUS_PENDING)
			{
				tcLoader.registerThemeCatalogLoaderStatusListener(tcLoaderStatusListener = new catalogLoaderStatusListener());
				stall(15000);
			}
		} catch (GirgitException e){}

	}

	public class catalogLoaderStatusListener implements ThemeCatalogLoaderStatusListener {
		public void notifyThemeCatalogLoaderStatus(ThemeCatalogLoaderEvent event) {
			if(event != null) {
				themeCatalog = event.getThemeCatalog();
				if(themeCatalog != null) {
					ThemeInfo theme = (ThemeInfo)themeCatalog.elementAt(0);
					SkinLoader skLoader = theme.getLoader();
					try {
						int status = UpdateManager.STATUS_FAILURE;
						skLoader.registerSkinLoaderStatusListener(loaderStatusListener = new LoaderStatusListener());
						status = skLoader.load();
						if(status == UpdateManager.STATUS_SUCCUESS) {
							setResult(PASS);
							stall(0);
						}
						else if(status == UpdateManager.STATUS_PENDING)
						{
							stall(30000);
						}
					}catch (GirgitException e){}
				}
			}
		}
	}

	public class LoaderStatusListener implements SkinLoaderStatusListener {

		public void notifySkinLoaderStatus(SkinLoaderEvent event) {
			if(event != null) {
				if(event.getStatus() == UpdateManager.STATUS_SUCCUESS)
				{
					if(event.getAction() == GirgitLoaderEvent.ACTION_LOAD) {
						try {
							int status = event.getLoader().unload();
							if(status == UpdateManager.STATUS_SUCCUESS) {
								setResult(PASS);
								stall(0);
							}
							else if(status == UpdateManager.STATUS_PENDING)
							{
								stall(30000);
							}
						}catch (GirgitException e){}
					}else if(event.getAction() == GirgitLoaderEvent.ACTION_UNLOAD) {
						setResult(PASS);
						stall(0);
					}
				}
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