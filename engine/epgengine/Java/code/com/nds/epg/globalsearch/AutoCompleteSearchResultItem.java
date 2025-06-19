//[FEATURE_GLOBAL_SEARCH_START]//
/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine - Core 4.2 Implementation
 *  Task/Module Name    :  com.nds.epg.globalsearch
 *  File Name           :  AutoCompleteSearchResultItem.java
 *  Author              :  Abhoy Goyal
 *  Originated          :  
 *
 ******************************************************************************/
package com.nds.epg.globalsearch;

/**
 * <code>AutoCompleteSearchResultItem</code> provides interface to application
 * for accessing the auto complete search results.
 * 
 * <p>
 * <code>AutoCompleteSearchResultItem</code> constitute of following
 * informations:
 * <ol>
 * <li> Auto completed string for the user entered partial string. </li>
 * <li> Result Attributes i.e. from what type of event this result belongs to.
 * i.e. {@link ResultAttributeFlags}</li>
 * <li>Result source i.e. from where the string is retrieved. It could be either
 * from Broadcast server, or from the events present in the Hard Disk or even
 * from the VOD/PDL catalogue i.e. {@link SourceType}</li>
 * <li> Number of instances i.e. total number of occurrences for the result
 * across various sources.</li>
 * </ol>
 * </p>
 * 
 */
public interface AutoCompleteSearchResultItem {

	/**
	 * Method returns the auto completed string for the user entered partial
	 * string.
	 * 
	 * @return the autoCompletedString
	 */
	public String getAutoCompletedString();

	/**
	 * Method returns the auto completed result attributes i.e. from what type
	 * of event this result belongs to. i.e. {@link ResultAttributeFlags}
	 * 
	 * <p>
	 * This method identifies that the result retrieved, indicate to an event
	 * which could be of type {@link ResultAttributeFlags}
	 * </p>
	 * 
	 * @return the resultAttributes i.e. {@link ResultAttributeFlags}
	 */
	public long getResultAttributes();

	/**
	 * Method returns the source from which this result is retrieved from.
	 * 
	 * <p>
	 * Method indicate that the result are retrieved from the sources specified
	 * in {@link SourceType}
	 * </p>
	 * 
	 * @return the resultSource i.e. {@link SourceType}
	 */
	public int getResultSource();

	/**
	 * Method returns the number of instances found for this particular auto
	 * completed result.
	 * 
	 * @return the numInstance
	 */
	public int getNumInstance();

	/**
	 * Method to get the auto completed string search field source. This
	 * represents the Field where the suggestion string match happened.
	 * 
	 * <p>
	 * <B>NOTE:</B> This method is applicable only if the search type is
	 * {@link SearchFilter#AUTO_COMPLETE_SEARCH_TYPE_LABELED_SUGGESTION}.
	 * </p>
	 * 
	 * @return {@link SearchFields}
	 */
	public int getSearchField();
		
}
//[FEATURE_GLOBAL_SEARCH_END]//
