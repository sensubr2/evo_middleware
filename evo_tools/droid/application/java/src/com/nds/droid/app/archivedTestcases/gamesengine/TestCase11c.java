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
 *  File Name               :  TestCase11c.java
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
 * 
 * Create a tiled layer object using constructor
 * 
 * TiledLayer(rows,columns,tileWidth,tileHeight,tileType,tileset,tilemap,
 * cacheEnabled)
 */
public class TestCase11c extends TestCase implements FileListener {

	private TestCaseParam tc = null;

	private boolean testcasepassed = false;

	private int tileWidth = -1;

	private int tileHeight = -1;

	private int tileType = -1;

	private CoreFile coreFile1;

	private int testCaseType = -1;

	private final int[] iTileMap = { 6, 4 };

	private int row, column = 0;

	private byte[] byteTileSet = null;

	private Image tileset;

	private TiledLayer tl;

	public boolean init(String sequenceId, TestCaseParam param) {
		tc = param;
		tileWidth = ParameterExtractor.getIntParamValue(tc, "tileWidth");
		tileHeight = ParameterExtractor.getIntParamValue(tc, "tileHeight");
		tileType = ParameterExtractor.getIntParamValue(tc, "tileType");
		testCaseType = ParameterExtractor.getIntParamValue(tc, "testcasetype");
		row = ParameterExtractor.getIntParamValue(tc, "row");
		column = ParameterExtractor.getIntParamValue(tc, "column");

		return true;
	}

	public void execute() {
		coreFile1 = new CoreFile("black.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		try {
			coreFile1.open();
		} catch (IOException e1) {
			TestLog
					.debug("[TestCase11c] [execute] Exception caught while performing opening "
							+ "a core file");
		}
		stall(gamesengineSuite.STALL_TIME);

	}

	public void fileStateChanged(CoreFile cf, int flags) {
		TestLog.debug("---------------------------- " + cf.length());
		if ((flags & FileListener.FILE_ACQUIRED) == FileListener.FILE_ACQUIRED) {
			TestLog.debug("cf.length():" + cf.length());
			byteTileSet = new byte[(int) cf.length()];
			try {
				cf.read(byteTileSet, 0, byteTileSet.length);
			} catch (IOException e) {
				TestLog.debug("[TestCase11c] [fileStateChanged] "
						+ "Exception caught while reading a file");
				testcasepassed = true;
			}

			if (testCaseType == 1) {
				try {
					tileset = new Image(byteTileSet, gamesengineSuite
							.getUniqueImageId());
					tl = new TiledLayer(row, column, tileWidth, tileHeight, 0,
							tileset, iTileMap, false);
					testcasepassed = true;
				} catch (GamesEngineException e) {
					TestLog.debug("[TestCase11c] [fileStateChanged] Exception "
							+ "caught while creating tile layer");
					TestLog.debug("AFTER CREATING..."
							+ Runtime.getRuntime().freeMemory());
				}
			} else {
				try {
					tileset = new Image(byteTileSet, gamesengineSuite.getUniqueImageId());
					tl = new TiledLayer(row, column, tileWidth, tileHeight, 0,
							tileset, iTileMap, false);
				} catch (GamesEngineException e) {
					testcasepassed = true;
					TestLog.debug("AFTER CREATING..."
							+ Runtime.getRuntime().freeMemory());
					TestLog.debug("LOG...." + e);
				}

			}

			if (testcasepassed) {
				setResult(PASS);
			} else {
				setResult(FAIL);
			}

		}
	}

	public void unInit() {

		try {
			coreFile1.close();
		} catch (IOException e) {
			e.printStackTrace();
		}
		System.gc();
		tl = null;
	}

}
