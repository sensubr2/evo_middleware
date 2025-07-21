/* ***************************************************************************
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
 *  File Name               :  TestCase11d.java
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
import com.nds.core.gamesengine.background.TiledLayer;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Validate the depth value of a tiled layer
 */
public class TestCase11d extends TestCase implements FileListener {

	private TestCaseParam tc = null;

	private boolean testcasepassed = false;

	private int tileWidth = -1;

	private int tileHeight = -1;

	private int tileType = -1;

	private CoreFile coreFile1;

	private int testCaseType = -1;

	private final int[] iTileMap = { 6, 4 };

	private int row, column;

	private int depth = 0;

	private byte[] byteTileSet = null;

	private Image tileset;

	private TiledLayer tiledLayerl;

	public boolean init(String sequenceId, TestCaseParam param) {
		tc = param;
		tileWidth = 32;
		tileHeight = 32;
		tileType = TiledLayer.TILE_TYPE_RECTANGLE;
		row = 2;
		column = 1;
		testCaseType = ParameterExtractor.getIntParamValue(tc, "testcasetype");
		depth = ParameterExtractor.getIntParamValue(tc, "depth");
		coreFile1 = new CoreFile("black.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		try {
			coreFile1.open();
		} catch (IOException e1) {
			TestLog
					.debug("[TestCase11d] [execute] Exception caught while performing opening "
							+ "a core file");
		}
		stall(gamesengineSuite.STALL_TIME);
		return true;
	}

	public void execute() {

		if (tiledLayerl != null) {
			if (testCaseType == 1) {
				try {
					tiledLayerl.setDepth(depth);
					if (depth == tiledLayerl.getDepth()) {
						testcasepassed = true;
					} else {
						TestLog
								.debug("[TestCase11d] [fileStateChanged] Mismatch in the value of set "
										+ "and retrieved depth");
					}
				} catch (GamesEngineException e) {
					TestLog
							.debug("[TestCase11d] [fileStateChanged] Exception caught while "
									+ "setting Positive depth"
									+ e.getErrorMessage());
				}
			} else {
				try {
					tiledLayerl.setDepth(depth);
					testcasepassed = false;
				} catch (GamesEngineException e) {
					TestLog
							.debug("[TestCase11d] [fileStateChanged] Exception caught while "
									+ "setting negative depth: Test case passed");
					testcasepassed = true;
				}
			}
		} else {
			TestLog
					.debug("[TestCase11d] [execute] Failed to create tiled layer");
		}

		if (testcasepassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

	}

	public void fileStateChanged(CoreFile cf, int flags) {
		TestLog.debug("---------------------------- " + cf.length());
		if ((flags & FileListener.FILE_ACQUIRED) == FileListener.FILE_ACQUIRED) {
			TestLog.debug("cf.length():" + cf.length());
			byteTileSet = new byte[(int) cf.length()];
			try {
				cf.read(byteTileSet, 0, byteTileSet.length);
			} catch (IOException e) {
				TestLog.debug("[TestCase11d] [fileStateChanged] "
						+ "Exception caught while reading a file");
				testcasepassed = true;
			}
			tileset = new Image(byteTileSet, gamesengineSuite
					.getUniqueImageId());
			tiledLayerl = new TiledLayer(row, column, tileWidth, tileHeight,
					tileType, tileset, iTileMap, false);
		}
	}

	public void unInit() {
		try {
			coreFile1.close();
		} catch (IOException e) {
			TestLog.debug("IOException");
		}
		System.gc();
		tiledLayerl = null;

	}

}
