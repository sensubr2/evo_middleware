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
 *  Task/Module Name  :  Parental Lock
 *  File Name           	:  TestCase3.java
 *  Author              	:  tusharp
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.ParentalLock;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.UnableToSetParameterException;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.VideoGuardControl;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.videoguard.VideoGuardManager;

/**
 * Change Parental Lock PIN and save.
 **/

public class TestCase3 extends TestCase {

	private boolean passwordVerify = false;

	VideoGuardControl videoGuardControl = null;
	
	private boolean pinChanged = false;

	public boolean init(String SequenceId, TestCaseParam tcp) {

		TestLog.debug("Entering TestCase3: init ");
		return true;

	}

	public void execute() {

		TestLog.debug("Entering TestCase3: execute ");

		try {

			videoGuardControl = SystemManager.getInstance()
					.getVideoGuardControl();
			
			/* Enter old/default pin */

			/* get the default password from the ParentalLockSuite */
			TestLog.debug("defaultPassword= "+ParentalLockSuite.defaultPassword);
			
			passwordVerify = VideoGuardManager.getInstance()
					.verifyPassword(ParentalLockSuite.defaultPassword);
			TestLog.debug("[execute()] passwordVerify of old pin = " + passwordVerify);
			
			/* set the new parental pin */
			if (passwordVerify) {
				/* get the new password from the ParentalLockSuite */
				TestLog.debug("defaultPassword= "+ParentalLockSuite.newPassword);
				
				videoGuardControl.setPassword(ParentalLockSuite.newPassword);
				
				passwordVerify = VideoGuardManager.getInstance()
						.verifyPassword(ParentalLockSuite.newPassword);
				
				TestLog.debug("[execute()] passwordVerify of new pin = " + passwordVerify);

				/* Reset with new/default pin */
				if (passwordVerify) {
					/* get the default password from the ParentalLockSuite */
					TestLog.debug("defaultPassword= "+ParentalLockSuite.defaultPassword);
					
					videoGuardControl.setPassword(ParentalLockSuite.defaultPassword);
					
					passwordVerify = VideoGuardManager.getInstance()
							.verifyPassword(ParentalLockSuite.defaultPassword);
					
					TestLog.debug("[execute()] passwordVerify of old pin on reset = " + passwordVerify);
					
					if (passwordVerify == true){
						pinChanged = true;
					}
				}
			} 
		} catch (InvalidParameterException e) {
			TestLog.debug("[execute()]  Invalid Parameter : " + e.getMessage() + e.getMessageId());
		} catch (PersistentStoreException e) {
			TestLog.debug("[execute()] Persistent Store Error: " + e.getMessage() + e.getExceptionID());
		} catch (UnableToSetParameterException e) {
			TestLog.debug("[execute()] UnableToSetParameterException: "+ e.getMessage() + e.getExceptionID());
		}
	}

	public void unInit() {

		TestLog.debug("Entering TestCase3: unInit");
		
		if (pinChanged) {
			TestLog.debug("[unInit()] Parental pin changed. Testcase PASS");
			setResult(PASS);
		} else {
			TestLog.debug("[unInit()] Parental pin didnot change. Testcase FAIL");
			setResult(FAIL);
		}
		videoGuardControl = null;
	}
}
