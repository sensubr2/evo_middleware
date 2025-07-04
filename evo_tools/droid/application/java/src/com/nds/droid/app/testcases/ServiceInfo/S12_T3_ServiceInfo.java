package com.nds.droid.app.testcases.ServiceInfo;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceList;

/* TestCase3 Set different start channel number and end channel number and get the
 * service list.
 * PASS Scenario: All the service should fall within this specified start and end
 * channel numbers
 */
public class S12_T3_ServiceInfo extends TestCase {

    private TestCaseParam tcp = null;

    public boolean init(String sequenceId, TestCaseParam param) {
	TestLog.debug("Inside ServiceInfo TestCase3: init");
	tcp = param;

	return true;
    }

    public void execute() {
	boolean status = false;
	ServiceList serviceList = null;
	DVBService service = null;
	int startChannelNo;
	int endChannelNo;
	int numberOfServices;
	int serviceInfoAvailable; // 1 == TRUE; 0 == FALSE
	int serviceMask = DVBServiceFilter.SVC_TYPE_ALL_MASK;
	DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter
		.getDVBServiceFilter();

	TestLog.debug("Inside ServiceInfo TestCase3: execute");

	try {
	    /* Read the start channel number value from xml
	     */
	    startChannelNo = ParameterExtractor.getIntParamValue(tcp,
		    "START_CHANNEL_NO");
	    
	    /* Read the end channel number value from xml
	     */
	    endChannelNo = ParameterExtractor.getIntParamValue(tcp,
		    "END_CHANNEL_NO");
	    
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
	    
	    serviceFilter.setServiceFilterStartChannelNumber(startChannelNo);
	    serviceFilter.setServiceFilterEndChannelNumber(endChannelNo);
	    serviceFilter.setDVBServiceTypeMask(serviceMask);
	    serviceList = SIManager.getInstance().getServiceList(serviceFilter);

	    if ((serviceInfoAvailable == 1)
		    && (numberOfServices != serviceList.size())) {
		TestLog.debug("Service count mismatch!");
		TestLog.debug("Service count value in xml file = "+numberOfServices);
		TestLog.debug("Actual service count obtained = "+serviceList.size());
	    } else if (serviceList.hasMoreElements()) {
		while (serviceList.hasMoreElements()) {
		    service = (DVBService) serviceList.next();
		    if ((service.getServiceChannelNumber() < startChannelNo)
			    && (service.getServiceChannelNumber() > endChannelNo)) {
			TestLog.debug("START_CHANNEL_NO requested  = "
				+ startChannelNo);
			TestLog.debug("END_CHANNEL_NO requested  = "
				+ endChannelNo);
			TestLog.debug("channel number obtained =  "
				+ service.getServiceChannelNumber());
			status = false;
			break;
		    }
		    status = true;
		}
	    } else { 
		TestLog.info("No service available for this serviceMask");
		status = true;
	    }
	} catch (InvalidParameterException e) {
	    TestLog.debug("InvalidParameterException occured");
	    e.printStackTrace();
	} catch (InvalidServiceFilterException e) {
	    TestLog.debug("InvalidServiceFilterException occured");
	    e.printStackTrace();
	}

	if (status == true) {
	    setResult(PASS);
	} else {
	    setResult(FAIL);
	}
    }

    public void unInit() {
	TestLog.debug("Inside ServiceInfo TestCase3: unInit");
    }

}
