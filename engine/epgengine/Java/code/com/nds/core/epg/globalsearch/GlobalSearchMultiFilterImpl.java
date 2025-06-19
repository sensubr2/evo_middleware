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
 *  Project Name        :  NDS Core EPG Engine - Core 4.0 Implementation
 *  Task/Module Name    :  com.nds.epg.globalsearch
 *  File Name           :  GlobalSearchMultiFilterImpl.java
 *  Author              :  Satish Ambati
 *  Originated          :
 *
 *******************************************************************************/
package com.nds.core.epg.globalsearch;

import java.util.Vector;

import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchMultiFilter;
import com.nds.epg.globalsearch.SearchFilter;

/**
 * <p>
 * <code>GlobalSearchMultiFilterImpl</code> providers the support for composition of
 * the Global Search filters for multi search request related functionality.
 * </p>
 * 
 * <p>
 * The application should add the required filter in GlobalSearchMultiFilter to
 * create the global search multi provider request.
 * </p>
 * 
 */
public class GlobalSearchMultiFilterImpl extends GlobalSearchMultiFilter {

	/*
	 * Global Search Filter List
	 */
	private Vector filterList;
	
	/**
	 * Default constructor to get the <code>GlobalSearchMultiFilterImpl</code>
	 * object. <br>
	 */
	public GlobalSearchMultiFilterImpl() {
		this.filterList = new Vector();
	}
    
	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.globalsearch.GlobalSearchMultiFilter#add()
	 */
	public boolean add(final SearchFilter filter) {
		if ((filter == null) || !(filter instanceof GlobalSearchFilter)) {
			throw new IllegalArgumentException();
		}	
		filterList.addElement(((GlobalSearchFilter) filter).clone());        
		return true;
	}
	
	/**
	 * Method to get the GlobalSearchFilter object array from Vector object.
	 */
	protected GlobalSearchFilter [] getGSFilterObjectArray(){
		GlobalSearchFilter [] gsFilterArray = new GlobalSearchFilterImpl[filterList.size()];
		
		for (int idx = 0; idx < this.filterList.size(); idx++){
			gsFilterArray[idx] = (GlobalSearchFilter)this.filterList.elementAt(idx);
		}
		return gsFilterArray;
	}

}
//[FEATURE_GLOBAL_SEARCH_END]//
