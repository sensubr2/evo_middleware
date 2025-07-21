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
 *  File Name               :  TestCase21a.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.gamesengine;

import java.awt.Dimension;
import java.io.IOException;

import com.nds.core.CoreFile;
import com.nds.core.FileListener;
import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.Image;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Invoking getDimension() API should not thrown any exception
 * 
 */
public class TestCase21c extends TestCase implements FileListener {

	private int count = 0;

	private CoreFile coreFile1;

	private Image currentImage;

	public boolean init(String sequenceId, TestCaseParam param) {
		coreFile1 = new CoreFile("black.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		try {
			coreFile1.open();
		} catch (IOException e1) {
			TestLog
					.debug("[TestCase21c] [execute] Exception caught while opening files");
		}
		stall(gamesengineSuite.STALL_TIME);
		return true;
	}

	public void execute() {

		try {
			Dimension retrievedDimension = currentImage.getDimension();
			if (retrievedDimension != null) {
				setResult(PASS);
			} else {
				TestLog.debug("[TestCase21c] [execute] Failed to retrived dimension of the image");
				setResult(FAIL);
			}

		} catch (GamesEngineException e) {
			TestLog.debug("[TestCase21c] [execute] GamesEngineException"
					+ e.getErrorMessage());
			setResult(FAIL);
		}
	}

	public void unInit() {
		System.gc();
		try {
			coreFile1.close();
		} catch (IOException e) {
			e.printStackTrace();
		}
	}

	public void fileStateChanged(CoreFile cf, int flags) {

		if ((flags & FileListener.FILE_ACQUIRED) == FileListener.FILE_ACQUIRED) {
			System.out.println("got the call back" + cf + " for file "
					+ cf.getName() + " Flag:" + flags);
			TestLog.debug("IN FILESTATECHANGED:::::" + count);
			try {
				currentImage = new Image(cf, gamesengineSuite
						.getUniqueImageId());
			} catch (GamesEngineException e) {
				TestLog
						.debug("[TestCase21c] [fileStateChanged] Games Engine Exception while creating image"
								+ e.getErrorMessage());
			}
		}
	}

}
