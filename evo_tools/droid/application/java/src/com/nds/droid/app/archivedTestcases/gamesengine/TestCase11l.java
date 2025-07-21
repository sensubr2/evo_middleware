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
 * addition of tile set to tiled layer should not thrown any exception
 * 
 */
public class TestCase11l extends TestCase implements FileListener {

	private TestCaseParam tc = null;

	private boolean testcasepassed = false;

	private int tileWidth = -1;

	private int tileHeight = -1;

	private CoreFile coreFile1;

	private Image tileset;

	private int testCaseType = -1;

	private final int[] iTileMap = { 6, 4 };

	int row, column, row2, column2 = 0;
	byte[] byteTileSet = null;
	TiledLayer tl;

	public boolean init(String sequenceId, TestCaseParam param) {
		tc = param;
		tileWidth = ParameterExtractor.getIntParamValue(tc, "tileWidth");
		tileHeight = ParameterExtractor.getIntParamValue(tc, "tileHeight");
		testCaseType = ParameterExtractor.getIntParamValue(tc, "testcasetype");
		row = ParameterExtractor.getIntParamValue(tc, "row");
		column = ParameterExtractor.getIntParamValue(tc, "column");
		coreFile1 = new CoreFile("black.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		try {
			coreFile1.open();
		} catch (IOException e1) {
			TestLog.debug("[TestCase11l] [execute] Excpetion caught "
					+ "while performing opening a file");
		}
		stall(gamesengineSuite.STALL_TIME);
		return true;
	}

	public void execute() {
		if (testCaseType == 1) {
			try {
				tileset = new Image(byteTileSet, gamesengineSuite
						.getUniqueImageId());
				tl.addTileset(tileset, tileWidth, tileHeight);
				testcasepassed = true;

			} catch (GamesEngineException e) {
				testcasepassed = false;
				TestLog.debug("AFTER CREATING..."
						+ Runtime.getRuntime().freeMemory());
				TestLog.debug("LOG...." + e);
			}
		} else {
			try {
				tileset = new Image(byteTileSet, gamesengineSuite
						.getUniqueImageId());
				tl.addTileset(tileset, tileWidth, tileHeight);
				testcasepassed = false;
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

	public void fileStateChanged(CoreFile cf, int flags) {
		if ((flags & FileListener.FILE_ACQUIRED) == FileListener.FILE_ACQUIRED) {
			try {
				byteTileSet = new byte[(int) cf.length()];
			} catch (Exception e) {
				TestLog
						.debug("[TestCase11l] [fileStateChanged] Exception caught ");
			}
			try {
				cf.read(byteTileSet, 0, byteTileSet.length);
			} catch (IOException e) {
				TestLog
						.debug("[TestCase11l] [fileStateChanged] Exception caught while reading a file");
			}
			tileset = new Image(byteTileSet, gamesengineSuite
					.getUniqueImageId());
			tl = new TiledLayer(row, column, tileWidth, tileHeight, 0, tileset,
					iTileMap, false);
		}
	}

	public void unInit() {

		try {
			coreFile1.close();
		} catch (IOException e) {
			TestLog
					.debug("[TestCase11l] [unInit] IOException"
							+ e.getMessage());
		}
		System.gc();
		tl = null;
	}

}
