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
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name		:  VOD
 *  File Name           	:  VodTestCase2.java
 *  Author              	:  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.vod;

import com.nds.core.ip.ServerInfo;
import com.nds.core.ip.ServerInfoList;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Set OIG Server to be used for sending the Catalog, Classification, Asset
 * request
 * 
 */
public class VodTestCase2 extends TestCase {

    public boolean init(String sequenceId, TestCaseParam param) {

        if ((vodSuite.serverInfoList == null || !(vodSuite.serverInfoList
                .size() > 0))) {
            TestLog.debug("[VodTestCase2] [init] No server found ");
            setResult(FAIL);
            return false;
        }
        return true;
    }

    public void execute() {
        ServerInfoList serverList = vodSuite.serverInfoList;
        ServerInfo serverInfo = (ServerInfo) serverList
                .elementAt(vodSuite.DEFAULT_SERVER_INDEX);
        vodSuite.oigInstance.setOIGServerInfo(serverInfo);
    }

    public void unInit() {

        if (vodSuite.oigInstance.getOIGServerInfo() != null) {
            setResult(PASS);
        } else {
            TestLog.debug("Server to be used is not set");
            setResult(FAIL);
        }

    }
}