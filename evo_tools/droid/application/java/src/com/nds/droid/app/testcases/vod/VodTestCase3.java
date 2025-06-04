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
 *  File Name           	:  VodTestCase3.java
 *  Author              	:  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.vod;

import java.net.MalformedURLException;

import com.nds.core.ip.IPException;
import com.nds.core.ip.ServerInfo;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Retrieve the Following Server Information 1. Name 2. Protocol 3. Port No 4.
 * User Info 5. Get URL
 * 
 */
public class VodTestCase3 extends TestCase {

    /* ServerInfo object having the server details */
    private ServerInfo serverInfo;

    public boolean init(String sequenceId, TestCaseParam param) {

        if ((vodSuite.serverInfoList == null || !(vodSuite.serverInfoList
                .size() > 0))) {
            TestLog.debug("[VodTestCase6] [init] No server found ");
            return false;
        }
        return true;
    }

    public void execute() {
        serverInfo = (ServerInfo) vodSuite.serverInfoList
                .elementAt(vodSuite.DEFAULT_SERVER_INDEX);
        try {

            TestLog.debug("[VodTestCase3] [execute] Server name: "
                    + serverInfo.getName());
            TestLog.debug("[VodTestCase3] [execute] Server Protocol: "
                    + serverInfo.getProtocol());
            TestLog.debug("[VodTestCase3] [execute] Server Port No: "
                    + serverInfo.getPortNumber());
            TestLog.debug("[VodTestCase3] [execute] Server User Info: "
                    + serverInfo.getUserInfo());
            TestLog.debug("[VodTestCase3] [execute] Server URL: "
                    + serverInfo.getURL());
            setResult(PASS);
        } catch (MalformedURLException e) {
            TestLog.debug("Err: MalformedURLException " + e.getMessage());
            setResult(FAIL);
        } catch (IPException e) {
            TestLog.debug("Err: IPException" + e.getMessage());
            setResult(FAIL);
        }
    }

    public void unInit() {
        if (serverInfo == null) {
            TestLog
                    .debug("[VodTestCase3] [unInit] Server information not available");
            setResult(FAIL);
        }
    }

}
