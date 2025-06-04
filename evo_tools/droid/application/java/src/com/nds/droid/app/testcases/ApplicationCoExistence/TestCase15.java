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
 *  File Name               :   TestCase15.java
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
 * Send a message to default application and wait for the call back of message
 * received. 
 *
 */
public class TestCase15 extends TestCase implements ApplicationMessageListener {

    private boolean isMessageRecieved;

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
            String messageToBeSent = "Test Message";
            defaultApplication.sendMessage(messageToBeSent.getBytes());
            stall(ApplicationCoExistenceUtils.DEFAULT_WAIT);

        } catch (ApplicationException e) {
            TestLog.debug("Err: ApplicationException" + e.getMessage());
            setResult(FAIL);

        }
    }

    public void unInit() {
        if (isMessageRecieved) {
            setResult(PASS);
        } else {
            TestLog
                    .debug("[TestCase15] [unInit] Failled to recieve callback for message");
            setResult(FAIL);
        }

        ApplicationManager.getInstance().removeApplicationMessageListener(this);
    }

    public void messageReceived(ApplicationMessage appMessage) {
        if (appMessage != null) {
            TestLog
                    .debug("[TestCase15] [messageReceived] Recieved callback for message ");
            isMessageRecieved = true;
        } else {
            TestLog
                    .debug("[TestCase15] [messageReceived] Callback obtained with null message object");
            setResult(FAIL);
        }
    }
}
