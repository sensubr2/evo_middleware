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
 *  File Name           	:  VodTestCase5.java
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
import com.nds.core.oig.catalogue.CatalogueIDRequest;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Cancel the sent request. Transaction ID is passed to OIGClient.cancelRequest
 * to cancel the request
 * 
 */
public class VodTestCase5 extends TestCase {

    /* Transaction ID is unique ID created by IP Manager for each request */
    private int transactionId = -1;

    public boolean init(String sequenceId, TestCaseParam param) {
        if ((vodSuite.serverInfoList == null || !(vodSuite.serverInfoList
                .size() > 0))) {
            TestLog.debug("[VodTestCase6] [init] No server found ");
            return false;
        }
        return true;
    }

    /**
     * Perform the cancel operation using the transaction ID.
     **/
    public void execute() {
        TestLog
                .debug("[VOD TestCase5][Listener] Sending a request for default catalogue");
        CatalogueIDRequest catalogueIDRequest = new CatalogueIDRequest(
                vodSuite.oigInstance.getBouquetId(), vodSuite.oigInstance
                        .getSubBouquetId(), vodSuite.oigInstance
                        .getSTBVersion());
        try {
            transactionId = vodSuite.oigInstance.sendRequest(
                    catalogueIDRequest, new CatalogResponseHandler());
            TestLog.debug("[VOD TestCase5][execute] Cancelling the request");
            if (vodSuite.oigInstance.cancelRequest(transactionId)) {
                TestLog
                        .debug("[VOD TestCase5][Execute] Cancel request sucessful");
                setResult(PASS);
            } else {
                setResult(FAIL);
            }
        } catch (MalformedURLException e) {
            TestLog.debug("Err: MalformedURLException" + e.getMessage());
            setResult(FAIL);
        } catch (OIGException e) {
            TestLog.debug("Err: OIGException" + e.getMessage());
            setResult(FAIL);
        }
    }

    public void unInit() {

    }

    /**
     * Listener will invoked once the information is available and the displays
     * the classification list
     * 
     */
    private class CatalogResponseHandler implements RequestListener {

        public void eventRecieved(ResponseEvent responseEvent) {

            if (responseEvent != null
                    && responseEvent.getType() == OIGConstants.REQUEST_TYPE_CATALOGUE_ID) {
                setResult(FAIL);
            }
        }
    }

}
