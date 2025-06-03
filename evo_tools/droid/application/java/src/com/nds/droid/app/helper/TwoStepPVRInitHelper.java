/*****************************************************************************
 *  Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested inCisco Video Technologies India 
 *  Pvt Ltd. without whose prior written permission its contents must not be 
 *  published,adapted or reproduced in any form or disclosed or issued to any 
 *  third party.
 *****************************************************************************
 *
 * 	 Project Name   	:	 Droid         
 * 	 Task/Module Name 	:	 helper
 * 	 File Name			:	 TwoStepPVRInitHelper            
 * 	 Author				:	 Asif Kamal                  
 * 	 Date				:	 May 30, 2016        
 *****************************************************************************/

package com.nds.droid.app.helper;

import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.PVRException;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemState;
import com.nds.epg.system.SystemStateChangeListener;

public class TwoStepPVRInitHelper {

	public static boolean pvrModeReady;

	public static void enableTwoStepPVRInit() throws PVRException {

		TestLog.info("getSystemState: "
				+ SystemManager.getInstance().getSystemState());
		TestLog.info("wait for pvr mode");

		SystemManager.getInstance().registerSystemStateChangeListener(
				new SystemStateChangeListener() {
					public void notifySystemStateChanged(int state) {
						if (state == SystemState.PVR_MODE) {
							pvrModeReady = true;
							TestLog.info("pvrModeReady :: " + pvrModeReady);
						}
					}
				});
		SystemManager.getInstance().enablePVRMode();
		TestLog.info("enablePVRMode called");

	}

}
