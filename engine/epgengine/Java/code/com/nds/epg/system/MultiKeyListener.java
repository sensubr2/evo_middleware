package com.nds.epg.system;

/**
 * Define the interface by which clients are notified of multiple key press with
 * the appropriate key combination.
 */
public interface MultiKeyListener {

	/**
	 * When front panel STANDBY key is pressed this value will be set to the
	 * method's multiKeyPressed(...) parameter keyCombination.
	 */
	public static int FP_POWER = 0x00000001;

	/**
	 * When front panel GUIDE key is pressed this value will be set to the
	 * method's multiKeyPressed(...) parameter keyCombination.
	 */
	public static int FP_GUIDE = 0x00000002;

	/**
	 * When front panel MENU key is pressed this value will be set to the
	 * method's multiKeyPressed(...) parameter keyCombination.
	 */
	public static int FP_MENU = 0x00000004;

	/**
	 * When front panel LEFT key is pressed this value will be set to the
	 * method's multiKeyPressed(...) parameter keyCombination.
	 */
	public static int FP_LEFT = 0x00000008;

	/**
	 * When front panel RIGHT key is pressed this value will be set to the
	 * method's multiKeyPressed(...) parameter keyCombination.
	 */
	public static int FP_RIGHT = 0x00000010;

	/**
	 * When front panel UP key is pressed this value will be set to the method's
	 * multiKeyPressed(...) parameter keyCombination.
	 */
	public static int FP_UP = 0x00000020;

	/**
	 * When front panel DOWN key is pressed this value will be set to the
	 * method's multiKeyPressed(...) parameter keyCombination.
	 */
	public static int FP_DOWN = 0x00000040;

	/**
	 * When front panel SELECT key is pressed this value will be set to the
	 * method's multiKeyPressed(...) parameter keyCombination.
	 */
	public static int FP_SELECT = 0x00000080;

	/**
	 * When front panel INTERACTIVE key is pressed this value will be set to the
	 * method's multiKeyPressed(...) parameter keyCombination.
	 */
	public static int FP_ACTIVE = 0x00000100;

	/**
	 * When front panel INFO key is pressed this value will be set to the
	 * method's multiKeyPressed(...) parameter keyCombination.
	 */
	public static int FP_INFO = 0x00000200;

	/**
	 * When front panel Channel up key is pressed this value will be set to the
	 * method's multiKeyPressed(...) parameter keyCombination.
	 */
	public static int FP_CHAN_UP = 0x00000400;

	/**
	 * When front panel Channel Down key is pressed this value will be set to the
	 * method's multiKeyPressed(...) parameter keyCombination.
	 */
	public static int FP_CHAN_DN = 0x00000800;

	/**
	 * When front panel Mosaic key is pressed this value will be set to the
	 * method's multiKeyPressed(...) parameter keyCombination.
	 */
	public static int FP_MOSAIC = 0x00001000;

	/**
	 * When front panel GO_BACK key is pressed this value will be set to the
	 * method's multiKeyPressed(...) parameter keyCombination.
	 */
	public static int FP_GO_BACK = 0x00002000;

	/**
	 * When front panel RECORD key is pressed this value will be set to the
	 * method's multiKeyPressed(...) parameter keyCombination.
	 */
	public static int FP_RECORD = 0x00004000; 
	
	/**
	 * When front panel STOP key is pressed this value will be set to the
	 * method's multiKeyPressed(...) parameter keyCombination.
	 */
	public static int FP_STOP = 0x00008000;

	/**
	 * When front panel Volume up key is pressed this value will be set to the
	 * method's multiKeyPressed(...) parameter keyCombination.
	 */
	public static int FP_VOL_UP = 0x00010000;

	/**
	 * When front panel Volume down key is pressed this value will be set to the
	 * method's multiKeyPressed(...) parameter keyCombination.
	 */
	public static int FP_VOL_DN = 0x00020000;

	/**
	 * When front panel Tv key is pressed, this value will be set to the
	 * method's multiKeyPressed(...) parameter keyCombination.
	 */
	public static int FP_TV = 0x00040000;

	/**
	 * By this method the application will get notified and telling that
	 * multiple keys have been pressed with the appropriate key combination.
	 * 
	 * @param keyCombination
	 *            ---- This parameter holds what all keys have been pressed.
	 *            This is actually a mask of the all keys which have been
	 *            pressed. e.g. to extract the keys from this mask one can use
	 *            this following approach.
	 *            
	 *            if ((keyCombination & FP_POWER) != 0) {
	 *			     // Standby key pressed
	 *			  }
	 *			  if ((keyCombination & FP_GUIDE) != 0) {
	 *			     // Guid key pressed
	 *			  }
	 */
	public void multiKeyPressed(int keyCombination);
}
