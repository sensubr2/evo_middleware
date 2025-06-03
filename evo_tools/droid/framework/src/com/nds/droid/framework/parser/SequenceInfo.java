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
 *  Task/Module Name    :  com.nds.droid.framework.parser.SequenceInfo
 *  File Name           :  SequenceInfo.java
 *  Author              :  marimuthup
 *
 *****************************************************************************
 */

package com.nds.droid.framework.parser;

import java.util.Vector;

import com.nds.droid.framework.util.TestLog;

/**
 * SequenceInfo - value object that represents Sequence tag and its attributes
 * one sequence can have one or more param
 * 
 * @author marimuthup
 * 
 */
public class SequenceInfo {

    private Vector parameterVector = null;

    private ImageProperties imageProperties = null;
    private String name = null;

    private String desc = null;

    private boolean enable = false;

    public SequenceInfo() {
    	TestLog.fwLog("Entering SequenceInfo: constructor");
    	parameterVector = new Vector();
    }

    public Vector getParameterVector() {
    	return parameterVector;
    }

	public ImageProperties getImageProperties() {
		return imageProperties;
	}

	public void setImageProperties(ImageProperties infoParam) {
		this.imageProperties = infoParam; 
	}

    public void addParameter(ParameterInfo parameter) {
    	parameterVector.addElement(parameter);
    }

    public String getName() {
    	return name;
    }

    public void setName(String name) {
    	this.name = name;
    }

    public String getDesc() {
    	return desc;
    }

    public void setDesc(String desc) {
    	this.desc = desc;
    }

    public boolean isEnable() {
    	return enable;
    }

    public void setEnable(boolean enable) {
    	this.enable = enable;
    }

    public void cleanup() {
		TestLog.fwLog("Entering SequenceInfo cleanup");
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
		
		if(imageProperties != null){
			imageProperties = null;
		}
    }
}
