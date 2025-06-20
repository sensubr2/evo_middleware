//[FEATURE_RICH_METADATA_START]//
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
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.metadata
 *  File Name           :  ClassificationTypes.java
 *  Author              :  Abhoy Goyal
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <code>ClassificationTypes</code> defines different types of
 * <code>Classification</code>.
 *
 */
public interface ClassificationTypes {

	/* NOTE: THESE CONSTANTS NEEDS TO HAVE THE SAME VALUE AS DEFINED IN APIMDM.C */
	/**
	 * Constant to indicate that the classification is of type genre.
	 */
	public static final int GENRE = 1;

	/**
	 * Constant to indicate that the classification is of content type.
	 */
	public static final int CONTENT_TYPE = 2;

	/**
	 * Constant to indicate that the classification is of type credits.
	 */
	public static final int CREDITS = 3;

	/**
	 * Constant to indicate that the classification is of type ranking.
	 */
	public static final int RANKING = 4;

	/**
	 * Constant to indicate that the classification is of type parental rating.
	 */
	public static final int PARENTAL_RATING = 5;

	/**
	 * Constant to indicate that the classification is of type label.
	 */
	public static final int LABEL = 6;

	/**
	 * Constant to indicate that the classification is of type A-Z.
	 */
	public static final int AZ = 7;

	/**
	 * Constant to indicate that the classification is of type media.
	 */
	public static final int MEDIA = 8;

	/**
	 * Constant to indicate that the classification is of type rank.
	 */
	public static final int RANK = 9;

	/**
	 * Constant to indicate that the classification is of type editorially
	 * controlled.
	 */
	public static final int EDITORIALLY_CONTROLLED = 10;

	/**
	 * Constant to indicate that the classification is of type button.
	 */
	public static final int BUTTON = 11;

	/**
	 * Constant to indicate that the classification is of type listing.
	 */
	public static final int LISTING = 12;

	/**
	 * Constant to indicate that the classification is of type provide group.
	 */
	public static final int PROVIDE_GROUP = 13;

	/**
	 * Constant to indicate that the classification is of type ask parent.
	 */
	public static final int ASK_PARENT = 14;

	/**
	 * Constant to indicate that the classification is of type recommendations. 	 	
	 */
	public static final int RECOMMENDATIONS = 20;

	/**
	 * Constant to indicate that the classification is of type barker.
	 */
	public static final int BARKER = 21;

	/**
	 * Constant to indicate that the classification is of type promotions.
	 */
	public static final int PROMOTIONS = 22;

	/**
	 * Constant to indicate that the classification is of type personalised recommendations.
	 */
	public static final int PERSONALISED_RECOMMENDATIONS = 23;

	/**
	 * Constant to indicate that the classification is of type filters category.
	 */
	public static final int FILTER  = 24;

	/**
	 * Constant to indicate that the classification is of type TAGS category.
	 */
	public static final int TAGS  = 25;

	/**
	 * Constant to indicate that the classification is of type wish list category.
	 */
	public static final int WISH_LIST = 48;

	/**
	 * Constant to indicate that the classification is of type personalised recommendations for series assets.
	 */
	public static final int PERSONALISED_RECOMMENDATIONS_SERIES  = 50;

	/**
	 * Constant to indicate project specific classification type
	 */
	public static final int CUSTOM_CLASSIFICATION_TYPE_54 = 54;

}
//[FEATURE_RICH_METADATA_END]//
