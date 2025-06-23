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
 *  Task/Module Name    :  com.nds.epg.system									*
 *  File Name           :  PersistentStoreManager.java             				*
 *  Author              :  Raghu G                                          	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  														*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.5  $$Author:   satisha  $$Date:   Apr 27 2007 18:20:26  $ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.system.persistentstore;

import com.nds.core.epg.system.persistentstore.PersistentStoreManagerImpl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.service.EPGServiceListInfo;

/**
 * <code>PersistentStoreManager</code> manages the retrieval and storing of
 * information from/to the NVRAM. An instance of this class has to be created to
 * read/write from the Engines NVRAM
 * 
 */
public abstract class PersistentStoreManager {

	private static PersistentStoreManager _Instance = null;

    /* This Mask will mark not found service as deleted in the stored service
     * list during Commit.
     */
    public static final int COMMIT_OPER_MARK_DELETED = 0x01;

    /* This Mask will check whether service is already stored.
     * If already stored, it will not be added again.
     */
    public static final int COMMIT_OPER_REMOVE_DUPLICATE = 0x02;
    
	/**
	 * Protected constructor to ensure no one can create an instance
	 * 
	 */
	protected PersistentStoreManager() {
		/* Default constructor */
	}

	/**
	 * Gets the only instance of the <code>PersistentStoreImpl</code> class
	 */
	public static PersistentStoreManager getInstance() {
		if (_Instance == null) {
			_Instance = new PersistentStoreManagerImpl();
		}
		return _Instance;
	}

	/**
	 * Set the given data into the EPG byte buffer in persistent store. This
	 * buffer is very limited in size. Application can use this buffer to store
	 * in Persistance. Note current maximum length supported is 20 bytes.
	 * 
	 * Example: Applicatio want to store 5 bytes and they want to start from 4
	 * index then pass the bufferLength =5 and bufferStartIndex =4.
	 * 
	 * @param bufferIn
	 *            The buffer containing the data to be written
	 * @param startIndex
	 *            The starting index of buffer
	 * @param bufferLength
	 *            The length of the data in the buffer
	 * 
	 * @return
	 * 
	 * @throws PersistentStoreException
	 *             if unable to set EPG Buffer
	 * @throws InvalidParameterException
	 */
	public abstract void setEPGBuffer(byte[] bufferIn, int startIndex,
			int bufferLength) throws PersistentStoreException,
			InvalidParameterException;

	/**
	 * Get the EPG byte data from persistent store into the passed buffer The
	 * buffer is limited in size and will get a maximum of 20 bytes
	 * 
	 * Example: Applicatio want to get 5 bytes and they want to start from 4
	 * index then pass the bufferLength =5 and bufferStartIndex =4.
	 * 
	 * @param startIndex
	 *            The starting index of buffer
	 * @param length
	 *            The size of the buffer
	 * 
	 * @return Byte Array of EPG Buffer
	 * 
	 * @throws PersistentStoreException
	 *             invalid EPG Buffer
	 * @throws InvalidParameterException
	 */
	public abstract byte[] getEPGBuffer(int startIndex, int length)
			throws PersistentStoreException, InvalidParameterException;

	
	/**
	* Get Nvram Version information from PersistentStore
	*
	* @return NvramVersionInfo object
	*
	* @throws PersistentStoreException
	*			Not able to read Nvram Version Info
	*/
	public abstract NvramVersionInfo getNvramVersionInfo() throws PersistentStoreException ;

/**
 * This method resets the NVRAM settings based on the NvramItem array .
 *
 * NOTE: NV_ALL_ITEM clears the whole EPG AREA NVRAM except NV_BOOKED_PROGRAM,NV_CURRENCY_FORMAT,
 *       NV_BOOKED_PROGRAM_HISTORY, NV_DU_CFG, NV_DU_DIAGNOSTICS, NV_BOX_INFO, NV_USER_MONITORING
 *
 * There are two possible ways to clear the nvram content from application as follows 
 *
 * 1) Epg can invokes this Api resetSettings() with NV_ALL_ITEM. 
 *    NV_ALL_ITEM clears the EPG NVRAM items, which are listed in CLIENT_USER_NVRAM_ITEM_LIST defined in client.h.
 *    If the list is not defined, then it will clear the whole EPG AREA NVRAM item except NV_BOOKED_PROGRAM, NV_CURRENCY_FORMAT,
 *    NV_BOOKED_PROGRAM_HISTORY, NV_DU_CFG, NV_DU_DIAGNOSTICS, NV_BOX_INFO, NV_USER_MONITORING.
 *    Then it updates the nvram setup done status as false.
 * 
 * 2) Epg can invokes this Api resetSettings() with array of NVRAM Item depends on requirment. 
 *    Then EPG has to updates the nvram version info via api SystemManager.getInstance().updateSetupDone(int)with 
 *    value (True/False). 
 *
 * @param nvramItemArray
 *			  The nvramItemArray should be an array of NvramItemType, which are to be reset with default values.
 * @throws PersistentStoreException
 *			   If an error occured
 * @throws InvalidParameterException
 * @see com.nds.epg.system.persistentstore.NvramItemType
 */
public abstract void resetSettings(int[] nvramItemArray )
			throws PersistentStoreException, InvalidParameterException;

	/**
	 * Method to Saves EPG Service list.
	 * 
	 * Note: It is mandatory to destroy all EPG service Lists and create them
	 * again.All Lists belonging to this category will be committed.
	 * 
	 * @param listCategory:
	 *            takes List category values of
	 *            com.nds.epg.servicequery.EPGServiceList.
	 * @throws PersistentStoreException
	 *             If an error occured in storage.
	 * @throws InvalidParameterException
	 *             If function called for Read Only
	 *             lists(LIST_CATEGORY_GENERIC,LIST_CATEGORY_SERVICE_GENRE,LIST_CATEGORY_OTHER_NETWORK_SEARCH, LIST_CATEGORY_SKIPPED_SERVICE) .
	 */
	public abstract void commit(int listCategory)
			throws PersistentStoreException, InvalidParameterException;

    /**
     * Method: Saves the EPGServiceList (Other Network Services list) to the persistent store.
     * It expects all the scaned services as input.
     * Based on the second parameter it will decide what operation to perform before commit.
     * Operation - COMMIT_OPER_MARK_DELETED: will mark not found service as deleted
     *             in the stored service list.
     * Operation - COMMIT_OPER_REMOVE_DUPLICATE: will check whether service is already stored.
                   If already stored, it will not be added again.
     *
     * @param EPGServiceList: Scanned service list.
     * @param operMask: COMMIT_OPER_MARK_DELETED - Services not found during scan
     * will be marked as deleted. Services will be deleted if it is not found in
     * MAX (e.g. 4 times) consecutive scans.
     *                  COMMIT_OPER_REMOVE_DUPLICATE - Scanned service will be ignored
     * if is already stored. 
     * 
     * @throws PersistentStoreException
     *             If an error occured in storage.
     * @throws InvalidParameterException
     *             If function called for Read Only
     *             lists(LIST_CATEGORY_GENERIC,LIST_CATEGORY_SERVICE_GENRE,LIST_CATEGORY_OTHER_NETWORK_SEARCH).
     */
    public abstract void commit(EPGServiceList serviceList, int operMask)
            throws PersistentStoreException, InvalidParameterException;

	/**
	 * Method Restores the Services to a last committed state. All the
	 * modifcations done on the Modifiable list after the last successful commit
	 * are reverted.
	 * 
	 * @param listCategory
	 *            takes List category values of
	 *            com.nds.epg.servicequery.EPGServiceList.
	 * @throws PersistentStoreException
	 *             If an error occured in storage.
	 * @throws InvalidParameterException
	 *             If function called for Read Only
	 *             lists(LIST_CATEGORY_GENERIC,LIST_CATEGORY_SERVICE_GENRE,LIST_CATEGORY_OTHER_NETWORK_SEARCH, LIST_CATEGORY_SKIPPED_SERVICE).
	 */
	public abstract void rollback(int listCategory)
			throws PersistentStoreException, InvalidParameterException;

	/**
	 * This method is used to get the EPG service list information from
	 * persistent store. This information can be used to get the filter or sort
	 * criteria used for last EPG/browse service list creation.
	 * <p>
	 * For example if an user has create favorite alphabetically sorted service
	 * list then on next boot-up sort criteria information can be fetched from
	 * persistent store using this method and application can create the service
	 * list with same last user applied criteria.
	 * <p>
	 * In persistent store there can be more than one service list information
	 * available. Application needs to maintain the index for each service or
	 * browse list. This index must be used to query the service list
	 * information and to persist the same.
	 * 
	 * @param epgServiceListIndex
	 *            :-Index from where EPG service list info needs to be fetched.
	 * 
	 * @return : {@link EPGServiceListInfo} which has all relevant information
	 *         used for EPG service list creation.
	 * 
	 * @throws PersistentStoreException :
	 *             if fails to get the data from persistent store.
	 * 
	 * @throws IllegalArgumentException :
	 *             if serviceListIndex in invalid. i.e. either less than 0 or
	 *             greater than the available number of EPG service lists.
	 */
	public abstract EPGServiceListInfo getEPGServiceListInfo(
			int epgServiceListIndex) throws PersistentStoreException,
			IllegalArgumentException;

	/**
	 * Returns the country code persisted in NVRAM. country code will be
	 * persisted on
	 * {@link com.nds.epg.videoguard.VideoGuardManager#setCountryAndRegion(String, byte)}
	 * call. The other flow from VideoGuard getCountryCode is getting from Smart
	 * card also based on project configuration. To get specifically from
	 * storage implementing from Persistent storage flow.
	 *
	 * @return String the country code
	 *
	 * @throws PersistentStoreException
	 *             exception on NVRAM read fail. The message id for the
	 *             exception will be
	 * @link com.nds.core.epg.system.persistentstore.PersistentStoreException#COUNTRY_CODE_RETRIEVAL_FAILED
	 */
	public abstract String getCountryCode() throws PersistentStoreException;

	/**
	 * This method is used to set the EPG service list information in persistent
	 * store. This information can be used on next EPG service list creation
	 * after boot-up.
	 * <p>
	 * For example if an user has created favorite alphabetically sorted EPG
	 * service list or browse list then on next boot-up sort criteria
	 * information can be fetched from persistent store and application can
	 * create the service list with same last user applied criteria.
	 * <p>
	 * In persistent store there can be more than one service list information
	 * available. Application needs to maintain the index for each service or
	 * browse list. This index must be used to persist and query the service
	 * list information for each service list.
	 * 
	 * @param epgServiceListInfo :
	 *            {@link EPGServiceListInfo}object which has all relevant
	 *            information used for EPG service list creation.
	 * 
	 * @param epgServiceListIndex
	 *            :-Index from where EPG service list info needs to be fetched.
	 * 
	 * 
	 * @throws PersistentStoreException :
	 *             if fails to set the data in persistent store.
	 * 
	 * @throws IllegalArgumentException :
	 *             if serviceListIndex in invalid. i.e. either less than 0 or
	 *             greater than the available number of service lists.
	 */
	public abstract void setEPGServiceListInfo(
			EPGServiceListInfo epgServiceListInfo, int epgServiceListIndex)
			throws PersistentStoreException, IllegalArgumentException;
}

