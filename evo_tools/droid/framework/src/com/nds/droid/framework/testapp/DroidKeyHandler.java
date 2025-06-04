package com.nds.droid.framework.testapp;
import com.nds.droid.framework.util.TestLog;


public class DroidKeyHandler{

	private static DroidKeyListener DKLObj = null;
	
	public void registerDroidKeyListener( Object Obj)
	{
		DKLObj = (DroidKeyListener)Obj;
	}

	public boolean  droidKeydown(java.awt.Event e, int key)
	{
		boolean status = false;
		if(DKLObj != null)
			status = DKLObj.Keydown(e, key);
		else
			TestLog.fwLog("DroidKeyHandler:Listener not registered");
		return status;
	}
}


