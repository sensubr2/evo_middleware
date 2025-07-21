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
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name		:  VOD
 *  File Name           	:  VodTestCase4.java
 *  Author              	:  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.vod;

import java.net.MalformedURLException;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.OIGException;
import com.nds.core.oig.RequestListener;
import com.nds.core.oig.ResponseEvent;
import com.nds.core.oig.catalogue.CatalogueID;
import com.nds.core.oig.catalogue.CatalogueIDRequest;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Request for Catalog from the default server
 */
public class VodTestCase4 extends TestCase {

    public boolean isResponseFound = false;

    public boolean init(String sequenceId, TestCaseParam param) {

        if (vodSuite.CURRENT_SERVER_IN_USE == null) {
            TestLog.debug("[VodTestCase4] [init] No server found ");
            return false;
        }
        return true;
    }

    public void execute() {

        TestLog.debug("Sending a request for default catalogue");
        CatalogueIDRequest catalogueIDRequest = DroidVODUtils
                .getCatalogIdRequestObject();
        try {
            vodSuite.oigInstance.sendRequest(catalogueIDRequest,
                    new CatalogResponseHandler());
            stall(vodSuite.DEFAULT_WAIT);
        } catch (MalformedURLException e) {
            setResult(FAIL);
            TestLog.debug("Err: MalformedURLException " + e.getMessage());
        } catch (OIGException e) {
            setResult(FAIL);
            TestLog.debug("Err: OIGException" + e.getMessage());
        }
    }

    public void unInit() {

        // To handle the scenario when there is no callback
        if (!isResponseFound) {
            TestLog
                    .debug("[VodTestCase4] [unInit] Callback failed for catalog request");
            setResult(FAIL);
        }
    }

    /**
     * Listener to hold the catalog information
     */
    private class CatalogResponseHandler implements RequestListener {

        public void eventRecieved(ResponseEvent responseEvent) {

            TestLog.debug("Response Type"
                    + Integer.toString(responseEvent.getType()) + "Status"
                    + responseEvent.getStatus() + responseEvent.getResponse());

            // End wait after getting the call back
            stall(vodSuite.END_WAIT);
            if (responseEvent.getResponse() != null
                    && responseEvent.getType() == OIGConstants.REQUEST_TYPE_CATALOGUE_ID) {
                CatalogueID catalogueID = (CatalogueID) responseEvent
                        .getResponse();
                isResponseFound = true;
                TestLog
                        .debug("[VOD TestCase4][Listener] The current Catalogue id is: "
                                + catalogueID.getCatalogueID());
                setResult(PASS);
            } else {
                TestLog.debug("Invalid Response Found");
                setResult(FAIL);
            }
        }
    }
}
