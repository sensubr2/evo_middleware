//[FEATURE_GLOBAL_SEARCH_START]//
package com.nds.droid.app.helper.gsa;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GridQueryDirection;
import com.nds.epg.globalsearch.SearchFilter;
import com.nds.epg.globalsearch.SourceType;
/**
 * Test class to show how to use the Global search Query API correctly.
 *
 * @author Subrata Saha
 *
 */
public class TestExample extends TestCase implements IGlobalSearchResultListener {

	private String testcaseName = "FirstTwoHourForIPService";
	private boolean testResult = false;
	private GlobalSearchQueryBuilder  queryBuilder = null;

    ///////////////////////////////////////////////////TEST LIFECYCLE API START/////////////////////////////////////////////////////
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(testcaseName + "init start");

		//Set the mandatory parameters which needed for initiating query.
		GlobalSearchParamBag paramBag = new GlobalSearchParamBag();
		paramBag.setParam(new Integer(GlobalSearchQueryBuilder.RESULT_ELEMENT_TYPE), new Integer(SearchFilter.RESULT_ELEMENT_TYPE_GRID_ITEM));
		paramBag.setParam(new Integer(GlobalSearchQueryBuilder.GRID_ELEMENT_TYPE), new Integer(SearchFilter.RESULT_ELEMENT_GRID_ITEM_TYPE_SERVICE));
		paramBag.setParam(new Integer(GlobalSearchQueryBuilder.SOURCE), new Integer(SourceType.BROADCAST));
		paramBag.setParam(new Integer(GlobalSearchQueryBuilder.DIRECTION), new Integer(GridQueryDirection.GRID_QUERY_DIRECTION_REVERSE));

		// build the query framework for mandatory objects.
		queryBuilder = new GlobalSearchQueryBuilder();
		queryBuilder.
		        .buildGlobalSearchFilter()
				.buildGlobalSearchParameter(paramBag)
				.buildGlobalSearchProvider(null) // populate the sort criteria
				.build(IGSAQueryBuilder.GRID_QUERY);

		TestLog.debug(testcaseName + " Global search query is created !!");
		stall(1000);
		return true;
	}

	public void execute() {
		TestLog.debug(testcaseName + " execute start , startSearch is initiated !!");
		// Fire the query.
		queryBuilder.startSearch(this);
		stall(10000);
		TestLog.debug(testcaseName + " execute ends");
	}

	public void unInit() {
		TestLog.debug(testcaseName + " unInit started !!");
		stall(1000);
		if (testResult) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		TestLog.debug(testcaseName + " unInit ends !!");
	}

    //////////////////////////////////////////////////TEST LIFECYCLE API END////////////////////////////////////////////////////////

    //////////////////////////////////////////////////NOTIFICATION RESULT HANDLING START////////////////////////////////////////////
	public void onResult(GlobalSearchProvider globalSearchProvider) {
		TestLog.debug(testcaseName + " onResult Results came for global search query !!!");
		testResult = true;
		// handle the result from globalSearchProvider
	}
	////////////////////////////////////////////////////NOTIFICATION RESULT HANDLING END////////////////////////////////////////////

}
//[FEATURE_GLOBAL_SEARCH_END]//

