/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   com.nds.droid.app.testcases.xpush
 *  File Name               :   XpushUtils.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.xpush;

import com.nds.droid.framework.util.TestLog;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVCollectionInfo;
import com.nds.epg.xtvsi.XTVCollectionInfoList;
import com.nds.epg.xtvsi.XTVManager;

public class XpushUtils {

	public static final int INTIAL_WAIT = 15000;

	public static final int SUB_CATEGORY = 256;

	public static final int PUSH_INTERACTIVE_CATEGORY = 7;

	public static final int NORMAL_PUSH_CATEGORY = 1;

	public static XTVCollectionInfoList xtv_collection_info;

	/**
	 * 
	 * Checks if Xpush information is present on the disk
	 * 
	 * @return Xpush data present on the Disk
	 */
	public static boolean isXpushGroupInformationPresent() {
		boolean isxpushDataFound = false;

		try {
			xtv_collection_info = XTVManager.getInstance()
					.getXTVCollectionInfoList(
							XTVCollectionInfo.COLLECTION_TYPE_XPUSH);
			TestLog
					.debug("[XpushUtils] [isXpushGroupInformationPresent] The size of the list is "
							+ xtv_collection_info.size());
			if (xtv_collection_info != null && xtv_collection_info.size() > 0) {
				// Check if the first element is of type xpush
				if (((XTVCollectionInfo) xtv_collection_info.elementAt(0))
						.getCollectionType() == XTVCollectionInfo.COLLECTION_TYPE_XPUSH) {
					isxpushDataFound = true;
				}
			} else {
				isxpushDataFound = false;
				TestLog
						.info("[XpushUtils] [isXpushGroupInformationPresent] Xpush Singup list is empty");
			}
		} catch (BookingException e) {
			TestLog.info("Err: BookingException" + e.getMessage());
		}
		return isxpushDataFound;
	}

}
