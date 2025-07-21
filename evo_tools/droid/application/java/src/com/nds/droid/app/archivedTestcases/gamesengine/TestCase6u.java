/****************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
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
 *  File Name               :  TestCase6u.java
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
import com.nds.core.gamesengine.LayerManager;
import com.nds.core.gamesengine.sprite.ImageSprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Perform a transform operation on Image sprite should not thrown any exception
 * 
 */
public class TestCase6u extends TestCase implements FileListener {

	private ImageSprite imageSprite;

	private Image img;

	private int wrapx,wrapy,scalex,scaley,rotationAngle;

	

	public boolean init(String sequenceId, TestCaseParam param) {
		CoreFile coreFile = new CoreFile("image1.png", this,
				FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED);
		wrapx = ParameterExtractor.getIntParamValue(param, "Wrapx");
		wrapy = ParameterExtractor.getIntParamValue(param, "Wrapy");
		scalex = ParameterExtractor.getIntParamValue(param, "scalex");
		scaley = ParameterExtractor.getIntParamValue(param, "scaley");
		rotationAngle = ParameterExtractor.getIntParamValue(param,"rotationAngle");
		try {
			coreFile.open();
		} catch (IOException e1) {
			TestLog
					.debug("[TestCase17b] [execute] Exception caught while creating image");
		}
		stall(gamesengineSuite.STALL_TIME);
		return true;
	}

	public void execute() {
		try {
			imageSprite.transform(wrapx, wrapy, rotationAngle, scalex, scaley);
			setResult(PASS);
		}catch(GamesEngineException e) {
			setResult(FAIL);
		}
	}

	public void fileStateChanged(CoreFile corefile, int flags) {

		if ((flags & FileListener.FILE_ACQUIRED) == FileListener.FILE_ACQUIRED) {
			img = new Image(corefile, gamesengineSuite.getUniqueImageId());
			imageSprite = new ImageSprite(img);
		}
	}

	public void unInit() {
		LayerManager.getInstance().remove(imageSprite);
		
		System.gc();
	}

}
