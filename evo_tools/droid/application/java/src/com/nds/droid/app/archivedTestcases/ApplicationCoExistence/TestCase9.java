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
 *  File Name               :   TestCase9.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.ApplicationCoExistence;

import java.net.MalformedURLException;

import com.nds.core.appmgr.Application;
import com.nds.core.appmgr.ApplicationException;
import com.nds.core.appmgr.ApplicationList;
import com.nds.core.appmgr.ApplicationManager;
import com.nds.core.appmgr.ApplicationState;
import com.nds.core.appmgr.ApplicationStateChangeEvent;
import com.nds.core.appmgr.ApplicationStateChangeListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Retrieval of mandatory application information from the running application list
 * should not thrown any exception 
 */
public class TestCase9 extends TestCase implements
        ApplicationStateChangeListener {

    private Application stateChangedApplication;

    private boolean isExceptionCaught = false;

    public boolean init(String sequenceId, TestCaseParam param) {
        ApplicationManager.getInstance()
                .addApplicationStateChangeListener(this);
        try {

            ApplicationManager.getInstance().createApplication(
                    ApplicationCoExistenceUtils.getApplicationURL());
            stall(ApplicationCoExistenceUtils.DEFAULT_WAIT);
        } catch (ApplicationException e) {
            TestLog.debug("[TestCase9] [execute] " + e.getMessageId());
            isExceptionCaught = true;
        } catch (MalformedURLException e) {
            isExceptionCaught = true;
        }
        return !isExceptionCaught;
    }

    public void execute() {

        try {
            ApplicationList currentRunningApplicationList = ApplicationManager
                    .getInstance().getApplicationList();
            for (int currentApplicationIndex = 0; currentApplicationIndex < currentRunningApplicationList
                    .size(); currentApplicationIndex++) {
                Application currentApplication = (Application) currentRunningApplicationList
                        .get(currentApplicationIndex);

                int currentExecutionMode = currentApplication
                        .getExecutionMode();
                String currentApplicationURI = currentApplication.getURI();
                int applicationID = currentApplication.getApplicationId();
                int currentState = currentApplication.getState();
                TestLog.debug("[TestCase9] [execute] Application URI"
                        + currentApplicationURI + currentExecutionMode
                        + applicationID + currentState);
            }
            setResult(PASS);
        } catch (ApplicationException e) {
            TestLog.debug("Err: ApplicationException" + e.getMessage());
            setResult(FAIL);

        }
    }

    public void unInit() {
        ApplicationCoExistenceUtils
                .terminateApplication(stateChangedApplication);
        ApplicationManager.getInstance().removeApplicationStateChangeListener(
                this);
    }

    public void applicationStateChanged(
            ApplicationStateChangeEvent appStateEvent) {

        stateChangedApplication = appStateEvent.getApplication();

        TestLog.debug("[TestCase9] [applicationStateChanged] callback recieved"
                + appStateEvent.getState());
        stall(100);
        if (appStateEvent.getState() == ApplicationState.CREATED) {
            TestLog
                    .debug("[ApplicationCoExisistance] [applicationStateChanged] Application created"
                            + appStateEvent.getApplication());
        } else if (appStateEvent.getState() == ApplicationState.FAILED) {
            TestLog
                    .debug("[TestCase9] [applicationStateChanged] Application creation failed");
            setResult(FAIL);
        } else {
            TestLog
                    .debug("[TestCase9] [applicationStateChanged] Invalid application notification");
        }
    }

}
