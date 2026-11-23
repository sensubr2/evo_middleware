/* ***************************************************************************
 *  Copyright (c) 2026  : Synamedia Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  ChannelSegmentation
 *  File Name           :  S28_T2_SwitchedServiceInfo.java
 *  Author              :  Synamedia
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.ChannelSegmentation;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.SwitchedServiceInfo;


 /*************************************************************************
* S28_T2_SwitchedServiceInfo validates below -
*
* Scans the available services and calls getSwitchedServiceInfo()
* If switched service is available checks the service locator for original and switched service
* If switched service is available checks the audio language
*
*************************************************************************/

public class S28_T2_SwitchedServiceInfo extends TestCase {

    private static final String TEST_NAME = "S28_T2_SwitchedServiceInfo";
    private ServiceList serviceList;

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug(TEST_NAME + " init()");
        serviceList = null;
        return true;
    }

    public void execute() {
        boolean foundSwitchedService = false;

        try {
            DVBServiceFilter filter = (DVBServiceFilter) DVBServiceFilter.getDVBServiceFilter();
            filter.setDVBServiceTypeMask(DVBServiceFilter.SVC_TYPE_ALL_MASK);
            serviceList = SIManager.getInstance().getServiceList(filter);

            if (serviceList != null) {
                while (serviceList.hasMoreElements()) {
                    DVBService service = (DVBService) serviceList.next();

                    if (service != null) {
                        SwitchedServiceInfo info = service.getSwitchedServiceInfo();
                        if (info != null) {
                            if (info.getServiceLocator() != null) {
                                DVBServiceLocator originalLocator = (DVBServiceLocator) service.getServiceLocator();
                                DVBServiceLocator switchedLocator = (DVBServiceLocator) info.getServiceLocator();
                                if (originalLocator != null && switchedLocator != null) {
                                    TestLog.debug(TEST_NAME + " switched service found: original "
                                            + "service id=" + originalLocator.getServiceId()
                                            + ", switched service id="
                                            + switchedLocator.getServiceId());

                                    foundSwitchedService = true;

                                    //audio language is optional, not failing the test if not available
                                    if (info.getAudioLang() != null) {
                                        TestLog.debug(TEST_NAME + " switched service found: audio language = "
                                            + info.getAudioLang());
                                    }
                                    break;
                                }

                            }else{
                                TestLog.debug(TEST_NAME + " failed: switched-service info has no switched-service locator");
                            }
                        }
                    }else{
                        TestLog.debug(TEST_NAME + " failed: null service in list");
                    }
                }
            }else{
                TestLog.debug(TEST_NAME + " failed: empty service list");
            }

            if (!foundSwitchedService) {
                TestLog.info(TEST_NAME + " failed: no switched service found, channel segmentation is not applicable");
                setResult(FAIL);
            } else {
                TestLog.info(TEST_NAME + " found switched service, test PASS");
                setResult(PASS);
            }

        } catch (InvalidServiceFilterException e) {
            TestLog.debug(TEST_NAME + " failed: invalid service filter: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " failed while scanning services: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
        }
    }

    public void unInit() {
        serviceList = null;
        TestLog.debug(TEST_NAME + " unInit()");
    }
}
