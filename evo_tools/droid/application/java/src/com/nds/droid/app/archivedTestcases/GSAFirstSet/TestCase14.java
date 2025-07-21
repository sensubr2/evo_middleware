package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.si.event.DVBEventCategory;
import com.nds.epg.si.event.EventCategory;

/*validate   setCategory  api of GlobalSearchFilter  by passing  valid value */
public class TestCase14 extends TestCase {

	private GlobalSearchFilter gsFilter = null;
	private EventCategory setEventCategory = null;
	private EventCategory getEventCategory = null;
	private DVBEventCategory getDVBEventCategoty;
	private DVBEventCategory setDVBEventCategoty;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		setEventCategory = DVBEventCategory.getDVBEventCategory(
				DVBEventCategory.CATEGORY_MOVIE_DRAM,
				DVBEventCategory.MOVIE_DRAMA_SUB_CATEGORY_ROMANCE);
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();

		try {
			gsFilter.setCategory(setEventCategory);

			status = true;
		} catch (IllegalArgumentException e) {
			TestLog
					.debug("IllegalArgumentException : while setting EventCategoty"
							+ e.getMessage());
			status = false;
		}
		return status;

	}

	public void execute() {

		try {
			getEventCategory = gsFilter.getCategory();
			getDVBEventCategoty = (DVBEventCategory) getEventCategory;
			setDVBEventCategoty = (DVBEventCategory) setEventCategory;
		} catch (IllegalArgumentException e) {
			TestLog
					.debug("IllegalArgumentException : while getting EventCategotyt"
							+ e.getMessage());
		}
		if (setDVBEventCategoty.getMainCategory() == getDVBEventCategoty
				.getMainCategory()) {
			TestLog.debug("Test case pass :");
			setResult(PASS);

		} else {
			TestLog
					.debug("Test case FAil :No match  setDVBEventCategoty.getMainCategory() "
							+ setDVBEventCategoty.getMainCategory()
							+ "  getDVBEventCategoty.getMainCategory()"
							+ getDVBEventCategoty.getMainCategory());
			setResult(FAIL);
		}
	}

	public void unInit() {
		gsFilter = null;
		setEventCategory = null;
		getEventCategory = null;
	}

}
