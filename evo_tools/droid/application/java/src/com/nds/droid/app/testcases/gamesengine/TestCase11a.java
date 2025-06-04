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
 *  File Name               :  TestCase11a.java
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
 * Perform a setTileMap operation on tiled layer should not thrown any exception
 * 
 */
public class TestCase11a extends TestCase implements FileListener {


	private int tileWidth = -1;

	private int tileHeight = -1;

	private CoreFile coreFile1;

	private final int[] iTileMap = { 6, 4 };

	private int row, column = 0;

	private byte[] byteTileSet = null;

	private Image tileset;

	private TiledLayer tl;

	private CoreFile coreFile2;

	private final CoreFile[] coreFileArray = { coreFile1, coreFile2 };

	private int count;

	public boolean init(String sequenceId, TestCaseParam param) {
		tileWidth = 32;
		tileHeight = 32;
		row = 2;
		column = 1;
		coreFile1 = new CoreFile("black.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		coreFile2 = new CoreFile("tmap1.MAP", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		try {
			coreFile1.open();
			coreFile2.open();
		} catch (IOException e1) {
			TestLog
					.debug("[TestCase11a] [execute] Exception caught while performing opening "
							+ "a core file");
		}
		stall(gamesengineSuite.STALL_TIME);

		return true;
	}

	public void execute() {
		try {
		tl.setTilemap(coreFileArray[1]);
		setResult(PASS);
		}catch(GamesEngineException e) {
			TestLog
					.debug("[TestCase11a] [execute] Game Engine exception while performing set tile map operation");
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
				TestLog.debug("[TestCase11a] [fileStateChanged] "
						+ "Exception caught while reading a file");
			}
			coreFileArray[count++] = cf;
			TestLog.debug("IN FILESTATECHANGED:::::" + count);

			if (count == 2) {

				try {
					tileset = new Image(coreFileArray[0], gamesengineSuite
							.getUniqueImageId());
					tl = new TiledLayer(row, column, tileWidth, tileHeight, 0,
							tileset, iTileMap, false);
					
				} catch (GamesEngineException e) {
					TestLog.debug("[TestCase11a] [fileStateChanged] Exception "
							+ "caught while creating tile layer");
					TestLog.debug("AFTER CREATING..."
							+ Runtime.getRuntime().freeMemory());
				}
			}
		}
	}

	public void unInit() {

		try {
			coreFile1.close();
			coreFile2.close();
		} catch (IOException e) {
			e.printStackTrace();
		}
		System.gc();
		tl = null;
	}

}
