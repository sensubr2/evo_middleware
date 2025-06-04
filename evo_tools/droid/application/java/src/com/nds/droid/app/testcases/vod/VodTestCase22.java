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
 *  Project Name            :  NDS Core EPG Engine
 *  Task/Module Name        :  VOD
 *  File Name               :  VodTestCase22.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.vod;

import java.net.MalformedURLException;

import com.nds.core.oig.OIGConstants;
import com.nds.core.oig.OIGException;
import com.nds.core.oig.RequestListener;
import com.nds.core.oig.ResponseEvent;
import com.nds.core.oig.asset.ProviderInfo;
import com.nds.core.oig.asset.ProviderList;
import com.nds.core.oig.asset.ProviderListRequest;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Request for Service providers information from the the catalog set
 */
public class VodTestCase22 extends TestCase {

    private boolean isResponseFound = false;

    /**
     * Check if OIG server is available.
     */
    public boolean init(String sequenceId, TestCaseParam param) {
        if ((vodSuite.serverInfoList == null || !(vodSuite.serverInfoList
                .size() > 0))) {
            TestLog.debug("[VodTestCase22] [init] No server found ");
            return false;
        }
        return true;
    }

    public void execute() {
        ProviderListRequest providerListRequest = new ProviderListRequest();
        try {
            providerListRequest.setCount(vodSuite.LIST_COUNT);
            providerListRequest.setLanguageCode(vodSuite.DEFAULT_LANGUAGE_CODE);
            providerListRequest
                    .setParentalRating(vodSuite.DEFAULT_PARENTAL_RATING);
            vodSuite.oigInstance.sendRequest(providerListRequest,
                    new ResponseHandler());
            stall(vodSuite.DEFAULT_WAIT);
        } catch (OIGException e) {
            TestLog.debug("Err OIGException" + e.getMessage());
            setResult(FAIL);
        } catch (MalformedURLException e) {
            TestLog.debug("Err MalformedURLException" + e.getMessage());
            setResult(FAIL);
        }
    }

    public void unInit() {
        // To handle the scenario when there is no callback
        if (!isResponseFound) {
            TestLog.debug("[VodTestCase22] [unInit] Callback expected");
            setResult(FAIL);
        }
    }

    /**
     * Listener to hold the catalog
     */
    private class ResponseHandler implements RequestListener {

        public void eventRecieved(ResponseEvent responseEvent) {
            TestLog.debug("Response Type"
                    + Integer.toString(responseEvent.getType()) + "Status"
                    + responseEvent.getStatus() + responseEvent.getResponse());
            if (responseEvent.getResponse() != null
                    && responseEvent.getType() == OIGConstants.REQUEST_TYPE_PROVIDER_LIST) {
                stall(vodSuite.END_WAIT);

                ProviderList providerList = (ProviderList) responseEvent
                        .getResponse();
                if (providerList != null && providerList.size() > 0) {
                    TestLog
                            .debug("[VodTestCase22.ResponseHandler] [eventRecieved] The size of the list is "
                                    + providerList.size());
                    for (int currentElementIndex = 0; currentElementIndex < providerList
                            .size(); currentElementIndex++) {
                        ProviderInfo currentProvider = (ProviderInfo) providerList.elements
                                .elementAt(currentElementIndex);
                        TestLog
                                .debug("[VodTestCase22.ResponseHandler] [eventRecieved] Provider Name "
                                        + currentProvider.getProviderName());
                        TestLog
                                .debug("[VodTestCase22.ResponseHandler] [eventRecieved] Provider description "
                                        + currentProvider
                                                .getProviderDescription());
                        TestLog
                                .debug("[VodTestCase22.ResponseHandler] [eventRecieved] Provider ID"
                                        + currentProvider.getProviderId());
                        setResult(PASS);
                        isResponseFound = true;
                    }
                } else {
                    TestLog
                            .debug("[VodTestCase22.ResponseHandler] [eventRecieved] Provider list is empty");
                    setResult(FAIL);
                }

            } else {
                setResult(FAIL);
                TestLog.debug("Invalid Response Found");
            }

        }
    }
}
