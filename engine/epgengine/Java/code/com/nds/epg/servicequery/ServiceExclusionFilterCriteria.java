/* ******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.servicequery								*
 *  File Name           :  ServiceExclusionFilterCriteria.java                 *
 *  Author              :  Basavaraj Natikar                                    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:       $$Author:     $$Date:     $ 	                            *
 *                                                                             	*
 ****************************************************************************** */
package com.nds.epg.servicequery;

import com.nds.core.FeatureNotSupportedException;
import com.nds.epg.si.service.DVBService;

/**
 * <p>
 * <code>ServiceExclusionFilterCriteria</code> is the Filter interface for query the
 * Services from System database.
 * </p>
 *
 * <p>
 * ServiceExclusionFilterCriteria provides the various types of service filtering
 * functionality for the System Database.
 * </p>
 */
public final class ServiceExclusionFilterCriteria {

	private static final int EXCLUSION_FILTER_MASK_NONE = 0x000000;

	/**
	 * Service exclusion Filter Mask for user list source removal.
	 */
	private static final int EXCLUSION_FILTER_MASK_USER_LIST_SOURCE = 0x000001;

	/**
	 * Service exclusion Filter Mask for user id list source removal.
	 */
	private static final int EXCLUSION_FILTER_MASK_USER_ID = 0x000002;   

        /**
        * Service exclusion Filter Mask for removal of unauthorized service
        * when an authorized simulcast service exists.
        */
        private static final int EXCLUSION_FILTER_MASK_AUTHORIZED_SIMULCAST_SERVICE = 0x000004;

	/**
	 * Service exclusion Filter Mask for removal of services which belongs to certain TS.
	 */
	public static final int EXCLUSION_FILTER_MASK_TRANSPORTSTREAM = 0x000008;

	private int exclusionCriteriMask;
	private int userIDMask;
	private int sourceMask;
       private int simulcastServiceLinkageId;
		
	public ServiceExclusionFilterCriteria()
	{
		exclusionCriteriMask = EXCLUSION_FILTER_MASK_NONE;
		userIDMask =0;
		sourceMask =0;
              simulcastServiceLinkageId = 0;
	}

	/**
	 * Method sets the UserID for removing the specific user id 
	 * services which is present in the source service list. 
	 * <br> <br>
	 * Note: Currently it is supported only for the skipped service and 
	 * {@link com.nds.epg.si.service.DVBService.java#USER_ALL} is not supported.
	 * 
	 * @param userIDMask
	 *  user id mask which needs to filtered. The constant 
	 *  values are defined in  
	 *  {@link com.nds.epg.si.service.DVBService.java}
	 *
	 * @throws IllegalArgumentException
	 *            if invalid parameter is passed and if USER_ALL is 
	 *            passed
	 */ 
	public void setUserIDMask(final int userIDMask) {
		if (userIDMask < DVBService.USER_ID_1 && userIDMask > DVBService.USER_ALL) {
		    throw new IllegalArgumentException();
		}
		this.userIDMask = userIDMask;
		this.exclusionCriteriMask |= EXCLUSION_FILTER_MASK_USER_ID;	
	}

	/**
	 * Method sets the Source mask for removing the specific 
	 * services which is present in the source service list. 
	 * <br> <br>
	 * Note: Currently it is supported only for the skipped service
	 * @param sourceIDMask
	 *            user id mask which needs to filtered. The constant 
	 *            values are defined in  
	 * {@link com.nds.epg.si.service.DVBService.java}
	 *
	 * @throws IllegalArgumentException
	 *            if invalid parameter is passed.
	 * @throws  FeatureNotSupportedException
	 *            if USER_ID_SOURCE_SKIPPED_SERVICE_MASK is not set and   
	 * any other mask is set
	 */ 

	public void setUserListSourceMask(final int sourceMask) {
		if (sourceMask != EnhancedServiceFilter.USER_ID_SOURCE_SKIPPED_SERVICE_MASK) {
				throw new FeatureNotSupportedException();
		}
	    this.sourceMask = sourceMask;
	    this.exclusionCriteriMask |= EXCLUSION_FILTER_MASK_USER_LIST_SOURCE;	
	}
	
	/**
	 * Method gets the UserIDMask set for removing the specific user id 
	 * services which is present in the source service list. 
	 * <br> <br>
	 * Note: Currently it is supported only for the skipped service and 
	 * {@link com.nds.epg.si.service.DVBService.java#USER_ALL} is not supported.
	 * 
	 * @return userIDMask
	 *            user id mask which needs to filtered. The constant 
	 *            values are defined in  
	 * {@link com.nds.epg.si.service.DVBService.java}
	 *
	 */
	public int getUserIDMask() {
		return this.userIDMask;
	}

	/**
	 * Method gets the List Source Mask set for removing the specific
	 * services which is present in the source service list. 
	 * <br> <br>
	 * Note: Currently it is supported only for the skipped service and 
	 * {@link com.nds.epg.si.service.DVBService.java#USER_ALL} is not supported.
	 * @return userListSourceMask
	 *           user list source mask which needs to filtered. 
	 *           The constant values are defined in  
	 * {@link com.nds.epg.si.service.DVBService.java}
	 *
	 */
	public int getUserListSourceMask() {
		return this.sourceMask;
	}

        /**
         * Method sets the Simulcast service linkge id
         * service shall be excluded if unauthorozied and the simulcast service is authorized.
         *
         * @param linkageId
         *  linkage id used to get the simulcast service details
         */
        public void setSimulcastServiceLinkage(final int linkageId) {

            this.simulcastServiceLinkageId = linkageId;
            this.exclusionCriteriMask |= EXCLUSION_FILTER_MASK_AUTHORIZED_SIMULCAST_SERVICE;
        }

        /**
         * Method gets the Simulcast service linkge id
         *
         * @return simulcastServiceLinkageId
         */
        public int getSimulcastServiceLinkage() {

            return this.simulcastServiceLinkageId;
        }

	/**
	 * Method to set service exclusion filter criteria
	 * It is generic method to set service exclusion filter criteria alone.
	 *
	 * @param filterCriteria
	 *  	filterCriteria, currently supported values are
	 *	{@link ServiceExclusionFilterCriteria#EXCLUSION_FILTER_MASK_USER_LIST_SOURCE}
	 *	{@link ServiceExclusionFilterCriteria#EXCLUSION_FILTER_MASK_USER_ID}
	 *	{@link ServiceExclusionFilterCriteria#EXCLUSION_FILTER_MASK_AUTHORIZED_SIMULCAST_SERVICE}
	 *	{@link ServiceExclusionFilterCriteria#EXCLUSION_FILTER_MASK_TRANSPORTSTREAM}
	 * @throws IllegalArgumentException
	 *            if invalid parameter is passed.
	 */
	public void setCriteria(final int filterCriteria) {

	    if (filterCriteria < EXCLUSION_FILTER_MASK_NONE && filterCriteria > EXCLUSION_FILTER_MASK_TRANSPORTSTREAM) {
		throw new IllegalArgumentException();
	    }
	    this.exclusionCriteriMask |= filterCriteria;
	}

	/**
	 * Method retunrs service exclusion filter criteria set using any set methods
	 *
	 * @return exclusionCriteriMask
	 *      The constant values are defined as
	 *	{@link ServiceExclusionFilterCriteria#EXCLUSION_FILTER_MASK_USER_LIST_SOURCE}
	 *	{@link ServiceExclusionFilterCriteria#EXCLUSION_FILTER_MASK_USER_ID}
	 *	{@link ServiceExclusionFilterCriteria#EXCLUSION_FILTER_MASK_AUTHORIZED_SIMULCAST_SERVICE}
	 *	{@link ServiceExclusionFilterCriteria#EXCLUSION_FILTER_MASK_TRANSPORTSTREAM}
	 *
	 */
	public int getCriteria() {

            return this.exclusionCriteriMask;
        }
}

