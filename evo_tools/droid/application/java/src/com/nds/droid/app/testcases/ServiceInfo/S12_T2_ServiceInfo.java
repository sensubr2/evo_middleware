package com.nds.droid.app.testcases.ServiceInfo;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceList;

/* TestCase2 is to generate service list for Home and other network service type.
 * All the services are verified to check that each belongs to correct network  */
public class S12_T2_ServiceInfo extends TestCase {

    private ServiceSelector serviceSelector = null;
    private TestCaseParam tcp = null;

    public boolean init(String sequenceId, TestCaseParam param) {
	TestLog.debug("Inside ServiceInfo TestCase2: init");
	tcp = param;
	serviceSelector = new ServiceSelector();

	return true;
    }

    public void execute() {
	boolean status = false;
	ServiceList serviceList = null;
	DVBService service = null;
	int serviceMask = DVBServiceFilter.SVC_TYPE_ALL_MASK;
	int networkType = 0x00;
	int numberOfServices;
	int serviceInfoAvailable; // 1 == TRUE; 0 == FALSE
	
	TestLog.debug("Inside ServiceInfo TestCase2: execute");

	try {
	    /* Read the network type from xml
	     */
	    networkType = ParameterExtractor.getIntParamValue(tcp,
		    "NETWORK_TYPE", 16);
	    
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
	    
	    /* Get the service list */
	    serviceList = serviceSelector.createServiceList(serviceMask,
		    networkType);
	    
	    /* If head End service information is available for test case 
	     * then do a check for number of services obtained else just check that the 
	     * services obtained belongs correct network type .
	     */
	    if ((serviceInfoAvailable == 1)
		    && (numberOfServices != serviceList.size())) {
		TestLog.debug("Service count mismatch!");
		TestLog.debug("Service count value in xml file = "+numberOfServices);
		TestLog.debug("Actual service count obtained = "+serviceList.size());
	    } else if (serviceList.hasMoreElements()) {
		if (networkType == DVBServiceFilter.NETWORK_TYPE_BROADCASTER_NETWORK) {
		    while (serviceList.hasMoreElements()) {
			service = (DVBService) serviceList.next();
			if (!service.isBroadcasterNetworkService()) {

			    TestLog.debug("The service"+ service.getServiceName()
				    	+ "belongs to \"NETWORK_TYPE_OTHER_NETWORK\"");

			    status = false;
			    break;
			}
			status = true;
		    }
		} else if (networkType == DVBServiceFilter.NETWORK_TYPE_OTHER_NETWORK) {
		    while (serviceList.hasMoreElements()) {
			service = (DVBService) serviceList.next();
			if (service.isBroadcasterNetworkService()) {

			    TestLog.debug("The service"+ service.getServiceName()
				    + "belongs to \"NETWORK_TYPE_BROADCASTER_NETWORK\"");

			    status = false;
			    break;
			}
			status = true;
		    }
		} else {
		    TestLog.debug("ERR: Unknown Network type");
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
	} catch (InvalidServiceException e) {
	    TestLog.debug("InvalidServiceException occured");
	    e.printStackTrace();
	}

	if (status == true) {
	    setResult(PASS);
	} else {
	    setResult(FAIL);
	}

    }

    public void unInit() {
	TestLog.debug("Inside ServiceInfo TestCase2: unInit");
	serviceSelector = null;
    }

}
