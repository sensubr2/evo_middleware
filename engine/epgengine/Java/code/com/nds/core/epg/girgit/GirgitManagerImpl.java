//[FEATURE_GIRGIT_1_0_START]//

package com.nds.core.epg.girgit;

import com.nds.epg.girgit.*;
import com.nds.epg.appbase.JNI;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.core.epg.system.persistentstore.PersistentStoreManagerImpl;
import com.nds.epg.system.persistentstore.PersistentStoreException;


public class GirgitManagerImpl extends GirgitManager {

public DuControl getDuControl() throws GirgitException
{
	final DuControl du = new DuControlImpl();
//[FEATURE_GIRGIT_1_0_END]//

//[FEATURE_DU_TARGETING_START]//
   if(natGetDuControl(du) == JNI.ERROR)
   {
       throw new GirgitException(0, "Unable to get DU Control object");
   }
//[FEATURE_DU_TARGETING_END]//

//[FEATURE_GIRGIT_1_0_START]//
   return du;
}

	public ThemeInfo getThemeInfo() throws PersistentStoreException {
		return (((PersistentStoreManagerImpl)(PersistentStoreManager.getInstance())).getThemeInfo());
	}
//[FEATURE_GIRGIT_1_0_END]//

//[FEATURE_DU_TARGETING_START]//
 private static native int natGetDuControl(DuControl du);
//[FEATURE_DU_TARGETING_END]//

//[FEATURE_GIRGIT_1_0_START]//
}
//[FEATURE_GIRGIT_1_0_END]//

