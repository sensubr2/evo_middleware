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
 *  File Name               :   TestCase17.java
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
 * Validate the message received is same as the message sent
 *
 */
public class TestCase17 extends TestCase implements ApplicationMessageListener {

    String messageToBeSent = "Message to be sent";
    private boolean isResponseFound;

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
                byte[] messageByteArray = appMessage.getMessage();
                String messageReceived = new String(messageByteArray);

                TestLog
                        .debug("[TestCase17] [messageReceived] Sent message byte array lengh"
                                + messageToBeSent.getBytes().length
                                + " Recieved byte array length"
                                + messageByteArray.length);

                TestLog.debug("[TestCase17] [messageReceived] message sent"
                        + messageToBeSent + "length" + messageReceived.length()
                        + "Message receieved" + messageReceived
                        + "Recieved length" + messageReceived.length());

                if (messageReceived.equals(messageToBeSent)
                        || messageReceived == messageToBeSent) {
                    setResult(PASS);
                } else {
                    TestLog
                            .debug("[TestCase17] [messageReceived] Message recieved is different fromt the message sent ");
                    setResult(FAIL);
                }
            } catch (ApplicationException e) {
                TestLog.debug("Err: ApplicationException" + e.getMessage());
                setResult(FAIL);
            }
        } else {
            TestLog
                    .debug("[TestCase17] [messageReceived] Invalid response found ");
            setResult(FAIL);
        }
    }
}
