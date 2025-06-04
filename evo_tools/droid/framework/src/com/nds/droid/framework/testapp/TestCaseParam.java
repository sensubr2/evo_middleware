/* ***************************************************************************
 * Created on Jan 20, 2009
 *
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
 *  Task/Module Name    :  com.nds.droid.framework.testapp.TestCaseParam
 *  File Name           :  TestCaseParam.java
 *  Author              :  prashanthnh
 *
 *****************************************************************************
 */
package com.nds.droid.framework.testapp;

import java.util.Vector;

import com.nds.droid.framework.parser.ImageProperties;
import com.nds.droid.framework.parser.SequenceInfo;
import com.nds.droid.framework.util.TestLog;

/**
 * TestCaseParam - object representation of a test case and its paramSet(s)
 * 
 * @author marimuthup
 */

public class TestCaseParam {

    public Vector paramVector; // Actual Params to be supplied to
    public ImageProperties imageProperties = null;
    
    public ImageProperties getImageProperties() {
		return imageProperties;
	}

    public TestCaseParam(SequenceInfo sequenceInfo) {
		TestLog.fwLog("Entering TestCaseParam constructor");
	
		paramVector = sequenceInfo.getParameterVector();
		imageProperties = sequenceInfo.getImageProperties();
    }

    public TestCaseParam(Vector paramVector) {
    	TestLog.fwLog("Entering TestCaseParam constructor");

    	this.paramVector = paramVector;
    }

    public Vector getParamVector() {
		TestLog.fwLog("Entering TestCaseParam : getParamVector");
		return paramVector;
    }
}
