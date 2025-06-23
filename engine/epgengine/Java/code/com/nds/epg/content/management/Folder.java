/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.content.management
 *  File Name           :  Folder.java
 *  Author              :  Asha Thampi
 *  Originated          :  
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:     $$Author:     $$Date:   Oct 22 2012 12:00:02  $
 *
 ******************************************************************************/

package com.nds.epg.content.management;

/**
 * <p>
 * <code>Folder</code> is a type of content collection and provides interface
 * for adding or removing content from the folder. It allows operations like add
 * an event, remove an event, get list of content present in a folder. A folder
 * can be created using
 * {@link ContentCollectionFactory#createContentCollection(int, ContentCollectionProperty)}
 * </p>
 * 
 * <pre>
 * Sample code flow:
 * // create a folder by name "MYFOLDER" 
 * 	ContentCollectionFactory	collectionFactory = ContentCollectionFactory.getInstance();
 * String str = new String("MY FOLDER");
 * 	ContentCollection	folder = null;
 * ContentCollectionProperty contentCollectionProperty = ContentCollectionProperty.getContentCollectionProperty();
 * contentCollectionProperty.setProperty(ContentCollectionPropertyType.NAME, str);
 * 	try{
 * 		folder = collectionFactory.createContentCollection(ContentCollectionFactory.CONTENT_COLLECTION_TYPE_FOLDER, contentCollectionProperty);
 * 		
 * 	} catch (ContentCollectionException e){
 * 		e.printStackTrace();
 * 	}
 * </pre>
 * 
 * <pre>
 * Adding an XTVEvent to a folder:
 * Application can add an XTVEvent to the folder by using the {@link Folder#add(com.nds.core.content.Content)} method.
 * 
 * Application can query the number of elements of a folder using the {@link Folder#getChildCount()} method.
 * 
 * Application can iterate through the contents of a folder by getting a {@link ContentIterator} object from the 
 * {@link Folder#getIterator()} method.
 * </pre>
 * 
 * <pre>
 * Sample code for updating the lock property of a folder.
 * ContentCollectionProperty contentCollectionProperty = ContentCollectionProperty.getContentCollectionProperty();
 * 		Boolean enable = new Boolean(true);
 * 		boolean ret = false;
 * 		contentCollectionProperty.setProperty(ContentCollectionPropertyType.LOCK_ENABLED, enable);
 * 		ret = folder.updateCollectionProperty(contentCollectionProperty);
 * </pre>
 * 
 * <pre>
 * Auto tagging a folder to a specific genre type. If this is set, all the events recorded subsequenetly for that genre will
 * 		appear in that folder.
 * 		AutoGroupCriteria autoGroupCriteria = AutoGroupCriteria.getAutoGroupCriteria();
 * 		//set auto tag criteria for genre
 * 		int mainGenre = DVBEventCategory.CATEGORY_EDUCATION_SCIENCE_FACTUAL;
 * 		int subGenre = DVBEventCategory.EDUCATION_SCIENCE_FACTUAL_SUB_CATEGORY_NATURE_ANIMALS_ENVIRONMENT;
 * 		autoGroupCriteria.setEventCategory((DVBEventCategory.getDVBEventCategory(mainGenre, subGenre)));
 * 		ContentCollectionProperty contentCollectionProperty = ContentCollectionProperty.getContentCollectionProperty();
 * 		contentCollectionProperty.setProperty(ContentCollectionPropertyType.AUTO_GROUP_CRITERIA, autoGroupCriteria);
 * 		folder.update(contentCollectionProperty);
 * </pre>
 */

public interface Folder extends ContentCollection {

}
