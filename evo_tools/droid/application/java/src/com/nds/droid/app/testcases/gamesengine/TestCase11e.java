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
 *  File Name               :  TestCase11e.java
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
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Validate the "Id" of tiled layer created using constructor
 * 
 */
public class TestCase11e extends TestCase implements FileListener {
	TestCaseParam tc = null;

	boolean testcasepassed = false;

	private int tileWidth = -1;

	private int tileHeight = -1;

	private int tileType = -1;

	private CoreFile coreFile1;

	private Image tileset;

	private final int[] iTileMap = { 6, 4 };

	private int row, column;

	private byte[] byteTileSet = null;

	private TiledLayer tiledlayer;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("IN INIT...........******************");
		tc = param;
		tileWidth = 32;
		tileHeight = 32;
		tileType = TiledLayer.TILE_TYPE_RECTANGLE;
		row = 2;
		column = 1;
		coreFile1 = new CoreFile("black.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		try {
			coreFile1.open();
		} catch (IOException e1) {
			TestLog
					.debug("[TestCase11e] [execute] Exception caught while opening a file");
			testcasepassed = false;
		}
		stall(gamesengineSuite.STALL_TIME);
		return true;
	}

	public void execute() {
		if (tiledlayer != null) {
			try {
				TestLog
						.debug("[TestCase11e] [fileStateChanged] Mismatch in the id set and id retrieved"
								+ tiledlayer.getID());
				testcasepassed = true;
			} catch (GamesEngineException e) {
				TestLog.debug("AFTER CREATING..."
						+ Runtime.getRuntime().freeMemory());
				TestLog.debug("LOG...." + e);
			}
		} else {
			TestLog
					.info("[TestCase11e] [execute] Failed to create tiled layer");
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
			try {
				TestLog.debug("cf.length():" + cf.length());
				byteTileSet = new byte[(int) cf.length()];
			} catch (GamesEngineException e) {
				TestLog.debug("GamesEngineException" + e.getErrorMessage());
			}

			try {
				cf.read(byteTileSet, 0, byteTileSet.length);
			} catch (IOException e) {
				TestLog
						.debug("[TestCase11e] [fileStateChanged] Exception caught while "
								+ "reading core file");
				testcasepassed = false;
			}

			tileset = new Image(byteTileSet, gamesengineSuite.getUniqueImageId());
			tiledlayer = new TiledLayer(row, column, tileWidth, tileHeight,
					tileType, tileset, iTileMap, false);
		}
		TestLog.debug("IN FILESTATECHANGED:::bfr notify::");
	}

	public void unInit() {

		try {
			coreFile1.close();
		} catch (IOException e) {
			TestLog.debug("IOException " + e.getMessage());
		}
		System.gc();
		tiledlayer = null;
	}

}
