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
 *  File Name               :   TestCase16.java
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
 * Send a message to default application and validate the information of the 
 * received message
 *
 */
public class TestCase16 extends TestCase implements ApplicationMessageListener {

    private boolean isInvalidResponseFound = false;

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
            if (currentRunningApplicationList != null
                    && currentRunningApplicationList.size() > 0) {
                Application defaultApplication = (Application) currentRunningApplicationList
                        .get(ApplicationCoExistenceUtils.DEFAULT_APPLICATION_INDEX);
                ApplicationManager.getInstance().addApplicationMessageListener(
                        this);
                String messageToBeSent = "Test Message";
                defaultApplication.sendMessage(messageToBeSent.getBytes());
                stall(ApplicationCoExistenceUtils.DEFAULT_WAIT);
            }
        } catch (ApplicationException e) {
            TestLog.debug("Err: ApplicationException" + e.getMessage());
            setResult(FAIL);

        }
    }

    public void unInit() {
        if (isInvalidResponseFound) {
            TestLog
                    .debug("[TestCase16] [unInit] Required information not found");
            setResult(FAIL);
        } else {
            setResult(PASS);
        }
        ApplicationManager.getInstance().removeApplicationMessageListener(this);
    }

    public void messageReceived(ApplicationMessage appMessage) {
        if (appMessage != null) {

            try {
                String message = new String(appMessage.getMessage());

                // Check if the message obtained is not null
                if (message != null) {
                    TestLog
                            .debug("[TestCase16] [messageReceived] Recieved message"
                                    + message);
                } else {
                    TestLog
                            .debug("[TestCase16] [messageReceived] Message recieved is null");
                    isInvalidResponseFound = true;
                }

                // Provider id should be valid

                int providerId = -1;
                providerId = appMessage.getProviderID();

                if (providerId != -1) {
                    TestLog.debug("[TestCase16] [messageReceived] Provider Id"
                            + providerId);
                } else {
                    TestLog
                            .debug("[TestCase16] [messageReceived] Invalid provider id found");
                    isInvalidResponseFound = true;
                }

                // Sender application id should be valid
                int senderApplicationId = -1;
                senderApplicationId = appMessage.getSenderApplicationID();

                if (senderApplicationId != -1) {
                    TestLog
                            .debug("[TestCase16] [messageReceived] Application id"
                                    + senderApplicationId);
                } else {
                    TestLog
                            .debug("[TestCase16] [messageReceived] Invalid application id found"
                                    + senderApplicationId);
                    isInvalidResponseFound = true;
                }
            } catch (ApplicationException e) {
                TestLog.debug("Err: ApplicationException" + e.getMessage());
                setResult(FAIL);
            }

        }
    }
}
