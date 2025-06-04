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
 *  Task/Module Name        :   ApplicationCoExistence
 *  File Name               :   TestCase18.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.ApplicationCoExistence;

import com.nds.core.appmgr.Application;
import com.nds.core.appmgr.ApplicationException;
import com.nds.core.appmgr.ApplicationFilter;
import com.nds.core.appmgr.ApplicationList;
import com.nds.core.appmgr.ApplicationManager;
import com.nds.core.appmgr.ApplicationMessage;
import com.nds.core.appmgr.ApplicationMessageListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Destroy of message after retrieval should not thrown any exception
 *
 */
public class TestCase18 extends TestCase implements ApplicationMessageListener {

    private String messageToBeSent = "Message to be sent";

    private boolean isResponseFound = false;

    public boolean init(String sequenceId, TestCaseParam param) {
        return true;
    }

    public void execute() {
        try {
            ApplicationList currentRunningApplicationList = ApplicationManager
                    .getInstance()
                    .getApplicationList(
                            ApplicationCoExistenceUtils
                                    .getApplicationFilter(ApplicationFilter.APP_EXECUTION_MODE_STANDALONE_DEFAULT_MASK));

            Application defaultApplication = (Application) currentRunningApplicationList
                    .get(ApplicationCoExistenceUtils.DEFAULT_APPLICATION_INDEX);

            ApplicationManager.getInstance()
                    .addApplicationMessageListener(this);
            defaultApplication.sendMessage(messageToBeSent.getBytes());
            stall(ApplicationCoExistenceUtils.DEFAULT_WAIT);
        } catch (ApplicationException e) {
            TestLog.debug("Err: ApplicationException" + e.getMessage());
            setResult(FAIL);

        }
    }

    public void unInit() {
        if (!isResponseFound) {
            TestLog
                    .debug("[TestCase17] [unInit] Fail to receieve the message call bcak");
            setResult(FAIL);
        }

        ApplicationManager.getInstance().removeApplicationMessageListener(this);
    }

    public void messageReceived(ApplicationMessage appMessage) {
        isResponseFound = true;
        if (appMessage != null) {
            try {
                appMessage.destroy();
                TestLog
                        .debug("[TestCase18] [messageReceived] Message destroyed successfully");
                setResult(PASS);
            } catch (ApplicationException e) {
                TestLog.debug("Err: ApplicationException" + e.getMessage());
                setResult(FAIL);
            }
        }
    }
}
