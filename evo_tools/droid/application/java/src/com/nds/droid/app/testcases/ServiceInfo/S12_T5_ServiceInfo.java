package com.nds.droid.app.testcases.ServiceInfo;

import com.nds.droid.app.helper.ParameterExtractor;

import java.util.NoSuchElementException;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.DVBServiceList;

/* Get the first service for different service filters 
 * Pass condition: The service type should match with the service mask set previously. 
 */
public class S12_T5_ServiceInfo extends TestCase {

    private TestCaseParam tcp = null;

    public boolean init(String sequenceId, TestCaseParam param) {
	TestLog.debug("Inside ServiceInfo TestCase1: init");
	tcp = param;

	return true;
    }

    public void execute() {
	boolean status = false;
	int serviceMask = -1;
	int serviceType = -1;
	int isServiceAvailable = 0;
	int serviceInfoAvailable; // 1 == TRUE; 0 == FALSE
	DVBService service = null;
	DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter
		.getDVBServiceFilter();
	DVBServiceList serviceList = null;
	int receivedServiceType = 0;

	try {
	    serviceMask = ParameterExtractor.getIntParamValue(tcp,
		    "SERVICETYPEMASK", 16);

	    serviceType = ParameterExtractor.getIntParamValue(tcp,
		    "DVBSERVICETYPE", 16);

	    /*
	     * Read from xml that the Head End Service information is available
	     * for test cases
	     */
	    serviceInfoAvailable = ParameterExtractor.getIntParamValue(tcp,
		    "SERVICE_INFO_AVAILABLE");

	    
	    if ((serviceFilter != null) && (serviceMask != -1)) {
		serviceFilter.setDVBServiceTypeMask(serviceMask);
		try {
		    serviceList = (DVBServiceList) SIManager.getInstance().getServiceList(
			    serviceFilter);

			if(serviceList.size() > 0){
		          service = (DVBService) SIManager.getInstance().getService(
			    serviceFilter);
			  isServiceAvailable = 1;	  
			}	
			else{
				TestLog.debug("ServiceList size is zero");
			        isServiceAvailable = 0;
			}		
		} catch (InvalidServiceFilterException e) { // No service found
							    // exception
		    e.getMessage();
		}
	    }

	    /*
	     * If Head End service information is available (i.e
	     * serviceInfoAvailable == 1) for test case then check that is there
	     * are any services available for that serviceMask (i.e
	     * isServiceAvailable == 1),if a service available then check that
	     * service object is not null and service obtained matches with the
	     * serviceType requested. If Head End service information is not
	     * available just check that the service obtained matches with the
	     * serviceType requested.
	     */
	    if (serviceInfoAvailable == 1) {
		if (isServiceAvailable == 1) {
		    if ((service == null)
			    || (service.getServiceType() != serviceType)) {
					TestLog.info("Either service object is null or" +
							" servicetype mismatch");
			status = false;
		    } else {
			status = true;
		    }
		} else if (service == null) {
		    TestLog.info("No service available for this serviceMask");
		    status = true;
		}
	    } else if (service != null) {
			receivedServiceType = service.getServiceType();
			TestLog.info("receivedServiceType: " +receivedServiceType+ " serviceType: " +serviceType);
			if (receivedServiceType != DVBService.SVC_TYPE_SMART_CONTENT_DELIVERY && receivedServiceType != serviceType) {
				status = false;
			} else {
				status = true;
			}
	    } else {
		TestLog.info("No service available for this serviceMask");
		status = true;
	    }

	} catch (InvalidParameterException e) {
	    TestLog.debug("InvalidParameterException occured");
	    e.printStackTrace();
	} catch (IllegalArgumentException e) {
	    TestLog.debug("IllegalArgumentException occured");
	    e.printStackTrace();
	} catch (NoSuchElementException e) {
	    TestLog.debug("NoSuchElementException occured");
	    e.printStackTrace();
	}

	if (status == true) {
	    setResult(PASS);
	} else {
	    setResult(FAIL);
	}

    }

    public void unInit() {
	TestLog.debug("Inside ServiceInfo TestCase1: unInit");
    }

}
