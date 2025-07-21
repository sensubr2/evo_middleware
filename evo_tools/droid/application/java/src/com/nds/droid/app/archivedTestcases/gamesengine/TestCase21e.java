/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  NDS Core EPG Engine
 *  Task/Module Name        :  Games Engine
 *  File Name               :  TestCase21e.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.gamesengine;

import java.io.IOException;
import com.nds.core.CoreFile;
import com.nds.core.FileListener;
import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.Image;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Invoke the rotate API on the image object should not thrown any exception
 * 
 */
public class TestCase21e extends TestCase implements FileListener {

	private int count = 0;

	private CoreFile coreFile1;

	private Image currentImage;
	
	private int idToBeSet;

	int angleOfRotation;
	public boolean init(String sequenceId, TestCaseParam param) {
		coreFile1 = new CoreFile("black.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		try {
			coreFile1.open();
		} catch (IOException e1) {
			TestLog
					.debug("[TestCase21e] [execute] Exception caught while opening files");
		}
		angleOfRotation = ParameterExtractor.getIntParamValue(param,"angleOfRotation");
		stall(gamesengineSuite.STALL_TIME);
		return true;
	}

	public void execute() {

		try {
			
			currentImage.rotate(angleOfRotation, idToBeSet);
			setResult(PASS);
		} catch (GamesEngineException e) {
			TestLog.debug("[TestCase21e] [execute] GamesEngineException while performing rotate operation"
					+ e.getErrorMessage());
			setResult(FAIL);
		}
	}

	public void unInit() {
		System.gc();
	}

	public void fileStateChanged(CoreFile cf, int flags) {

		if ((flags & FileListener.FILE_ACQUIRED) == FileListener.FILE_ACQUIRED) {
			System.out.println("got the call back" + cf + " for file "
					+ cf.getName() + " Flag:" + flags);
			TestLog.debug("IN FILESTATECHANGED:::::" + count);
			try {
				idToBeSet = gamesengineSuite.getUniqueImageId();
				currentImage = new Image(cf,idToBeSet);
			} catch (GamesEngineException e) {
				TestLog
						.debug("[TestCase21e] [fileStateChanged] Games Engine Exception while creating image"
								+ e.getErrorMessage());
			}
		}
	}

}
