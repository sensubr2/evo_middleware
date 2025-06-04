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
 *  File Name               :  TestCase27d.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.sprite.ArcSprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Validate the alignment set for ARC sprite
 */
public class TestCase27e extends TestCase {

	private ArcSprite arcSprite;

	private int alignmentToBeSet;

	public boolean init(String sequenceId, TestCaseParam param) {
		arcSprite = new ArcSprite(50, 50, 90, 90, true);
		alignmentToBeSet = ParameterExtractor.getIntParamValue(param,
				"alignment");
		return true;
	}

	public void execute() {

		if (alignmentToBeSet > 0) {
			try {
				arcSprite.setAlignment(alignmentToBeSet);
				
				if (arcSprite.getAlignment() == alignmentToBeSet) {
					setResult(PASS);
				} else {
					TestLog
							.debug("[TestCase27e] [execute] expected alignment valiue is "
									+ alignmentToBeSet
									+ "actual alignment "
									+ arcSprite.getAlignment());
					setResult(FAIL);

				}
			} catch (GamesEngineException e) {
				TestLog
						.debug("[TestCase27e] [execute] GamesEngineException while drwing arc sprite to canavas"
								+ e.getErrorMessage());
				setResult(FAIL);
			}
		} else {
			try {
				arcSprite.setAlignment(alignmentToBeSet);
				TestLog.debug("[TestCase27e] [execute] Expected exception when negative value is passed");
				setResult(FAIL);
			}catch (GamesEngineException e) {
				TestLog.debug("[TestCase27e] [execute] game engne exception caught Test case passed" + e.getErrorMessage());
				setResult(PASS);
			}
		}
	}

	public void unInit() {
		System.gc();
	}

}
