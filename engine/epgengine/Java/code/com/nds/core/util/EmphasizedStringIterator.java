/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.util									*
 *  File Name           :  EmphasizedStringIterator.java          						*
 *  Author              :  ashishg	                                        	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class to hold emphasis Strings utilities.			*                                                                            	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   ashishg  $$Date:   Mar 19 2010 $ 				*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.util;

public class EmphasizedStringIterator implements Iterator {

	/* Current indexing cursor */
	private int index;

	/* iterator string object */
	private String iteratorString = null;

	/**
	 * Constructor create a new instance of a EmphasizedString using String.
	 */
	protected EmphasizedStringIterator(String str) {
		iteratorString = str;
		this.index = 0;
	}

	// implementation of interface methods.
	public boolean hasNext() {
		return (index < iteratorString.length());
	}

	// implementation of interface methods.
	public Object next() {
		int type = EmphasizedString.NON_EMPHASIZED;
		final StringBuffer strBuffer = new StringBuffer();
		char character;
		character = iteratorString.charAt(index);
		if (character == 0x86) {
			index++;
			type = EmphasizedString.EMPHASIZED;
		}
		while ((index < iteratorString.length())
				&& ((character = iteratorString.charAt(index)) != 0x86)
				&& (character != 0x87)) {
			strBuffer.append(character);
			index++;
		}
		if (character == 0x87) {
			index++;
		}
		return new EmphasizedString(strBuffer.toString(), type);
	}
}
