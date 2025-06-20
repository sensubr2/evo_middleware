/* ******************************************************************************
 *           Copyright (c) 2008       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  EPGEngine                                            *
 *  Task/Module Name    :  com.nds.core.oig                                     *
 *  File Name           :  OIGConfiguration.java                                *
 *  Author              :  ashishg                                              *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  This is a public class to get OIG configuration      *
 *                                                                              *
 ********************************************************************************/
package com.nds.core.oig;

/**
 * class to get configuraion info related to OIG. e.g classification key etc.
 * NOTE: Once EPG add their configuration. this file will be delted.
 */
public class OIGConfiguration {

	/**
	 * @deprecated
	 * EPG will have their own their configurations.
	 * Method to get the classification key
	 */
	public static String getClassificationKey() {
		String classificationkey;
		classificationkey = natGetClassificationKey();
		return classificationkey;
	}

	/**
	 * @deprecated
	 * EPG will have their own their configurations.
	 * Method to get the Poster classification key
	 */
	public static String getPosterClassificationKey() {
		String posterClassificationkey;
		posterClassificationkey = natGetPosterClassificationKey();
		return posterClassificationkey;
	}

	/**
	 * @deprecated
	 * EPG will have their own their configurations.
	 * Method to get the start position in the card from where to read the
	 * catalogue ID
	 */
	public static int getCatalogIDPosition() {
		int startPosition = 0;
		startPosition = natGetCatalogIDPosition();
		return startPosition;
	}

	/* Native methods */
	private static native String natGetClassificationKey();

	private static native String natGetPosterClassificationKey();

	private static native int natGetCatalogIDPosition();

}
