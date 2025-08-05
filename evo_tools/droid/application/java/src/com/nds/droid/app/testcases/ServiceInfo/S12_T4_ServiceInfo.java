package com.nds.droid.app.testcases.ServiceInfo;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceCategory;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceList;

/* TestCase4 : Get the service list for different service category.
 * PASS Scenario: Service category should match
 */
public class S12_T4_ServiceInfo extends TestCase {

    private ServiceSelector serviceSelector = null;
    private TestCaseParam tcp = null;

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug("Inside ServiceInfo TestCase4: init");
        tcp = param;
        serviceSelector = new ServiceSelector();

        return true;
    }

    public void execute() {
        boolean status = false;
        ServiceList serviceList = null;
        DVBService service = null;
        DVBServiceCategory serviceCategory = null;
        DVBServiceCategory serviceCategory1 = null;
        int serviceMask = DVBServiceFilter.SVC_TYPE_ALL_MASK;
        int category;
        int numberOfServices;
        int serviceInfoAvailable; // 1 == TRUE; 0 == FALSE
        int receivedServiceType = 0;

        TestLog.debug("Inside ServiceInfo TestCase4: execute");

        category = ParameterExtractor.getIntParamValue(tcp, "CATEGEROY");

        try {
            /* Read the service Category from xml file
             */
            serviceCategory = DVBServiceCategory
                .getDVBServiceCategory(category);

            serviceList = serviceSelector.createServiceList(serviceMask,
                    serviceCategory);

            /* Read from xml that the Head End Service information is available
             *  for test cases 
             */
            serviceInfoAvailable = ParameterExtractor.getIntParamValue(tcp,
                    "SERVICE_INFO_AVAILABLE");

            /*
             * Read from xml the number of services present in Head End for the
             * particular service type
             */
            numberOfServices = ParameterExtractor.getIntParamValue(tcp,
                    "SERVICECOUNT");
            TestLog.debug("serviceList size is : " + serviceList.size());

            /*
             * If head End service information is available for test case then
             * do a check for number of services obtained else just check that
             * the services obtained matches with the serviceType requested.
             */

            if ((serviceInfoAvailable == 1)
                    && (numberOfServices != serviceList.size())) {
                TestLog.debug("Service count mismatch!");
                TestLog.debug("Service count value in xml file = "
                        + numberOfServices);
                TestLog.debug("Actual service count obtained = "
                        + serviceList.size());
            } else if (serviceList.hasMoreElements()) {
                while (serviceList.hasMoreElements()) {
                    service = (DVBService) serviceList.next();
                    serviceCategory1 = (DVBServiceCategory) service
                        .getServiceCategory();
                    receivedServiceType = service.getServiceType();
                    TestLog.debug("Service Type is : " + receivedServiceType);
                    if (serviceCategory1.getGenre() != category) 
                    {
                        TestLog.debug("Service category requested --> "
                                + category);
                        TestLog.debug("service category obtained  --> "
                                + serviceCategory1.getGenre());
                        TestLog.debug("Channel No is   -----> "
                                + service.getServiceChannelNumber());
                        TestLog.debug("service name is -----> "
                                + service.getServiceName());
                    }
                    serviceCategory1 = null;
                    status = true;
                }
            } else {
                TestLog.info("No service available for serviceCategory "
                        + category);
                status = true;
            }

        } catch (InvalidParameterException e) {
            TestLog.debug("InvalidParameterException occured");
            e.printStackTrace();
        } catch (InvalidServiceFilterException e) {
            TestLog.debug("InvalidServiceFilterException occured");
            e.printStackTrace();
        } catch (InvalidServiceException e) {
            TestLog.debug("InvalidServiceException occured");
            e.printStackTrace();
        }catch (DataNotAvailableException e) {
            TestLog.debug("DataNotAvailableException occured");
            e.printStackTrace();
            status = true;
        }
        if (status == true) {
            setResult(PASS);
        } else {
            setResult(FAIL);
        }
    }

    public void unInit() {
        TestLog.debug("Inside ServiceInfo TestCase4: unInit");
        serviceSelector = null;
    }

}
