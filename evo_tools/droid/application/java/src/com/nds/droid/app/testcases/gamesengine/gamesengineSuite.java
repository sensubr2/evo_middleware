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
 *  Task/Module Name        :  VOD
 *  File Name               :  gamesengineSuite.java.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import java.awt.Point;

import com.nds.core.gamesengine.sprite.ArcSprite;
import com.nds.core.gamesengine.sprite.LineSprite;
import com.nds.core.gamesengine.sprite.PolySprite;
import com.nds.core.gamesengine.sprite.RectangleSprite;
import com.nds.core.gamesengine.sprite.Sprite;
import com.nds.core.gamesengine.sprite.TextSprite;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

public class gamesengineSuite extends Suite {

	private static int id = 0;
	public static final int STALL_TIME = 1000;

	public void init(TestCaseParam param) {
	}

	public void unInit() {
	}

	public static int getUniqueImageId() {
		id++;
		return id;
	}

	public static Sprite getSpriteToBeTested(int spriteID) {

		Point[] points = { new Point(0, 2), new Point(10, 20),
				new Point(20, 25), new Point(18, 20), new Point(0, 35) };

		Sprite currentSprite = null;

		switch (spriteID) {

		case 1:
			currentSprite = new ArcSprite(50, 50, 90, 90, true);
			TestLog.debug("[gamesengineSuite] [getSpriteToBeTested] ARC sprite");
			break;

		case 2:
			currentSprite = new TextSprite("Sample Sprite");
			TestLog.debug("[gamesengineSuite] [getSpriteToBeTested] TextSprite sprite");
			break;

		case 3:
			currentSprite = new LineSprite(10, 50, 30, 75);
			TestLog.debug("[gamesengineSuite] [getSpriteToBeTested] Line Sprite");
			break;

		case 4:
			currentSprite = new RectangleSprite(10, 20, 30, 40, false);
			TestLog.debug("[gamesengineSuite] [getSpriteToBeTested] Rectangle Sprite");
			break;

		case 5:
			currentSprite = new PolySprite(points, true);
			TestLog.debug("[gamesengineSuite] [getSpriteToBeTested] Poly Sprite");
			break;

		}

		return currentSprite;
	}

}
