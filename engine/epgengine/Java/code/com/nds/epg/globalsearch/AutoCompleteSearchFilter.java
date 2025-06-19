//[FEATURE_GLOBAL_SEARCH_START]//
/****************************************************************************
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
 *  File Name           :  AutoCompleteSearchFilter.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.globalsearch;

import com.nds.core.epg.globalsearch.AutoCompleteSearchFilterImpl;

/**
 * <code>AutoCompleteSearchFilter</code> provides an abstraction to the
 * application to set a filter criteria to auto complete the string entered by
 * user to search the events for.<br>
 * <p>
 * <h5>Filter criteria can be:</h5>
 * <ol>
 * <li>Setting the Max number of results required from the search engines.</li>
 * <li>Sources from which results can be fetched.</li>
 * <li>Time out, if required explicitly by Application.</li>
 * <li>Search field i.e. the fields in which the user entered partial string
 * shall be searched for auto completion.</li>
 * </ol>
 * <p>
 * 
 * <p>
 * <b>NOTE:</b> Using <code>AutoCompleteSearchFilter</code> application can
 * request for the following: <br>
 * <ol>
 * <li>List of Suggestions based on string provided. <br>
 * </li>
 * <li>Filter the results based on the Source Type. <br>
 * </li>
 * <li>Filter results based on the search fields. <br>
 * </li>
 * <li>Set the timelimit for the Suggestion to be provided to Application. <br>
 * </li>
 * <li>Set the maximum number of results to be searched. <br>
 * </li>
 * </ol>
 * </p>
 */
public abstract class AutoCompleteSearchFilter implements SearchFilter {

	/**
	 * Constant to indicate the default maximum number of results that will be
	 * retrieved.
	 * 
	 * <p>
	 * This is the default maximum number of results which will be retrieved. If
	 * any application want to have more results, in that case they can override
	 * it by calling {@link #setMaxResults(int)}.
	 * </p>
	 */
	public static final int DEFAULT_MAX_AUTO_COMPLETE_SEARCH_RESULTS = 10;

	/*
	 * Protected constructor.
	 */
	protected AutoCompleteSearchFilter() {
		/* Default constructor */
	}

	/**
	 * Method to get the <code>AutoCompleteSearchFilter</code> object with
	 * default values.
	 *
	 * @return <code>AutoCompleteSearchFilter</code> object
	 */
	public static AutoCompleteSearchFilter getAutoCompleteSearchFilter() {
		return new AutoCompleteSearchFilterImpl();
	}

	/**
	 * Method to indicate whether next character support is required or not.
	 * 
	 * <p>
	 * <b>NOTE:</b> When next character support is required by application, in
	 * response application can access the available next characters for the
	 * given string which are present in server. <br>
	 * <strong>For Example:</strong>
	 * 
	 * <pre>
	 * Server has contents with below data: <br>
	 * Tom and Jerry
	 * Tom Hanks
	 * Tom Cruise
	 * Tod Miller
	 * 
	 * When application initiate an auto complete search with <strong>enableNextCharSupport(true)</strong>
	 * and the auto completed string provided as input <b>To</b>, below results will be 
	 * returned to application: <br>
	 * 
	 * Auto Completed strings:
	 * <b>To</b>m and Jerry
	 * <b>To</b>m Hanks
	 * <b>To</b>m Cruise
	 * <b>To</b>d Miller
	 * 
	 * And below next characters set will be returned:
	 * <b>m</b>
	 * <b>d</b>
	 * </pre>
	 * 
	 * </p>
	 * 
	 * @param enable
	 *            true or false
	 */
	public abstract void enableNextCharSupport(boolean enable);

	/**
	 * Method to indicate whether the next character support was required or not
	 * if set previously by {@link #enableNextCharSupport(boolean)} else a
	 * default value of <code>false</code> will be returned.
	 * 
	 * @return the isEnabled, true or false
	 */
	public abstract boolean isNextCharSupportEnabled();
}
//[FEATURE_GLOBAL_SEARCH_END]//
