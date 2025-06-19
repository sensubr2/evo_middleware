//[FEATURE_IP_OIG_CLIENT_START]//

/*******************************************************************************
 * MediaInfoEx.java, Nov 22, 2007,12:11:14 PM
 *
 * Copyright (c) 2005 - 2007 : NDS India Ltd
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this document is vested in NDS India Ltd. without whose
 * prior written permission its contents must not be published, adapted or
 * reproduced in any form or disclosed or issued to any third party.
 *
 ******************************************************************************/
package com.nds.core.oig.media;

import java.util.Vector;

/**
* Class represent the other extended information associated with media info objects. {like : parental rating}
*/

public final class MediaInfoEx extends MediaInfo {
	
	private Vector uriList=null;
	
	private byte parentalRating;
	
	/**
	 * Constructor Used to create object Internally.
	 * User should not create object using this constructor
	 */
	MediaInfoEx() {
		// TODO Auto-generated constructor stub
	}
	/**
	 * Returns the first URI out of the list of URI's. The client however should use prefer using getUriList API. 
	 * 
	 * @return media URI
	 */
	public String getURI() {
		String uri=null;
		if(uriList!=null && uriList.size()>0)
		{
			uri = (String)uriList.elementAt(0);
		}
		return uri;
	}

	
	/**
	 * Returns URI array
	 * 
	 * @return uriList
	 */
	public Vector getURIList(){
		
		return uriList;
	}
	
	/**
	 * Sets the URI array
	 *  
	 * @param uriList
	 */
	void setURIList(Vector uriList){
		this.uriList = uriList;
	}
	
	/**
	 * Sets the parental rating
	 * 
	 * @param rating
	 */
	void setParentalRating(byte rating){
		parentalRating = rating;
	}
	
	/**
	 * Returns the parental rating
	 * 
	 * @return
	 */
	protected byte getParentalRating(){
		return parentalRating;
	}
	
}
//[FEATURE_IP_OIG_CLIENT_END]//
