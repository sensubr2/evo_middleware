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
 *  File Name           :  ContentCollectionFactoryImpl.java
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
package com.nds.core.epg.content.management;

import com.nds.epg.content.management.ContentCollectionException;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionFactory;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.Folder;
import com.nds.epg.appbase.JNI;

public class ContentCollectionFactoryImpl extends ContentCollectionFactory {

	/**
	 * Method will return the Content collection which is created according to
	 * the ContentCollection properties set in the ContentCollectionProperty
	 * object.
	 * 
	 * @param collectionType
	 *            specify the type of collection.
	 * @param collectionProperty
	 *            Object containing the properties to be set for the collection
	 *            at time of creation.
	 * @return the ContentCollection created.
	 * @throws IllegalArgumentException
	 *             if the properties are not set correctly.
	 * @throws ContentCollectionException
	 *             if ContentCollection could not be created.
	 */
	public ContentCollection createContentCollection(final int collectionType,
			final ContentCollectionProperty collectionProperty)
			throws ContentCollectionException {
		if ((collectionType != CONTENT_COLLECTION_TYPE_FOLDER)
				|| (collectionProperty == null)) {
			throw new IllegalArgumentException();
		}
		final Folder folder = new FolderImpl(collectionProperty);
		int status;
		status = natCreateContentCollection(folder);
		if (status != JNI.OK){
			throw new ContentCollectionException(status);
		}
		return folder;
	}

	private native int natCreateContentCollection(Folder folder);
}
