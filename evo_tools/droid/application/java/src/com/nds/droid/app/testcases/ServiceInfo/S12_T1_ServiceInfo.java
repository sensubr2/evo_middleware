package com.nds.droid.app.testcases.ServiceInfo;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceList;

/* TestCase1 is to generate service list for different service masks.
 * Pass Scenario: All the services in the service list should match 
 * the service type mask set. 
 */
public class S12_T1_ServiceInfo extends TestCase {

    private ServiceList serviceList = null;
    private ServiceSelector serviceSelector = null;
    private DVBService service = null;
    private TestCaseParam tcp = null;

    public boolean init(String sequenceId, TestCaseParam param) {
	TestLog.debug("Inside ServiceInfo TestCase1: init()");
	tcp = param;
	serviceSelector = new ServiceSelector();

	return true;
    }

	public void execute() {
	boolean status = false;
	int serviceMask = -1;
	int serviceType = -1;
	int receivedServiceType = -1;
	int numberOfServices;
	int serviceInfoAvailable; // 1 == TRUE; 0 == FALSE

	TestLog.debug("Inside ServiceInfo TestCase1: execute()");
	
	try {
	    /* Read the serviceMask from xml
	     */
	    serviceMask = ParameterExtractor.getIntParamValue(tcp,
		    "SERVICETYPEMASK", 16);
	    
	    /* Read the service type from xml
	     */
	    serviceType = ParameterExtractor.getIntParamValue(tcp,
		    "DVBSERVICETYPE", 16);

	    /* Read from xml that the Head End Service information is available
	     *  for test cases 
	     */
	    serviceInfoAvailable = ParameterExtractor.getIntParamValue(tcp,
		    "SERVICE_INFO_AVAILABLE");
	    
	    /* Read from xml the number of services present in Head End
	     * for the particular service type
	     */
	    numberOfServices = ParameterExtractor.getIntParamValue(tcp,
	    "SERVICECOUNT");
	    
	    /* Obtain service list */
	    serviceList = serviceSelector.createServiceList(serviceMask);

	    /* If head End service information is available for test case 
	     * then do a check for number of services obtained else just check that the 
	     * services obtained matches with the serviceType requested.
	     */
	    if ((serviceInfoAvailable == 1)
		    && (numberOfServices != serviceList.size())) {
		    TestLog.debug("Service count mismatch!");
		    TestLog.debug("Service count value in xml file = "+numberOfServices);
		    TestLog.debug("Actual service count obtained = "+serviceList.size());
	    } else if (serviceList.hasMoreElements()) {
    		while (serviceList.hasMoreElements()) {
    		    service = (DVBService) serviceList.next();
				receivedServiceType = service.getServiceType();

				if (receivedServiceType != DVBService.SVC_TYPE_SMART_CONTENT_DELIVERY && receivedServiceType != serviceType) {
				TestLog.debug("Service Type is : " + receivedServiceType);
				TestLog.debug("Service Type from xml is : " + serviceType);
    			    status = false;
    			    break;
    		    }
    		    status = true;
    		}
	    } else {
		    TestLog.info("No service available for the filter type");
		    status = true;
	    }

	} catch (InvalidServiceFilterException e) {
	    TestLog.debug("InvalidServiceFilterException occured");
	    e.printStackTrace();
	} catch (InvalidParameterException e) {
	    TestLog.debug("InvalidParameterException occured");
	    e.printStackTrace();
	} catch (IllegalArgumentException e) {
	    TestLog.debug("IllegalArgumentException occured");
	    e.printStackTrace();
	}

	if (status == true) {
	    setResult(PASS);
	} else {
	    setResult(FAIL);
	}

    }

    public void unInit() {
	TestLog.debug("Inside ServiceInfo TestCase1: unInit()");
	serviceSelector = null;
	serviceList = null;
	service = null;
    }

}
