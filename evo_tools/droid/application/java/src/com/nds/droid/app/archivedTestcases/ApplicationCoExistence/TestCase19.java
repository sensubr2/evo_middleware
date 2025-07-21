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
 *  File Name               :   TestCase19.java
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
 * 
 * Validate the call backs and boolean values of the application operations
 * 
 * The flow of events is as follows 
 * 
 * <li> 1.Create a application
 *      Callbacks <ul>: Application <b> created </b> for overlay application </ul>
 *</li>
 *
 * <li> 2.Hide the overlay application
 *      Callbacks <ul>: Application <b> unfocus </b> for overlay application </ul>
 *                <ul>: Application <b> focus  </b> for default application </ul>
 *                <ul>: Application <b> hidden notification</b> for overlay application </ul>
 * </li>
 * 
 *<li> 3.Restore overlay application
 *      Callbacks <ul>: Application <b> unfocuss </b> for default application </ul>
 *                <ul>: Application <b> focuss </b> for overlay application   </ul>
 * </li>
 * 
 * 
 */
public class TestCase19 extends TestCase implements
        ApplicationStateChangeListener {

    private Application stateChangedApplication;

    private boolean isExceptionCaught = false;

    private boolean isApplicationCreatedNotificationRecieved = false;

    private boolean isOverlayAppFocussed = false;

    private boolean isOverlayAppHiddenNotificationRecieved = false;

    private boolean isEpgUnfocussed = false;

    private int callbackCount = 0;

    private boolean isFocusSetToEpg = false;

    private boolean isFocusReturnedToOVerlay = false;

    private boolean startStatus = false;

    private boolean hideStatus = false;

    private boolean restoreStatus = false;

    private boolean terminateStatus = false;

    public boolean init(String sequenceId, TestCaseParam param) {
        ApplicationManager.getInstance()
                .addApplicationStateChangeListener(this);

        try {
            TestLog.debug("[TestCase19] [execute] creating url");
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
        TestLog.debug("[TestCase19] [execute] Hiding the Application "
                + stateChangedApplication.getExecutionMode());
        try {
            hideStatus = isOverlayAppHiddenNotificationRecieved = stateChangedApplication
                    .hide(Application.NEGOTIABLE);
            stall(ApplicationCoExistenceUtils.DEFAULT_WAIT);
        } catch (ApplicationException e) {
            TestLog.debug("Err: ApplicationException" + e.getMessage());
            setResult(FAIL);
        }
    }

    public void unInit() {
        if (isApplicationCreatedNotificationRecieved && isOverlayAppFocussed
                && isOverlayAppHiddenNotificationRecieved && isFocusSetToEpg
                && isEpgUnfocussed && isFocusReturnedToOVerlay) {
            TestLog.debug("[TestCase19] [unInit] Got the required callbacks");
            setResult(PASS);
        } else {
            TestLog
                    .debug("[TestCase19] [unInit] Failed to recieve the required call backs");
            setResult(FAIL);
        }

        try {
            terminateStatus = stateChangedApplication.terminate();
        } catch (ApplicationException e) {
            TestLog.debug("Err: ApplicationException" + e.getMessage());
            setResult(FAIL);

        }

        validateBooleanValues();
        ApplicationManager.getInstance().removeApplicationStateChangeListener(
                this);
    }

    public void applicationStateChanged(
            ApplicationStateChangeEvent appStateEvent) {

        stateChangedApplication = appStateEvent.getApplication();
        int currentState = appStateEvent.getState();
        TestLog
                .debug("[TestCase19] [applicationStateChanged] callback recieved"
                        + currentState
                        + "State changed application "
                        + stateChangedApplication.getURI());

        switch (currentState) {

        case ApplicationState.CREATED:
            TestLog
                    .debug("[ApplicationCoExisistance] [applicationStateChanged] Application created"
                            + appStateEvent.getApplication());
            isApplicationCreatedNotificationRecieved = true;
            TestLog.debug("[TestCase19] [applicationStateChanged] "
                    + stateChangedApplication.getName());
            TestLog.debug("[TestCase19] [applicationStateChanged] "
                    + stateChangedApplication.getURI());
            startOverlayApplication();
            break;

        case ApplicationState.FOCUSSED:
            if (!isOverlayAppHiddenNotificationRecieved) {
                if (ApplicationCoExistenceUtils
                        .isOverlayApplication(stateChangedApplication)) {
                    TestLog
                            .debug("[TestCase19] [applicationStateChanged] Notification recieved for overlay application "
                                    + callbackCount);
                    isOverlayAppFocussed = true;
                } else {
                    TestLog
                            .debug("[TestCase19] [applicationStateChanged] Invalid application recieved focucusse notification");
                }
            } else {
                if (ApplicationCoExistenceUtils
                        .isDefaultApplication(stateChangedApplication)) {
                    TestLog
                            .debug("[TestCase13] [applicationStateChanged] Focuss set to "
                                    + "Default application after hiding the overlay application");
                    isFocusSetToEpg = true;
                } else if (ApplicationCoExistenceUtils
                        .isOverlayApplication(stateChangedApplication)) {
                    TestLog
                            .debug("[TestCase19] [applicationStateChanged] Focust set to overlay application after restoring the application");
                    isFocusReturnedToOVerlay = true;
                } else {
                    TestLog
                            .debug("[TestCase19] [applicationStateChanged] Invalid application recieved focucusse notification");
                }
            }
            break;

        case ApplicationState.HIDDEN:
            TestLog
                    .debug("[TestCase19] [applicationStateChanged] Application Hidden notification recieved");
            if (stateChangedApplication.getExecutionMode() == ExecutionMode.OVERLAY) {
                isOverlayAppHiddenNotificationRecieved = true;
            } else {
                TestLog
                        .debug("[TestCase19] [applicationStateChanged] Hidden notification recived for a invalid application");
                setResult(FAIL);
            }
            try {
                restoreStatus = stateChangedApplication.show(true);
                stall(ApplicationCoExistenceUtils.DEFAULT_WAIT);
            } catch (ApplicationException e) {
                TestLog.debug("Err: ApplicationException" + e.getMessage());
                setResult(FAIL);
            }
            break;

        case ApplicationState.UNFOCUSSED:
            TestLog
                    .debug("[TestCase19] [applicationStateChanged] Unfocussed notification recieved for Application"
                            + stateChangedApplication.getURI());
            if (stateChangedApplication.getExecutionMode() == ExecutionMode.STANDALONE_DEFAULT) {
                isEpgUnfocussed = true;
            }
            break;

        case ApplicationState.FAILED:
            TestLog
                    .debug("[TestCase19] [applicationStateChanged] Failed to create overlay application");
            setResult(FAIL);
            break;

        default:
            TestLog
                    .debug("[TestCase19] [applicationStateChanged] Invalid response found");
            setResult(FAIL);
            break;
        }
    }

    private void startOverlayApplication() {
        if (stateChangedApplication.getExecutionMode() == ExecutionMode.OVERLAY) {
            try {
                // false = start the application in un focussed state
                startStatus = stateChangedApplication.start();
                TestLog
                        .debug("[TestCase19] [applicationStateChanged] Start application status"
                                + startStatus);
                stall(ApplicationCoExistenceUtils.DEFAULT_WAIT);
            } catch (ApplicationException e) {
                TestLog.debug("Err: ApplicationException" + e.getMessage());
                setResult(FAIL);
            }
        }
    }

    private void validateBooleanValues() {
        boolean isInvalidStatusFound = false;

        if (!startStatus) {
            TestLog
                    .debug("[TestCase19] [validateBooleanValues] Invalid start status found ");
            isInvalidStatusFound = true;
        }

        if (!hideStatus) {
            TestLog
                    .debug("[TestCase19] [validateBooleanValues] Invalid hide status found");
            isInvalidStatusFound = true;
        }

        if (!restoreStatus) {
            TestLog
                    .debug("[TestCase19] [validateBooleanValues] Invalid restore status found");
            isInvalidStatusFound = true;
        }

        if (!terminateStatus) {
            TestLog
                    .debug("[TestCase19] [validateBooleanValues] Invalid terminate status found");
            isInvalidStatusFound = true;
        }

        if (isInvalidStatusFound) {
            setResult(FAIL);
        } else {
            TestLog
                    .debug("[TestCase19] [validateBooleanValues] all the status found to be valid");
            setResult(PASS);
        }

    }
}
