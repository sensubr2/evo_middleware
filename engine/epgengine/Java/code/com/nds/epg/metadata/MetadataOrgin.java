/****************************************************************************
 *  Copyright (c) 2015  : CISCO Video Technologies. Ltd.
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
 *  File Name           :  MetadataOrgin.java
 *  Author              :  Josie Kokkat
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.epg.metadata;

/**
 * <code>MetadataOrgin</code> provides application, interfaces to set the
 * metadata orgin specific filter parameters. <br>
 * 
 * <p>
 * <b>NOTE:</b> For the recommended classification list, application should
 * provide the recommendation type which is specific to the recommendation
 * engine. <br>
 * 
 * <p>
 * <b>For Example:</b> If application are interested in getting the
 * classification from the pre-cached recommendations on the box,
 * 
 * 
 * <br>
 * 
 */
public interface MetadataOrgin {

	/**
	 * Constant to indicate the orgin of the metadata is default,
	 * this is to be used when the MetadataFilterType is 'METADATA_ORIGIN'
	 * 
	 * <p>
	 * When setting this as recommendation type, the MetadataFilterType is
	 * not considered by engine.
	 * 
	 * </p>
	 * 
	 */
	public static final int DEFAULT_ORIGIN = 0;
	
	/**
	 * Constant to indicate the orgin of the metadata is recommendation,
	 * this is to be used when the MetadataFilterType is 'METADATA_ORIGIN'
	 * 
	 * <p>
	 * When setting this as recommendation type, the cached recommendations
	 * based on viewer's previous viewing habits will be returned from the
	 * recommendation engine.
	 * 
	 * <br>
	 * Previous viewing habits of a viewer could include, content based on
	 * specific genre or could be content based on parental/star rating etc.
	 * <br>
	 * </p>
	 * 
	 */
	public static final int CACHED_PERSONALIZED_RECOMMENDATION = 1;

}
