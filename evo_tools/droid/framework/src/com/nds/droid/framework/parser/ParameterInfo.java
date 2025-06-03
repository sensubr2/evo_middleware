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
 *  Task/Module Name    :  com.nds.droid.framework.parser.ParameterInfo
 *  File Name           :  ParameterInfo.java
 *  Author              :  marimuthup & basavantak
 *
 *****************************************************************************
 */

package com.nds.droid.framework.parser;

import com.nds.droid.framework.util.TestLog;

/**
 * Parameter - Vector Object that represents each Parameter tag and its
 * attributes
 * 
 * @author marimuthup
 * 
 */
public class ParameterInfo {

    private String name;

    private String desc;

    private String type;

    private String value;

    public ParameterInfo() {
	TestLog.fwLog("Entering ParameterInfo: constructor");
    }

    public ParameterInfo(String paramName, String paramDesc,
	    String paramDataType, boolean isParamDataAnArray) {
	TestLog.fwLog("Entering ParameterInfo: constructor");

	name = paramName;
	desc = paramDesc;
	type = paramDataType;
    }

    /*
     * This is usefull only in debugging public void display() {
     * TestLog.fwLog("--------------"); TestLog.fwLog("   PARAM-VO");
     * TestLog.fwLog("--------------"); TestLog.fwLog("Name  : " + name);
     * TestLog.fwLog("Desc  : " + desc); TestLog.fwLog("Type  : " + type);
     * TestLog.fwLog("Value : " + value); }
     */

    public String getDesc() {
	return desc;
    }

    public void setDesc(String desc) {
	this.desc = desc;
    }

    public String getName() {
	return name;
    }

    public void setName(String name) {
	this.name = name;
    }

    public String getType() {
	return type;
    }

    public void setType(String type) {
	this.type = type;
    }

    public String getValue() {
	return value;
    }

    public void setValue(String value) {
	this.value = value;
    }

    public void cleanup() {
	TestLog.fwLog("Entering ParameterInfo: cleanup");
	if (name != null) {
	    name = null;
	}
	if (desc != null) {
	    desc = null;
	}
	if (type != null) {
	    type = null;
	}
	if (value != null) {
	    value = null;
	}
    }

    public String toString() {
	return "[name, desc, type, value] [" + name + ", " + desc + ", " + type
		+ ", " + value + "]";
    }

}
