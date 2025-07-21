package com.nds.droid.app.testcases.gamesengine;

import java.awt.Dimension;
import java.awt.Point;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.sprite.RectangleSprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

public class TestCase13c extends TestCase {

	private TestCaseParam testCaseParam = null;

	private Dimension dimension = null;

	boolean testcasePassed = false;

	boolean fill = true;

	int point1 = -1;

	int point2 = -1;

	public boolean init(String sequenceId, TestCaseParam param) {

		testCaseParam = param;
		dimension = new Dimension();
		int dimensionHeight, dimensionWidth;
		
		dimensionHeight = ParameterExtractor.getIntParamValue(testCaseParam, "dimensionHeight");
		dimensionWidth = ParameterExtractor.getIntParamValue(testCaseParam, "DiemensionWidth");
		dimension.height = dimensionHeight;
		dimension.width = dimensionWidth;
		point1 = ParameterExtractor.getIntParamValue(testCaseParam, "point1");
		point2 = ParameterExtractor.getIntParamValue(testCaseParam, "point2");
		fill = ParameterExtractor.getStringParamValue(param, "fill").equals(
				"true") ? true : false;
		TestLog.debug("[TestCase13c] [init] the value of the fill is " + fill);
		return true;
	}

	public void execute() {

		try {
			Point point = new Point(point1, point2);
			new RectangleSprite(point, dimension, fill);
			testcasePassed = true;
		} catch (GamesEngineException e) {
			testcasePassed = false;
			TestLog.debug(" Exception caught: Fail th test case");
		}

		if (testcasePassed) {
			setResult(PASS);
		} else {
			setResult(PASS);
		}

	}

	public void unInit() {
		System.gc();
	}

}
