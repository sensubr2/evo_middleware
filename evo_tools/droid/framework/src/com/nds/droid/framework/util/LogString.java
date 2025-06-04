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
 *  Task/Module Name    :  com.nds.droid.framework.util.LogString
 *  File Name           :  LogString.java
 *  Author              :  basavantak
 *
 *****************************************************************************/
package com.nds.droid.framework.util;

public class LogString {

    public static final int DEBUGLOG = 1;
    public static final int INFOLOG = 2;
    
    private int logType;
    private String log;

    public LogString(String log, int logType) {
	this.log = log;
	this.logType = logType;
    }

    public String getLogString() {
	return log;
    }

    public int getLogType() {
	return logType;
    }
}
