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
 *  File Name               :   TestCase13.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.ApplicationCoExistence;

import java.net.MalformedURLException;

import com.nds.core.appmgr.Application;
import com.nds.core.appmgr.ApplicationException;
import com.nds.core.appmgr.ApplicationFilter;
import com.nds.core.appmgr.ApplicationManager;
import com.nds.core.appmgr.ApplicationState;
import com.nds.core.appmgr.ApplicationStateChangeEvent;
import com.nds.core.appmgr.ApplicationStateChangeListener;
import com.nds.core.appmgr.Application.ExecutionMode;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Hide the overlay application
 * 
 * The flow of events is as follows 
 * 
 * <li> 1.Create a application
 *      Callbacks <ul>: Application <b> created </b> for overlay application </ul>
 *
 * </li>
 * <li> 2.Hide the overlay application
 *      Callbacks <ul>: Application <b> unfocus </b> for overlay application </ul>
 *                <ul>: Application <b> focus  </b> for default application </ul>
 *                <ul>: Application <b> hidden notification</b> for overlay application </ul>
 * </li>
 * 
 * State transition of <b> overlay application </b> 
 * Undefined  -> Created  -> Start(Unfocus) -> Focus  -> Hidden -> Stopped
 * 
 */
public class TestCase13 extends TestCase implements
        ApplicationStateChangeListener {

    private Application stateChangedApplication;

    private boolean isApplicationCreatedNotificationRecieved = false;

    private boolean isOverlayAppFocusNotificationRecieved = false;

    private boolean isExceptionCaught = false;

    private boolean isOverlayAppHiddenNotificationRecieved;

    private boolean isEpgUnfocussedNotificationRecieved = false;

    private boolean isFocusReturnedToEpgNotificationRecieved = false;

    public boolean init(String sequenceId, TestCaseParam param) {
        ApplicationManager.getInstance()
                .addApplicationStateChangeListener(this);

        try {
            ApplicationManager.getInstance().createApplication(
                    ApplicationCoExistenceUtils.getApplicationURL());
            stall(ApplicationCoExistenceUtils.DEFAULT_WAIT);
        } catch (ApplicationException e) {
            TestLog.debug("Err: ApplicationException" + e.getMessage());
            isExceptionCaught = true;
        } catch (MalformedURLException e) {
            TestLog.debug("Err: MalformedURLException" + e.getMessage());
            isExceptionCaught = true;
        }

        return !isExceptionCaught;
    }

    public void execute() {
        TestLog.debug("[TestCase13] [execute] Hiding the Application "
                + stateChangedApplication.getExecutionMode());
        try {
            isOverlayAppHiddenNotificationRecieved = stateChangedApplication
                    .hide(Application.NEGOTIABLE);
            stall(ApplicationCoExistenceUtils.DEFAULT_WAIT);
        } catch (ApplicationException e) {
            TestLog.debug("Err: ApplicationException" + e.getMessage());
            setResult(FAIL);
        }
    }

    public void unInit() {
        if (isApplicationCreatedNotificationRecieved
                && isEpgUnfocussedNotificationRecieved
                && isOverlayAppFocusNotificationRecieved
                && isOverlayAppHiddenNotificationRecieved
                && isFocusReturnedToEpgNotificationRecieved) {
            TestLog.debug("[TestCase13] [unInit] Got the required callbacks");
            setResult(PASS);
        } else {
            TestLog
                    .debug("[TestCase13] [unInit] Failed to recieve the required call backs");
            setResult(FAIL);
        }
        ApplicationFilter OverlayApplicationFilter = ApplicationCoExistenceUtils
                .getApplicationFilter(ApplicationFilter.APP_EXECUTION_MODE_OVERLAY_MASK);
        try {
            ApplicationCoExistenceUtils
                    .terminateApplication((Application) ApplicationManager
                            .getInstance()
                            .getApplicationList(OverlayApplicationFilter)
                            .get(
                                    ApplicationCoExistenceUtils.DEFAULT_APPLICATION_INDEX));
        } catch (IndexOutOfBoundsException e) {
            TestLog.debug("Err: IndexOutOfBoundsException" + e.getMessage());
            setResult(FAIL);

        } catch (ApplicationException e) {
            TestLog.debug("Err: ApplicationException" + e.getMessage());
            setResult(FAIL);
        }
        ApplicationManager.getInstance().removeApplicationStateChangeListener(
                this);
    }

    public void applicationStateChanged(
            ApplicationStateChangeEvent appStateEvent) {

        stateChangedApplication = appStateEvent.getApplication();
        int currentState = appStateEvent.getState();
        TestLog.debug("[TestCase13] [applicationStateChanged] response object"
                + appStateEvent);
        TestLog
                .debug("[TestCase13] [applicationStateChanged] callback recieved"
                        + currentState);

        switch (currentState) {

        case ApplicationState.CREATED:
            TestLog
                    .debug("[ApplicationCoExisistance] [applicationStateChanged] Application created"
                            + appStateEvent.getApplication());
            isApplicationCreatedNotificationRecieved = true;
            TestLog.debug("[TestCase13] [applicationStateChanged] "
                    + stateChangedApplication.getName());
            TestLog.debug("[TestCase13] [applicationStateChanged] "
                    + stateChangedApplication.getURI());
            startOverlayApplication();
            break;

        case ApplicationState.FOCUSSED:
            if (!isOverlayAppHiddenNotificationRecieved) {
                if (stateChangedApplication.getExecutionMode() == ExecutionMode.OVERLAY) {
                    TestLog
                            .debug("[TestCase13] [applicationStateChanged] Notification recieved for overlay application ");
                    isOverlayAppFocusNotificationRecieved = true;
                } else {
                    TestLog
                            .debug("[TestCase13] [applicationStateChanged] State change expected "
                                    + "for overlay application, Got callback for default application");
                    setResult(FAIL);
                }
            } else {
                if (stateChangedApplication.getExecutionMode() == ExecutionMode.STANDALONE_DEFAULT) {
                    TestLog
                            .debug("[TestCase13] [applicationStateChanged] Focuss set to "
                                    + "Default application after hiding the overlay application");
                    isFocusReturnedToEpgNotificationRecieved = true;
                }
            }
            break;

        case ApplicationState.HIDDEN:
            TestLog
                    .debug("[TestCase13] [applicationStateChanged] Application Hidden notification recieved");
            if (stateChangedApplication.getExecutionMode() == ExecutionMode.OVERLAY) {
                isOverlayAppHiddenNotificationRecieved = true;
            } else {
                TestLog
                        .debug("[TestCase13] [applicationStateChanged] Hidden notification recived for a invalid application");
                setResult(FAIL);
            }
            break;

        case ApplicationState.UNFOCUSSED:
            TestLog
                    .debug("[TestCase13] [applicationStateChanged] Unfocussed notification recieved for Application"
                            + stateChangedApplication.getURI());
            if (stateChangedApplication.getExecutionMode() == ExecutionMode.STANDALONE_DEFAULT) {
                isEpgUnfocussedNotificationRecieved = true;
            }
            break;

        case ApplicationState.FAILED:
            TestLog
                    .debug("[TestCase13] [applicationStateChanged] Failed to create overlay application");
            setResult(FAIL);
            break;

        default:
            TestLog
                    .debug("[TestCase13] [applicationStateChanged] Invalid response found");
            setResult(FAIL);
            break;
        }
    }

    private void startOverlayApplication() {
        if (stateChangedApplication.getExecutionMode() == ExecutionMode.OVERLAY) {
            try {
                // false = start the application in un focussed state
                boolean startStatus = stateChangedApplication.start();
                TestLog
                        .debug("[TestCase13] [applicationStateChanged] Start application status"
                                + startStatus);
                stall(ApplicationCoExistenceUtils.DEFAULT_WAIT);
            } catch (ApplicationException e) {
                TestLog.debug("Err: ApplicationException" + e.getMessage());
                setResult(FAIL);
            }
        }

    }
}
