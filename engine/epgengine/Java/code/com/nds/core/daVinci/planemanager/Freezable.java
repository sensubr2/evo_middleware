/* ******************************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*  
*  File Name       :Freezable.java
*  Description     :interfaces to support freeze/unfreeze of planes.
*  Module/Component: DV3
*  Author          : shailesh alva
*  Date            : 15-10-2012
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */

package com.nds.core.daVinci.planemanager;

/** Defines interfaces for freeze/unfreeze  planes. Freeze/unfreeze functionality allows application to update a visible plane 
 *   without affecting the final osd output. 
 * Plane is a platform dependent feature and  supported only in CDI platforms for EPG's. (NOTE :ITV app shouldn't use planes for any purpose).
 */
public interface Freezable {

	/** 
	  *  <dt><b>Preconditions:</b><dd> freezable functionality is enabled.
	  * 	<dt><b>Description:</b><dd> The plane shall be brought to freeze state, where the updates to the plane shall not be reflected in the final output,
	  *	until unfreeze() method is invoked.
	  */	
	public void freeze();

	/** 
	  *	<dt><b>Preconditions:</b><dd>  freezable functionality mode is enabled. Plane is in freeze state.
	  *	<dt><b>Description:</b><dd> The plane shall be brought to unfreeze state, where the updates to the plane shall be reflected in the final output on the fly. 
	  *	When this method is invoked,if any pending updates done on plane after freeze operation shall be reflected in the final output.
	  */
	public void unFreeze();
	
	/** 
	   * 	Enable/disable freeze functionality. <b>Important :</b> In case of planes with memory, an additional memory equivalent to that of the  plane
	   * is consumed when freeze functionality is enabled. The additional memory consumed will be released when freeze functionality is disabled.
	   */
	public void makeFreezable(boolean enable);


	
	/**
	  * Returns freezability status of plane.
	  * @return  <code>true</code>freeze/unfreeze functionality is enabled which indicates that freeze/unfreeze methods can be invoked.
	  * <br /><code>false</code> freeze/unfreeze functionality is disabled which indicates that freeze/unfreeze methods should not be invoked.
	  * @see : makeFreezable(boolean enable).
	  */
	public boolean isFreezable();

	
}
