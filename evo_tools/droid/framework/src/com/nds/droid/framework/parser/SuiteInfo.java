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
 *  Task/Module Name    :  com.nds.droid.framework.parser.SuiteInfo
 *  File Name           :  SuiteInfo.java
 *  Author              :  Uvaraja Pandian
 *
 *****************************************************************************
 */
package com.nds.droid.framework.parser;

import java.util.Vector;

import com.nds.droid.framework.util.TestLog;

public class SuiteInfo {
	private Vector parameterVector = null;

	private GFXPropertyInfo propertyInfo = null;

	private String name = null;

	private String desc = null;

	public SuiteInfo() {
		TestLog.fwLog("Entering TestCaseInfo : constructor");
		parameterVector = new Vector();
	}

	public Vector getParameterVector() {
		TestLog.fwLog("Entering TestCaseInfo : getSequenceVector");
		return parameterVector;
	}

	public void setPropertyInfo(GFXPropertyInfo prop) {
		this.propertyInfo = prop;
	}

	public GFXPropertyInfo getPropertyInfo() {
		return propertyInfo;
	}

	public void addParameter(ParameterInfo param) {
		TestLog.fwLog("Entering TestCaseInfo : addSequenceVO");
		parameterVector.addElement(param);
	}

	public String getName() {
		TestLog.fwLog("Entering TestCaseInfo : getName");
		return name;
	}

	public void setName(String name) {
		TestLog.fwLog("Entering TestCaseInfo : setName");
		this.name = name;
	}

	public String getDesc() {
		TestLog.fwLog("Entering TestCaseInfo : getDesc");
		return desc;
	}

	public void setDesc(String desc) {
		TestLog.fwLog("Entering TestCaseInfo : setDesc");
		this.desc = desc;
	}

	public void cleanup() {
		TestLog.fwLog("Entering TestCaseInfo : cleanup");
		if (name != null) {
			name = null;
		}
		if (desc != null) {
			desc = null;
		}
		if (parameterVector != null) {
			parameterVector.removeAllElements();
			parameterVector = null;
		}
		if (propertyInfo != null) {
			propertyInfo = null;
		}
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see java.lang.Object#toString()
	 */

	public String toString() {
		return "SuiteInfo [parameterVector=" + parameterVector
				+ ", propertyInfo=" + propertyInfo + ", name=" + name
				+ ", desc=" + desc + "]";
	}

}
