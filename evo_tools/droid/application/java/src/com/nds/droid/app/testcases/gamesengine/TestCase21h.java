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
 *  File Name               :  TestCase21f.java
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
 * Perform the wrap operation on image should not thrown any exception
 */
public class TestCase21h extends TestCase implements FileListener {

	private int count = 0;

	private CoreFile coreFile1;

	private Image currentImage;

	private int idToBeSet;

	private int wrapX, wrapY;

	int angleOfRotation;

	public boolean init(String sequenceId, TestCaseParam param) {
		coreFile1 = new CoreFile("black.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		try {
			coreFile1.open();
		} catch (IOException e1) {
			TestLog
					.debug("[TestCase21f] [execute] Exception caught while opening files");
		}
		wrapX = ParameterExtractor.getIntParamValue(param, "wrapX");
		wrapY = ParameterExtractor.getIntParamValue(param, "wrapY");
		stall(gamesengineSuite.STALL_TIME);
		return true;
	}

	public void execute() {

		try {
			currentImage
					.wrap(wrapX, wrapY, gamesengineSuite.getUniqueImageId());
			setResult(PASS);
		} catch (GamesEngineException e) {
			TestLog
					.debug("[TestCase21f] [execute] GamesEngineException while performing rotate operation"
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
			TestLog.debug("IN FILESTATECHANGED:::::" + count);
			try {
				idToBeSet = gamesengineSuite.getUniqueImageId();
				currentImage = new Image(cf, idToBeSet);
			} catch (GamesEngineException e) {
				TestLog
						.debug("[TestCase21f] [fileStateChanged] Games Engine Exception while creating image"
								+ e.getErrorMessage());
			}
		}
	}

}
