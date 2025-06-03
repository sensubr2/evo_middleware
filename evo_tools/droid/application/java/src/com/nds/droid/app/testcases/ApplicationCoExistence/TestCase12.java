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
 *  File Name               :   TestCase12.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.ApplicationCoExistence;

import java.net.MalformedURLException;

import com.nds.core.appmgr.Application;
import com.nds.core.appmgr.ApplicationException;
import com.nds.core.appmgr.ApplicationManager;
import com.nds.core.appmgr.ApplicationState;
import com.nds.core.appmgr.ApplicationStateChangeEvent;
import com.nds.core.appmgr.ApplicationStateChangeListener;
import com.nds.core.appmgr.Application.ExecutionMode;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Create and perform start of the overlay application in the unfocused state
 * 
 * The flow of events is as follows 
 * 
 * <li> 1.Create a application
 *      Callbacks <ul>: Application <b> created </b> for overlay application </ul>
 *                
 * </li>
 * 
 * <li> 2.Start the overlay application in unfocus state
 *      Callbacks <ul>: Application <b> unfocus </b> for overlay application </ul>
 * </li>
 * 
 * State transition of <b> overlay application </b> 
 * Undefined  -> Created  -> Start(Unfocus) -> Focus  -> Stopped
 */
public class TestCase12 extends TestCase implements
        ApplicationStateChangeListener {

    private Application stateChangedApplication;

    private boolean isApplicationCreatedNotificationRecieved = false;

    private boolean isUnFocusNotificationRecieved = false;

    public boolean init(String sequenceId, TestCaseParam param) {
        return true;
    }

    public void execute() {
        ApplicationManager.getInstance()
                .addApplicationStateChangeListener(this);

        try {
            TestLog.debug("[TestCase12] [execute] creating url");
            ApplicationManager.getInstance().createApplication(
                    ApplicationCoExistenceUtils.getApplicationURL());
            stall(ApplicationCoExistenceUtils.DEFAULT_WAIT);
        } catch (ApplicationException e) {
            TestLog.debug("[TestCase12] [execute] " + e.getMessageId());
            setResult(FAIL);
        } catch (MalformedURLException e) {
            e.printStackTrace();
        }

    }

    public void unInit() {
        if (isApplicationCreatedNotificationRecieved
                && isUnFocusNotificationRecieved) {
            TestLog.debug("[TestCase12] [unInit] Got the required callbacks");
            setResult(PASS);
        } else {
            TestLog
                    .debug("[TestCase12] [unInit] Failed to recieve the required call backs");
            setResult(FAIL);
        }

        ApplicationCoExistenceUtils
                .terminateApplication(stateChangedApplication);
        ApplicationManager.getInstance().removeApplicationStateChangeListener(
                this);
    }

    public void applicationStateChanged(
            ApplicationStateChangeEvent appStateEvent) {

        stateChangedApplication = appStateEvent.getApplication();
        int currentState = appStateEvent.getState();

        TestLog
                .debug("[TestCase12] [applicationStateChanged] callback recieved"
                        + currentState);

        switch (currentState) {

        case ApplicationState.CREATED:
            TestLog
                    .debug("[ApplicationCoExisistance] [applicationStateChanged] Application created"
                            + appStateEvent.getApplication());
            isApplicationCreatedNotificationRecieved = true;
            TestLog.debug("[TestCase12] [applicationStateChanged] "
                    + stateChangedApplication.getName());
            TestLog.debug("[TestCase12] [applicationStateChanged] "
                    + stateChangedApplication.getURI());
            startOverlayApplication();
            break;

        case ApplicationState.UNFOCUSSED:
            if (ApplicationCoExistenceUtils
                    .isOverlayApplication(stateChangedApplication)) {
                TestLog
                        .debug("[TestCase12] [applicationStateChanged] Notification recieved for overlay application ");
                isUnFocusNotificationRecieved = true;
            } else {
                TestLog
                        .debug("[TestCase12] [applicationStateChanged] State change expected "
                                + "for overlay application, Got callback for default application");
                setResult(FAIL);
            }
            break;

        case ApplicationState.FAILED:
            TestLog
                    .debug("[TestCase12] [applicationStateChanged] Failed to create overlay application");
            setResult(FAIL);
            break;

        default:
            TestLog
                    .debug("[TestCase12] [applicationStateChanged] Invalid response found");
            setResult(FAIL);
            break;
        }
    }

    private void startOverlayApplication() {
        if (stateChangedApplication.getExecutionMode() == ExecutionMode.OVERLAY) {
            try {
                // false = start the application in un focussed state
                boolean startStatus = stateChangedApplication.start(false);
                TestLog
                        .debug("[TestCase12] [applicationStateChanged] Start application status"
                                + startStatus);
                stall(ApplicationCoExistenceUtils.DEFAULT_WAIT);
            } catch (ApplicationException e) {
                TestLog.debug("Err: ApplicationException" + e.getMessage());
                setResult(FAIL);
            }
        }

    }
}
