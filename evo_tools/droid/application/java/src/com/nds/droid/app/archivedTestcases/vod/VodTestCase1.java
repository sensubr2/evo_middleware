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
 *  File Name           	:  VodTestCase1.java
 *  Author              	:  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.vod;

import com.nds.core.ip.ServerInfoList;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Test case to retrieve the available OIG Servers. The list contains server
 * list to which all the subsequent requests(Catalog, Classifications, Assets)
 * will be made.
 * 
 */
public class VodTestCase1 extends TestCase {

    /**
     * Initialization of the input parameters
     */
    public boolean init(String SequenceId, TestCaseParam param) {
        TestLog.debug("[VOD TestCase1][Init]");
        ServerInfoList serverInfoList = vodSuite.oigInstance
                .getServerInfoList();
        if (serverInfoList == null) {
            TestLog.debug("[VodTestCase1] [execute] waiting");
            stall(vodSuite.DEFAULT_WAIT);
        }
        return true;
    }

    public void execute() {
        ServerInfoList serverInfoList = vodSuite.oigInstance
                .getServerInfoList();
        if (serverInfoList != null && serverInfoList.size() > 0) {
            setResult(PASS);
            TestLog
                    .debug("[VodTestCase1] [execute] The size of the server list is "
                            + serverInfoList.size());
        }
    }

    public void unInit() {
    }
}
