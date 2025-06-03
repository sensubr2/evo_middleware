package com.nds.droid.app.testcases.NegativeSIData;

import java.util.Hashtable;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.gsa.GlobalSearchQueryUtil;
import com.nds.droid.app.testcases.NegativeSIData.validator.GridEventBoundaryValidator;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;

public class SevenDaysNegativeSIData extends AbstractFirstTwoHourNegativeSIData{

	private String testcaseName = "SevenDaysNegativeSIData";
	private TestCaseParam testCaseParam;
	
	public Hashtable createEPGServiceList() {
		TestLog.debug(" SevenDaysNegativeSIData started and delegated to AbstractFirstTwoHourNegativeSIData !!");
	
		return GlobalSearchQueryUtil.getEPGServiceList(LOCATOR_SIZE);
	}
	
	public void addValidators() {
		addValidator(new GridEventBoundaryValidator());
		
	}
	
	protected int[] getDuration(TestCaseParam param) {		
		
		this.testCaseParam = param;
		int startTime =0;
		int endTime = 0;
		
		
		try {
			int currentTime = EPGTime.getUTCCurrentTime();
			TestLog.debug(testcaseName + " getDuration currentTime ::"
					+ currentTime);
			int startDay = ParameterExtractor.getIntParamValue(testCaseParam,
					"STARTDAY");

			TestLog.debug(testcaseName + " getDuration()  startDay: "
					+ startDay);
			int endDay = ParameterExtractor.getIntParamValue(testCaseParam,
					"ENDDAY");
			TestLog.debug(testcaseName + " getDuration()  endDay: " + endDay);
			startTime = currentTime - endDay;
			endTime = currentTime - startDay;
			TestLog.debug(testcaseName + " getDuration startTime ::"
					+ startTime + "end Time::" + endTime);

		} catch (Exception e) {
			TestLog.debug(" getDuration() Exception Caught: Exception :"
					+ e.getClass());

		}
		
		int[] duration = new int[] {startTime , endTime };
		return duration;
		
	}	
	
}
