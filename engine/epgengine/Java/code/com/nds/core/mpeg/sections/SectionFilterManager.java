/********************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  MPEG                                                 *
 *  Task/Module Name    :  com.nds.core.mpeg.sections                           *
 *  File Name           :  SectionFilterManager.java                            *
 *  Author              :  Kunal Kishor                                         *
 ********************************************************************************/
package com.nds.core.mpeg.sections;

/**
 * <code>SectionFilterManager</code> class which abstracts section filter
 * related functionalities
 * 
 * <p>
 * <h4>Application need to follow below steps to get section data from section
 * filter</h4>
 * <ol>
 * <li>Application need to create {@link SectionFilterParams}.</li>
 * <li>Application need to call
 * {@link #getSectionFilter(SectionFilterParams, SectionFilterListener)} <br>
 * to get the <code>SectionFilter</code> object.</li>
 * <li>Application need to start the filtering {@link SectionFilter#start()}</li>
 * <li>Engine will notify section acquisition to the application through
 * {@link SectionFilterListener} once the section are available.</li>
 * <li>On getting Section Acquired Notification, Application need get the
 * section data {@link SectionFilter#getSectionData(int)} and <br>
 * free the section {@link SectionFilter#freeSection(int)}</li>
 * <li>Once all the section are acquired, Application need to stop the section
 * filtering operation {@link SectionFilter#stop()} and <br>
 * Engine will free all the section filter resources</li>
 * </ol>
 * </p>
 * 
 * <h4>Application should not take action once {@link SectionFilter#stop()} has
 * been called.</h4>
 * * <p>
 * <strong>Please Note:</strong> <br>
 * Application programmers should be aware that there are limited number of
 * section filter that can be kept used i.e <code>SectionFilter</code>.
 *Hence they must use the section filter objects in an efficient way. </br>
 * </p>
 * 
 * @see SectionFilter
 * @see SectionFilterListener
 * @see SectionFilterParams
 * @see Section
 */

public abstract class SectionFilterManager {

	/*
	 * Instance of SectionFilterManager
	 */
	private static SectionFilterManager instance = null;

	/**
	 * <code>SectionFilterManager</code> class is a singleton, so do not allow
	 * access to constructor but do offer a <code>getInstance()</code> method.
	 * 
	 * <p>
	 * Application can get the instances of <code>SectionFilter</code> by using
	 * {@link #getSectionFilter(SectionFilterParams,SectionFilterListener)}
	 * respectively. <br>
	 * Application can cancel the all the section filter using
	 * {@link #disposeAllSectionFilter()}<br>
	 * </p>
	 * 
	 * @return The instance of <code>SectionFilterManager</code>.
	 */

	public static SectionFilterManager getInstance() {
		if (instance == null) {
			instance = new SectionFilterManagerImpl();
		}
		return instance;
	}

	/**
	 * This method give section filter depending on input section filter params
	 * 
	 * 
	 * @param filterPrams 
	 * 			- object of <code>SectionFilterParams</code>
	 * 
	 * @param listener
	 * 			-object of <code>SectionFilterListener</code>
	 * 
	 * @throws IllegalArgumentException 
	 * 				if the input parameter are not valid
	 * 
	 * @throws SectionFilterException 
	 * 			Inadequate resources are available to support the requested operation
	 * */

	public abstract SectionFilter getSectionFilter(
			SectionFilterParams filterPrams, SectionFilterListener listener)
			throws IllegalArgumentException, SectionFilterException;
	
	/**
	 * This method give complete section data depending on input table type.<br>
	 * <STRONG> Currently below methods supports only table type PAT </STRONG>
	 * 
	 * @param tableType 
	 * 			- {@link TableType}
	 * 
	 * @throws IllegalArgumentException 
	 * 				if the input parameter are not valid
	 * 
	 * @throws SectionFilterException 
	 * 			Inadequate resources are available to support the requested operation
	 * */
	public abstract Section[] getSections(int tableType) throws SectionFilterException;

	/**
	 * This method clear all the section filter allocated in the middleware
	 * 
	 * @throws SectionFilterException 
	 * 			if dispose of section filter fails
	 */
	public abstract void disposeAllSectionFilter() throws SectionFilterException;

}
