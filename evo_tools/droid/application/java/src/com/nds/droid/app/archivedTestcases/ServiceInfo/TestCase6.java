package com.nds.droid.app.testcases.ServiceInfo;

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.ServiceLocator;

public class TestCase6 extends TestCase {
    private TestCaseParam tcp = null;

    public boolean init(String sequenceId, TestCaseParam param) {
    TestLog.debug("Inside ServiceInfo TestCase6: init()");
    tcp = param;

    return true;
    }

    public void execute() {
    ServiceLocator serviceLocator = null;
    DVBService service = null;
    String serviceName = null;
    String name;
    String description;
    String broadcasterName;
    int category;
    int rating;
    int serviceCategory = -1;
    int serviceRating = -1;
    int channelNumber;

    TestLog.debug("Inside ServiceInfo TestCase6: execute()");

    channelNumber = ParameterExtractor.getIntParamValue(tcp, "CHANNEL_NO");
    name = ParameterExtractor.getStringParamValue(tcp, "SERVICE_NAME");
    category = ParameterExtractor.getIntParamValue(tcp, "SERVICE_CATEGORY");
    rating = ParameterExtractor.getIntParamValue(tcp, "SERVICE_RATING");

    TestLog.debug("Read all values");
    try {
        serviceLocator = SIManager.getInstance().getServiceLocator(
            channelNumber);
        service = (DVBService) SIManager.getInstance().getService(
            serviceLocator);
        serviceCategory = service.getServiceCategory().getGenre();
        serviceName = service.getServiceName();
        serviceRating = service.getServiceRating();
        TestLog.debug("serviceCategory "+serviceCategory);
        TestLog.debug("serviceName "+serviceName);
        TestLog.debug("serviceRating "+serviceRating);

        TestLog.debug("Validate all values");
        if ((name == serviceName) && (category == serviceCategory)
            && (rating == serviceRating)) {
        setResult(PASS);
        } else {
        setResult(FAIL);
        }
    } catch (InvalidParameterException e) {
        TestLog.debug("Err: InvalidParameterException occured"+e.getMessage());
        e.printStackTrace();
    } catch (FeatureNotSupportedException e) {
        TestLog.debug("Err: FeatureNotSupportedException occured");
        e.printStackTrace();
    } catch (InvalidLocatorException e) {
        TestLog.debug("Err: InvalidLocatorException occured");
        e.printStackTrace();
    } catch (InvalidServiceException e) {
        TestLog.debug("Err: InvalidServiceException occured");
        e.printStackTrace();
    }catch (DataNotAvailableException e) {
            TestLog.debug("DataNotAvailableException occured");
            e.printStackTrace();
        }
    }

    public void unInit() {
    TestLog.debug("Inside ServiceInfo TestCase6: unInit()");
    }

}
