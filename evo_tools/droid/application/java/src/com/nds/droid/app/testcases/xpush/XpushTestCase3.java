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
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   xpush
 *  File Name               :   XpushTestCase3.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.xpush;

import com.nds.core.epg.system.DiskControlImpl;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.DiskException;
import com.nds.epg.system.DiskPartitionType;

/**
 * Testcase to find Network Disk information
 * 
 */
public class XpushTestCase3 extends TestCase {

    private int TOTAL_DISK_SIZE = 0;

    private int FREE_SPACE = 2;

    private int USED_SPACE = 1;

    public boolean init(String sequenceId, TestCaseParam param) {
        return true;
    }

    public void execute() {
        try {
            DiskControlImpl diskHandler = new DiskControlImpl();

            TestLog.debug("[XpushTestCase3] [execute] Total Disk size "
                    + diskHandler.getDiskSize(DiskPartitionType.NETWORK,
                            TOTAL_DISK_SIZE));
            TestLog
                    .debug("[XpushTestCase3] [execute] Free space avaialble on the network quota"
                            + diskHandler.getDiskSize(
                                    DiskPartitionType.NETWORK, FREE_SPACE));
            TestLog
                    .debug("[XpushTestCase3] [execute] Total used space on the network quota"
                            + diskHandler.getDiskSize(
                                    DiskPartitionType.NETWORK, USED_SPACE));
            setResult(PASS);
        } catch (DiskException e) {
            TestLog.debug("Err: DiskException" + e.getMessage()
                    + e.getExceptionId());
            setResult(FAIL);
        } catch (InvalidParameterException e) {
            TestLog.debug("Err: InvalidParameterException" + e.getMessage());
            setResult(FAIL);
        }
    }

    public void unInit() {
        TestLog.debug("[XpushTestCase3] [unInit] ");
    }

}
