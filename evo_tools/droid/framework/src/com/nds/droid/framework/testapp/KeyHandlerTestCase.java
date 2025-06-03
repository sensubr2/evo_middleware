package com.nds.droid.framework.testapp;

public  abstract class KeyHandlerTestCase extends TestCase implements DroidKeyListener{

	private DroidKeyHandler DKHObj = null;
    public KeyHandlerTestCase()
    {
        DKHObj = new DroidKeyHandler();
        DKHObj.registerDroidKeyListener(this);
    }
 
}

