/* ***************************************************************************
 *  Copyright (c) 2004  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name		:  EPGEngine
 *  Task/Module Name	:  com.nds.epg.system
 *  File Name           	:  VideoOutputGroup.java
 *  Author              	:  Sachin Rakshe
 *  Originated          	:
 *  Description         	:  Interface using which EPG can get/set the Video output group properties.
 *
 *
 ******************************************************************************/

package com.nds.epg.system;

import com.nds.epg.appbase.UnableToSetParameterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;

 /**
 * The <code>VideoOutputGroup</code> provides an interface   
 * for the application to set/get the properties of a Video output group.
 *
 */

  public interface VideoOutputGroup
 {
	/**
	 * Indicates the Video Output Group Type SD
	 */ 
 	public static final int VIDEO_OUTPUT_GROUP_TYPE_SD = 0;

	/**
	 * Indicates the Video Output Group Type HD
	 */
	public static final int VIDEO_OUTPUT_GROUP_TYPE_HD = 1;
	
	/**
	 * Indicates the Video Output Group Type 3D
	 */
	public static final int VIDEO_OUTPUT_GROUP_TYPE_3D = 2;

    /**
     * Indicates the Video Output Group Type 4K UHD
     */
    public static final int VIDEO_OUTPUT_GROUP_TYPE_UHD_4K = 3;

    /**
     * Indicates the Video Output Group Type UHD HDR
     */
    public static final int VIDEO_OUTPUT_GROUP_TYPE_UHD_HDR = 4;

	/**
	 * TV Aspect Ratio 4:3
	 */
	public static final int ASPECT_RATIO_4_3 = 0;

	/**
	 * TV Aspect Ratio 16:9
	 */
	public static final int ASPECT_RATIO_16_9 = 1;
	
	/**
	 * TV Aspect Ratio 4:3 and 16:9
	 */
	public static final int ASPECT_RATIO_ALL_RATIOS = 2;
	
	/**
	 * Indicates the transient aspect ratio & display format settings type.
	 * Apply the settings only for the currently tuned service. The settings shall be removed on channel change.
	 */
	public static final int TRANSIENT_SETTING_TYPE_CURRENT_SERVICE = 0;
	
	/**
	 * Get the group type of the Video output group.
	 * 
	 * @return The group type: VIDEO_OUTPUT_GROUP_TYPE_SD, VIDEO_OUTPUT_GROUP_TYPE_HD
	 */
	public int getGroupType();


	/**
	 * Get the list of ports connected to the video output group.
	 * 
	 * @return an array of ports 
	 */	
	public Port[] getPortsConnected();


	/**
	 * Set the Preferred Aspect Ratio & Display Format for the video output group.
	 * <br>Only sets in Local cache.
	 * <br>Need to call Apply to set in MW.
	 * <br>Need to call Commit to store in Persistent storage.  
	 * 
	 * @param aspect_ratio
	 *            ASPECT_RATIO_4_3 or ASPECT_RATIO_16_9.
	 * @param display_format
	 * 			  DisplayFormatType
	 * @throws IllegalArgumentException
	 * 		   If Invalid Aspect ratio or Display Format value is passed		
	 */		   
	public void setPreferredAspectRatioDisplayFormat(int aspect_ratio,int display_format) 
				throws IllegalArgumentException;

	/**
	 * Apply the Preferred Aspect Ratio & Display Format to the video output group.
	 * <br>Applies in MW the aspect ratio and display format values. 
	 * <br>Need to call Commit to store in Persistent storage.  
	 * 
	 * @param aspect_ratio
	 *            ASPECT_RATIO_4_3 or ASPECT_RATIO_16_9.
	 * @param display_format
	 * 			  DisplayFormatType
	 * @throws UnableToSetParameterException
	 * 		   If failed to set the requested Aspect Ratio and Display Format 
	 */		   
	public void applyPreferredAspectRatioDisplayFormat() 
				throws UnableToSetParameterException;	
	
	/**
	 * If user wants to save the properties which have been set for the video output group,
	 * then they have to call this API. Otherwise Engine will not remember the last settings
	 * after the Box restarted
	 *
	 * @throws PersistentStoreException
	 *             when storing the data in the NVRAM has failed
	 */
	public void commitSettings() throws PersistentStoreException;
	
	/**
	 * Get the Preferred Aspect Ratio setting for the video output group.
	 *
	 * @return aspect_ratio:
	 *            ASPECT_RATIO_4_3 or ASPECT_RATIO_16_9.
	 */		
	public int getPreferredAspectRatio();

	/**
	 * Get the Preferred Display Format setting for the video output group.
	 * 
	 * @return display_format:
 	 * 			DisplayFormatType
	 */	
	public int getPreferredDisplayFormat();


	/**
	 * Set the Transient Aspect Ratio & Display Format for the video output group.
	 * <br>Only sets in Local cache.
	 * <br>Need to call Apply to set in MW.
	 * <br>No persistent storage.
	 * @param aspect_ratio
	 *            ASPECT_RATIO_4_3 or ASPECT_RATIO_16_9.
	 * @param display_format
	 * 			  DisplayFormatType
	 * @param type
	 *		TRANSIENT_SETTING_TYPE_CURRENT_SERVICE
	 * @throws IllegalArgumentException
	 * 		   If Invalid Aspect ratio or Display Format value is passed		
	 */	
	public void setTransientAspectRatioDisplayFormat(int aspect_ratio,int display_format,int type)	
					throws IllegalArgumentException;
	
	/**
	 * Apply the Transient Aspect Ratio & Display Format to the video output group.
	 * <br>Applies in MW the aspect ratio and display format values. 
	 * @param aspect_ratio
	 *            ASPECT_RATIO_4_3 or ASPECT_RATIO_16_9.
	 * @param display_format
	 * 			 DisplayFormatType
	 * @throws UnableToSetParameterException
	 * 		   If failed to set the requested Aspect Ratio and Display Format 
	 */	
	public void applyTransientAspectRatioDisplayFormat()	
					throws UnableToSetParameterException;	
	/**
	 * Get the currently applied Aspect Ratio setting in the drivers.
	 * 
	 * @return display_format:
	 * 			DisplayFormatTypes	 
	 * @throws Exception 
	 */		
	public int getCurrentAspectRatio() throws Exception;	
	/**
	 * Get the currently applied Display Format setting in the drivers.
	 * 
	 * @return display_format:
	 * 			DisplayFormatType	 
	 * @throws Exception 
	 */		
	public int getCurrentDisplayFormat() throws Exception;		

 }
