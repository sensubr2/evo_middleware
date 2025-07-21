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
 *  File Name               :   TestCase2.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */

/**
 * 
 * Terminate the Overlay application, Validate the boolean value and focus
 * should be returned to EPG after termination
 * 
 */
package com.nds.droid.app.testcases.ApplicationCoExistence;

import java.net.MalformedURLException;

import com.nds.core.appmgr.Application;
import com.nds.core.appmgr.ApplicationException;
import com.nds.core.appmgr.ApplicationState;
import com.nds.core.appmgr.ApplicationStateChangeEvent;
import com.nds.core.appmgr.ApplicationStateChangeListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Create and terminate the overlay application
 * 
 *  The flow of events is as follows 
 * 
 * <li> 1.Create a application
 *      Callbacks <ul>: Application <b> Created </b> for overlay application </ul>
 * </li>         
 * 
 * <li> 2. Terminate Application 
 *      Callbacks <ul>:Application <b> Stopped </b> for overlay application </ul>
 *                <ul>:Application  <b> Focus </b> for default application </ul> 
 * </li>
 * 
 *  State transition of <b> overlay application </b>
 *  Undefined (Overlay application) -> Created (Overlay application) -> Stopped (Overlay application) 
 *  
 *  
 */
public class TestCase2 extends TestCase {

    private Application stateChangedApplication;

    private ResponseHandler responseHandler;

    private boolean isapplicationCreatedNotificationReceieved = false;

    private boolean isApplicationStoppedNotificationRecieved = false;

    private boolean isFocusReturnedToEPGNotiticationRecieved = false;

    public boolean init(String sequenceId, TestCaseParam param) {
        boolean isInvalidResponse = false;
        try {
            ApplicationCoExistenceUtils.applicationManager
                    .addApplicationStateChangeListener(responseHandler = new ResponseHandler());
            ApplicationCoExistenceUtils.applicationManager
                    .createApplication(ApplicationCoExistenceUtils
                            .getApplicationURL());
            stall(ApplicationCoExistenceUtils.DEFAULT_WAIT);
        } catch (MalformedURLException e) {
            TestLog.debug("Err: MalformedURLException" + e.getMessage());
            isInvalidResponse = true;
        } catch (ApplicationException e) {
            TestLog.debug("Err: ApplicationException" + e.getMessage());
            isInvalidResponse = true;
        }
        return !isInvalidResponse;
    }

    public void execute() {
        if (isapplicationCreatedNotificationReceieved) {
            try {
                TestLog
                        .debug("[TestCase2] [execute] The status of the terminate"
                                + stateChangedApplication.terminate());
                stall(ApplicationCoExistenceUtils.DEFAULT_WAIT);
            } catch (ApplicationException e) {
                TestLog.debug("Err: ApplicationException" + e.getMessage()
                        + e.getMessageId());
                setResult(FAIL);
            }

        }
    }

    public void unInit() {
        if (isapplicationCreatedNotificationReceieved
                && isApplicationStoppedNotificationRecieved
                && isFocusReturnedToEPGNotiticationRecieved) {
            TestLog.debug("[TestCase2] [unInit] Required call backs recieved");
            setResult(PASS);
        } else {
            TestLog
                    .debug("[TestCase2] [unInit] Fail to recieve required callbacks");
            setResult(FAIL);
        }

        ApplicationCoExistenceUtils.applicationManager
                .removeApplicationStateChangeListener(responseHandler);
    }

    private class ResponseHandler implements ApplicationStateChangeListener {

        public void applicationStateChanged(
                ApplicationStateChangeEvent appStateEvent) {

            stateChangedApplication = appStateEvent.getApplication();
            TestLog
                    .debug("[TestCase2.responseHandler] [applicationStateChanged] "
                            + appStateEvent.getState()
                            + "Previous state"
                            + appStateEvent.getPreviousState()
                            + "Application object"
                            + appStateEvent.getApplication());

            switch (appStateEvent.getState()) {

            case ApplicationState.CREATED:
                if (ApplicationCoExistenceUtils
                        .isOverlayApplication(stateChangedApplication)) {
                    isapplicationCreatedNotificationReceieved = true;
                }
                TestLog
                        .debug("[TestCase2.responseHandler] [applicationStateChanged] Application creation notification recieved");
                break;

            case ApplicationState.STOPPED:
                if (ApplicationCoExistenceUtils
                        .isOverlayApplication(stateChangedApplication)) {
                    isApplicationStoppedNotificationRecieved = true;
                    TestLog
                            .debug("[TestCase2.responseHandler] [applicationStateChanged] "
                                    + "Application terminated notification recieved");
                } else {
                    TestLog
                            .debug("[TestCase2.ResponseHandler] [applicationStateChanged]"
                                    + " Notification recieved for invalid application");
                    setResult(FAIL);
                }
                break;

            case ApplicationState.FOCUSSED:
                TestLog
                        .debug("[TestCase2.ResponseHandler] [applicationStateChanged] state changed application "
                                + stateChangedApplication.getURI()
                                + isapplicationCreatedNotificationReceieved);
                if (ApplicationCoExistenceUtils
                        .isDefaultApplication(stateChangedApplication)) {
                    TestLog
                            .debug("[TestCase2.ResponseHandler] [applicationStateChanged] Focus returned to default application");
                    isFocusReturnedToEPGNotiticationRecieved = true;
                } else {
                    TestLog
                            .debug("[TestCase2.ResponseHandler] [applicationStateChanged] Focus recieved for a invalid application");
                    setResult(FAIL);
                }
                break;

            case ApplicationState.FAILED:
                TestLog
                        .debug("[TestCase2.ResponseHandler] [applicationStateChanged] "
                                + "Application creation failed");
                setResult(FAIL);
                break;

            default:
                TestLog
                        .debug("[TestCase2.ResponseHandler] [applicationStateChanged] "
                                + "Invalid application state found");
                break;

            }
        }
    }

}
