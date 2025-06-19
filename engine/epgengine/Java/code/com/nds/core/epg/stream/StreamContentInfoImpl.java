/** ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.core.epg.stream								*
 *  File Name           :  StreamContentInfoImpl.java    						*
 *  Author              :  Mujammil Basha S	                                    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  StreamContentInfoImpl class definition	          	*
 *                      :                                                      	*
 *                                                                             	*
 ****************************************************************************** *
 *																				*
 *	Last Modification  (Ref. PVCS for Modification History) 					*
 *	------------------------------------------------------- 					*
 *																				*
 ****************************************************************************** */

//[FEATURE_USER_PRIVATE_DATA_SUPPORT_START]//

package com.nds.core.epg.stream;

import com.nds.epg.stream.StreamContentInfo;

public class StreamContentInfoImpl implements StreamContentInfo {
	/*
	 * To hold the string value of auxillary item for the present component
	 */
	private String[] value;

	/* Auxillary item identifier */
	private int[] contentId;
	/*
	 * Hold the the total number of auxillary items for the present component
	 */
	private final int numElement;

	/* Holds the component type value */
	private int streamComponentType;

	/*
	 * Constructor initiazing the total number of auxillary items and current
	 * component type value
	 */
	public StreamContentInfoImpl(final int numElement, final int streamComponentType)
	{
		this.numElement = numElement;
		this.contentId = new int[numElement];
		this.value = new String[numElement];
		this.streamComponentType = streamComponentType;
		natInitializeStreamContentInfo(streamComponentType);
	}

	/**
	 * The method is used get extracted information for the content of the
	 * streamContentInfo object with type passed as input parameter.
	 */
	public Object getValue(final int labelType) {
		String resultString = null;

		int matchedIndex = 0;

		/* search for the given auxillary item type */
		for (matchedIndex = 0; matchedIndex < this.numElement; matchedIndex++) {
			if (contentId[matchedIndex] == labelType) {

				/* update the obtained string */
				resultString = value[matchedIndex];
				break;
			}
		}

		return resultString;
	}
	

	/**
	 * The method is used get information about the
	 * {@link com.nds.epg.stream.StreamComponentType} for which the data was
	 * requested.
	 */
	public int getComponentType() {

		/* return the current component type */
		return streamComponentType;
	}

	/**
	 * Native function to retrieve the radio channel metadata and intilaization
	 * during creation of the object
	 */
	private native void natInitializeStreamContentInfo(int streamContentInfo);
}

//[FEATURE_USER_PRIVATE_DATA_SUPPORT_END]//

