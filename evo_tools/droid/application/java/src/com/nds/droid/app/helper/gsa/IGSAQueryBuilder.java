//[FEATURE_GLOBAL_SEARCH_START]//
package com.nds.droid.app.helper.gsa;

import com.nds.epg.globalsearch.SortCriteria;

/**
 * Global search Query builder.
 * @author Subrata Saha
 *
 */
public interface IGSAQueryBuilder {
	
	public static final int GRID_QUERY = 1;
	
	public static final int CONTENT_QUERY = 2;
	
	public IGSAQueryBuilder buildGlobalSearchFilter();
	
	public IGSAQueryBuilder buildGlobalSearchParameter(GlobalSearchParamBag bag);
	
	public IGSAQueryBuilder buildGlobalSearchProvider(SortCriteria sortCriteria);
	
	public void build(int queryType);
	
	public void startSearch(IGlobalSearchResultListener listener);
	
	public void stopSearch();

}
//[FEATURE_GLOBAL_SEARCH_END]//
