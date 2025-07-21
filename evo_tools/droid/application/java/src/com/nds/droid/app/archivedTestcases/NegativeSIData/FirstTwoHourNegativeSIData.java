package com.nds.droid.app.testcases.NegativeSIData;

import java.util.Hashtable;

import com.nds.droid.app.helper.gsa.GlobalSearchQueryUtil;
import com.nds.droid.app.testcases.NegativeSIData.validator.GridEventBoundaryValidator;
import com.nds.droid.app.testcases.NegativeSIData.validator.GridEventMetaDataValidator;
import com.nds.droid.framework.util.TestLog;
/**
 * This class shall test the following.
 * 1. First 2 hour negative SI data for first 7 service from EPG service list.
 * 
 * @author Subrata Saha
 *
 */
public class FirstTwoHourNegativeSIData extends AbstractFirstTwoHourNegativeSIData {
	
	private String testcaseName = "FirstTwoHourForIPService";

	public Hashtable createEPGServiceList() {
		TestLog.debug(" FirstTwoHourNegativeSIData started and delegated to AbstractFirstTwoHourNegativeSIData !!");
		return GlobalSearchQueryUtil.getEPGServiceList(LOCATOR_SIZE);
	}
	public void addValidators() {
		addValidator(new GridEventBoundaryValidator()); 
		addValidator(new GridEventMetaDataValidator()); 
	}
}
