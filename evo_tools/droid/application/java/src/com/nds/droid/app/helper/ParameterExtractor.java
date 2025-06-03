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
 *  Task/Module Name    :  com.nds.droid.app.helper 
 *  File Name           :  ParameterExtractor.java
 *  Author              :  basavantak
 *
 *****************************************************************************
 */
package com.nds.droid.app.helper;

import java.util.Vector;

import com.nds.droid.framework.parser.ParameterInfo;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * @author basavantak
 * 
 *         TODO To change the template for this generated type comment go to
 *         Window - Preferences - Java - Code Style - Code Templates
 */
public class ParameterExtractor {

    public static int getIntParamValue(TestCaseParam tcp, String paramName)
	    throws IllegalArgumentException {
	String value = null;
	int intvalue ;


	TestLog.debug("Inside ParameterExtractor: getIntParamValue");

	value = getParamValue(tcp, paramName);

	if (value != null) {
	    intvalue = Integer.parseInt(value);
	} else {
	    throw new IllegalArgumentException(
		    "Unknow paramter paramName to getIntParamValue");
	}

	return intvalue;
    }

    public static int getIntParamValue(TestCaseParam tcp, String paramName,
	    int radix) throws IllegalArgumentException {
	String intString;
	int intvalue = -1;
	String value = null;
	String hexBase = "0x";
	String octalBase = "0";

	TestLog.debug("Inside ParameterExtractor: getIntParamValue with radix");

	intString = getParamValue(tcp, paramName);

	/*
	 * If Hex number remove '0x' from begining, if octal number remove '0'
	 * from begining
	 */
	if (radix == 16) {
	    if ((intString.substring(0, 2).equals(hexBase))) {
		value = intString.substring(2);
	    } else {
		value = intString;
	    }
	} else if (radix == 8) {
	    if ((intString.substring(0, 1).equals(octalBase))) {
		value = intString.substring(1);
	    } else {
		value = intString;
	    }
	}

	if (value != null) {
	    intvalue = Integer.parseInt(value, radix);
	} else {
	    throw new IllegalArgumentException(
		    "Unknow paramter paramName to getIntParamValue");
	}

	return intvalue;
    }

    public static String getStringParamValue(TestCaseParam tcp, String paramName) {
	TestLog.debug("Inside ParameterExtractor: getStringParamValue");
	return getParamValue(tcp, paramName);
    }

    private static String getParamValue(TestCaseParam tcp, String paramName) {

	Vector paramVector = null;
	String value = null;
	int size = 0;
	int i = 0;

	TestLog.debug("Inside ParameterExtractor: getParamValue");
	paramVector = tcp.getParamVector();
	size = paramVector.size();

	for (i = 0; i < size; i++) {
	    ParameterInfo paramVO = (ParameterInfo) paramVector.elementAt(i);
	    String name = paramVO.getName();

	    if (name.equals(paramName)) {
		value = paramVO.getValue();
		break;
	    }
	}

	return value;
    }
}
