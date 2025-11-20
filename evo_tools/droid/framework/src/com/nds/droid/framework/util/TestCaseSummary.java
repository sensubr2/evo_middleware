/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.droid.framework.util.TestCaseSummary
 *  File Name           :  TestCaseSummary.java
 *  Author              :  basavantak & prashanthnh
 *
 *****************************************************************************
 */

package com.nds.droid.framework.util;

import java.util.Vector;

/**
 * @author prashanthnh
 * 
 *         TODO To change the template for this generated type comment go to
 *         Window - Preferences - Java - Code Style - Code Templates
 */
public class TestCaseSummary {

    public Vector TScenarios;

    public String TTestCaseID;

    public int TResult = TestResult.TC_ERROR;

    public boolean memoryLeak = false;

    public long startTime = 0;

    public long endTime = 0;
}
