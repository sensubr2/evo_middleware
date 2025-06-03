package com.nds.droid.app.testcases.NegativeSIData;

import java.util.Hashtable;

import com.nds.droid.app.helper.gsa.GlobalSearchQueryUtil;
import com.nds.droid.app.testcases.NegativeSIData.validator.GridEventBoundaryValidator;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.si.service.Service;
/**
 * This class shall test the following.
 * 1. First 2 hour negative SI data for first 7 hybrid service from EPG service list.
 * 
 * @author Subrata Saha
 *
 */
public class FirstTwoHourHybridNegativeSIData extends AbstractFirstTwoHourNegativeSIData { 

	public Hashtable createEPGServiceList() {
		TestLog.debug(" FirstTwoHourHybridNegativeSIData started and delegated to AbstractFirstTwoHourNegativeSIData !!");
		return GlobalSearchQueryUtil.getEPGServiceList(LOCATOR_SIZE,(Service.DELIVERY_TYPE_IP | Service.DELIVERY_TYPE_SATELLITE));
	}

	public void addValidators() {
		addValidator(new GridEventBoundaryValidator()); 
	}
}
