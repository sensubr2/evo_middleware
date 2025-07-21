package com.nds.droid.app.testcases.NegativeSIData;

import java.util.Hashtable;

import com.nds.droid.app.helper.gsa.GlobalSearchQueryUtil;
import com.nds.droid.app.testcases.NegativeSIData.validator.GridEventBoundaryValidator;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.si.service.Service;
/**
 * This class shall test the following.
 * 1. First 2 hour negative SI data for first 7 IP service from EPG service list.
 * 
 * @author Subrata Saha
 *
 */
public class FirstTwoHourIPNegativeSIData extends AbstractFirstTwoHourNegativeSIData {

	public Hashtable createEPGServiceList() {
		TestLog.debug(" FirstTwoHourIPNegativeSIData started and delegated to AbstractFirstTwoHourNegativeSIData !!");
		return GlobalSearchQueryUtil.getEPGServiceList(LOCATOR_SIZE,Service.DELIVERY_TYPE_IP);
	}
	public void addValidators() {
		addValidator(new GridEventBoundaryValidator()); 
	}

}
