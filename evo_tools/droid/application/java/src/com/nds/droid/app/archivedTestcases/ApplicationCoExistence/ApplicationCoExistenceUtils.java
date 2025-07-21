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
 *  Task/Module Name        :   com.nds.droid.app.testcases.ApplicationCoExistence
 *  File Name               :   ApplicationCoExistenceUtils.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.ApplicationCoExistence;

import java.net.MalformedURLException;
import java.net.URL;

import com.nds.core.appmgr.Application;
import com.nds.core.appmgr.ApplicationException;
import com.nds.core.appmgr.ApplicationFilter;
import com.nds.core.appmgr.ApplicationManager;
import com.nds.core.appmgr.Application.ExecutionMode;
import com.nds.droid.framework.util.TestLog;

/**
 * Helper method to be used by the test cases
 * 
 * @author prathikr
 *
 */
public class ApplicationCoExistenceUtils {

    /** Application manager instance to be used by the test cases */
    public static ApplicationManager applicationManager = ApplicationManager
            .getInstance();

    private static final String APPLICATION_URL = "file:/index.htm";

    /** Wait time after sending each request */
    public static final int DEFAULT_WAIT = 3000;

    public static final int DEFAULT_APPLICATION_INDEX = 0;

    /** To End the wait after receiving the call back */
    public static final int END_WAIT = 100;

    /**
     * Return the url from which Overlay application should be loaded
     */
    public static URL getApplicationURL() throws MalformedURLException {
        URL applicationUrl = new URL(APPLICATION_URL);
        return applicationUrl;
    }

    /**
     * Terminate the application
     * 
     * @param applicationToBeTerminated
     * @return Status of the terminate operation
     */
    public static boolean terminateApplication(
            Application applicationToBeTerminated) {

        boolean isApplicationCreated = true;
        if (applicationToBeTerminated != null) {

            try {
                TestLog
                        .debug("[ApplicationCoExistenceUtils] [terminateApplication] "
                                + applicationToBeTerminated.terminate());
            } catch (ApplicationException e) {
                TestLog
                        .debug("[ApplicationCoExistenceUtils] [terminateApplication] "
                                + e.getMessageId());
            }
        } else {
            TestLog
                    .debug("[ApplicationCoExistenceUtils] [terminateApplication] Callback failed for application creation");
            isApplicationCreated = false;
        }

        return isApplicationCreated;
    }

    /**
     * Returns the application filter object with specified filter as 
     * an argument
     * 
     * @param requiredApplicationFilter
     * @return
     *      Application filter object
     */
    public static ApplicationFilter getApplicationFilter(
            int requiredApplicationFilter) {
        ApplicationFilter currentApplicationFilter = new ApplicationFilter();
        currentApplicationFilter.setMode(requiredApplicationFilter);
        return currentApplicationFilter;
    }

    /**
     * Function to check if the application is overlay application
     *  
     * @param stateChangedApplication
     *              Application that needs to be checked
     * @return
     *          true if the application is overlay else false
     */
    public static boolean isOverlayApplication(
            Application stateChangedApplication) {
        return stateChangedApplication.getExecutionMode() == ExecutionMode.OVERLAY;
    }

    /**
     * Function to check if the application is stand alone default application
     * 
     * @param stateChangedApplication
     *              Application that needs to be checked
     * @return
     *      true if the application is stand alone else false
     */
    public static boolean isDefaultApplication(
            Application stateChangedApplication) {
        return stateChangedApplication.getExecutionMode() == ExecutionMode.STANDALONE_DEFAULT;
    }

}
