package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardManager;

/* validate  setRegionId  api of GlobalSearchFilter  by passing  valid value   */
public class TestCase77 extends TestCase {

	private GlobalSearchFilter gsFilter = null;
	private String regionId;
	
	private String getRegionId;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		/*regionId = ParameterExtractor.getStringParamValue(param, "regionId");*/
		Integer bouquetId;
		try {
			bouquetId = new Integer(VideoGuardManager.getInstance().getBouquetID());
			regionId = new String(bouquetId.toString());
			TestLog.debug("regionId: "+regionId);

			try {
				gsFilter.setRegionId(regionId);
				TestLog.debug("regionId id seted");
				status = true;
			} catch (IllegalArgumentException e) {
				TestLog
						.debug("IllegalArgumentException : while setting regionId"
								+ e.getMessage());
				status = false;
			}
		} catch (VideoGuardException e1) {
			TestLog
			.debug("VideoGuardException : while getting bouquetId"
					+ e1.getMessage());
		}
		return status;

	}

	public void execute() {

		try {
			getRegionId = gsFilter.getRegionId();
		} catch (IllegalArgumentException e) {
			TestLog
					.debug("IllegalArgumentException : while getting regionId"
							+ e.getMessage());
		}
		if (regionId == getRegionId) {
			setResult(PASS);
			TestLog.debug("TestCase Pass");
		} else {
			setResult(FAIL);
			TestLog.debug("TestCase Fail Excepted behaviour: regionId="
					+ regionId + " actuall behaviour is" + getRegionId);

		}
	}

	public void unInit() {
		TestLog.debug("Un init");
		gsFilter = null;
	}
}
