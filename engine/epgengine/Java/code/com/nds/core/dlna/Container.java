/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG ENgine
 *  Task/Module Name    :
 *  File Name           :  Container.java
 *  Author              :  Vijay Prakash
 *  Originated          :  
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *
 ******************************************************************************/
//[FEATURE_MEDIA_EXTENDER_START]//
package com.nds.core.dlna;

/**
 * <p>
 * <code>Container</code> is a concrete class which represents container
 * object,extends from <code> HNDObject </code>.
 * </p>
 * 
 * <p>
 * <code>Container</code> class is used to provide methods to EPG to get
 * container information on child count, create class, search class, and whether
 * conatiner is searchable it not.
 * </p>
 * 
 * <p>
 * <code> Container </code> class also implements the methods which are abstract
 * methods in <code> HNDObject </code> abstract class. Abstract methods those
 * belongs to HNDObject are get creator, object id, title, parent ID, etc.
 * </p>
 */

public class Container extends HNDObject {

	private String createClass = null;

	private String searchClass = null;

	private int childCount = 0;

	private boolean isSearchable = false;

	private boolean isRestricted = false;

	protected Container() {
		// For restricting creation of object outside this package.
	}

	protected Container(HNDObjectLocator loc) throws DLNAException {
		int ret = DLNAConstants.ERROR;

		this.objLoc = loc;
		this.parentObjLoc = new HNDObjectLocator();

		ret = natGetContainer(loc, this);
		if (ret != DLNAConstants.OK) {
			throw new DLNAException(DLNAException.HND_OBJECT_DATA_NOT_AVAILABLE);
		}
	}

	/**
	 * Method that returns the child count.
	 * 
	 * @return int indicates the child count.
	 */
	public int getChildCount() {
		return this.childCount;
	}

	/**
	 * Method that returns create class.
	 * 
	 * @return String that indicates the create class.
	 */
	public String getCreateClass() {
		return this.createClass;
	}

	/**
	 * Method that returns search class.
	 * 
	 * @return String that indicates the search class.
	 */
	public String getSearchClass() {
		return this.searchClass;
	}

	/**
	 * Method the informs whether the container is searchable or not.
	 * 
	 * @return boolean that indicates the searchable result as true or false.
	 */
	public boolean IsSearchable() {
		return this.isSearchable;
	}

	/**
	 * Method the informs whether the container is restricted or not.
	 * 
	 * @return boolean
	 */
	public boolean IsRestricted() {
		return this.isRestricted;
	}

	private static native int natGetContainer(HNDObjectLocator loc,
			Container containerObj);

}
//[FEATURE_MEDIA_EXTENDER_END]//