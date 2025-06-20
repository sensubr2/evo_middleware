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
*  Project Name        :  Krakatoa 2
*  Task/Module Name    :  java.awt.Event object implementation
*  File Name           :  Event.java
*  Author              :  James Wilson
*  Originated          :  James Wilson
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   Couls  $$Date:   18 Apr 2002 12:01:14  $
*
******************************************************************************/

package java.awt;

/**
 * This class represents an AWT 1.0 Event Object
 */
public class Event
{
	/**
	 * The target component. This indicates the component over which the
	 * event occurred or with which the event is associated.
	 */
	public Object target;

	/**
	 * The time stamp.
	 */
	public long when;

	/**
	 * Indicates which type of event the event is, and which other Event
	 * variables are relevant for the event.
	 */
	public int id;

	/**
	 * The x coordinate of the event.
	 */
	public int x;

	/**
	 * The y coordinate of the event.
	 */
	public int y;

	/**
	 * The key code of the key that was pressed in a keyboard event.
	 */
	public int key;

	/**
	 * The state of the modifier keys.
	 */
	public int modifiers;

	/**
	 * For MOUSE_DOWN events, this field indicates the number of consecutive
	 * clicks. For other events, its value is 0.
	 */
	public int clickCount;

	/**
	 * An arbitrary argument of the event.
	 */
	public Object arg;

	/**
	 * The next event. This field is set when putting events into a linked list.
	 */
	public Event evt;

//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	/**
	 * This flag indicates that the Shift key was down when the event occurred.
	 */
	final public static int SHIFT_MASK = 1;

	/**
	 * This flag indicates that the Control key was down when the event occurred.
	 */
	final public static int CTRL_MASK = 2;

	/**
	 * This flag indicates that the Meta key was down when the event occurred.
	 * For mouse events, this flag indicates that the right button was pressed or released.
	 */
	final public static int META_MASK = 4;
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

	/**
	 * This flag indicates that the Alt key was down when the event occurred.
	 * For mouse events, this flag indicates that the middle mouse button was
	 * pressed or released.
	 */
	final public static int ALT_MASK = 8;

	/**
	 * The Home key, a non-ASCII action key.
	 */
	final public static int HOME = 1000;

//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	/**
	 * The End key, a non-ASCII action key.
	 */
	final public static int END = 1001;

	/**
	 * The Page Up key, a non-ASCII action key.
	 */
	final public static int PGUP = 1002;

	/**
	 * The Page Down key, a non-ASCII action key.
	 */
	final public static int PGDN = 1003;
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
	/**
	 * The Up Arrow key, a non-ASCII action key.
	 */
	final public static int UP = 1004;

	/**
	 * The Down Arrow key, a non-ASCII action key.
	 */
	final public static int DOWN = 1005;

	/**
	 * The Left Arrow key, a non-ASCII action key.
	 */
	final public static int LEFT = 1006;

	/**
	 * The Right Arrow key, a non-ASCII action key.
	 */
	final public static int RIGHT = 1007;

//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	/**
	 * The F1 function key, a non-ASCII action key.
	 */
	final public static int F1 = 1008;

	/**
	 * The F2 function key, a non-ASCII action key.
	 */
	final public static int F2 = 1009;

	/**
	 * The F3 function key, a non-ASCII action key.
	 */
	final public static int F3 = 1010;

	/**
	 * The F4 function key, a non-ASCII action key.
	 */
	final public static int F4 = 1011;

	/**
	 * The F5 function key, a non-ASCII action key.
	 */
	final public static int F5 = 1012;

	/**
	 * The F6 function key, a non-ASCII action key.
	 */
	final public static int F6 = 1013;

	/**
	 * The F7 function key, a non-ASCII action key.
	 */
	final public static int F7 = 1014;

	/**
	 * The F8 function key, a non-ASCII action key.
	 */
	final public static int F8 = 1015;

	/**
	 * The F9 function key, a non-ASCII action key.
	 */
	final public static int F9 = 1016;

	/**
	 * The F10 function key, a non-ASCII action key.
	 */
	final public static int F10 = 1017;

	/**
	 * The F11 function key, a non-ASCII action key.
	 */
	final public static int F11 = 1018;

	/**
	 * The F12 function key, a non-ASCII action key.
	 */
	final public static int F12 = 1019;

	/**
	 * The Print Screen key, a non-ASCII action key.
	 */
	final public static int PRINT_SCREEN = 1020;

	/**
	 * The Scroll Lock key, a non-ASCII action key.
	 */
	final public static int SCROLL_LOCK = 1021;

	/**
	 * The Caps Lock key, a non-ASCII action key.
	 */
	final public static int CAPS_LOCK = 1022;

	/**
	 * The Num Lock key, a non-ASCII action key.
	 */
	final public static int NUM_LOCK = 1023;

//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
	/**
	 * The Pause key, a non-ASCII action key.
	 */
	final public static int PAUSE = 1024;

//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	/**
	 * The Insert key, a non-ASCII action key.
	 */
	final public static int INSERT = 1025;

	/**
	 * The Enter key.
	 */
	final public static int ENTER = 10;

	/**
	 * The BackSpace key.
	 */
	final public static int BACK_SPACE = 8;

	/**
	 * The Tab key.
	 */
	final public static int TAB = 9;

	/**
	 * The Escape key.
	 */
	final public static int ESCAPE = 27;

	/**
	 * The Delete key.
	 */
	final public static int DELETE = 127;

	/**
	 * The user has asked the window manager to kill the window.
	 */
	final public static int WINDOW_DESTROY = 201;

	/**
	 * The user has asked the window manager to expose the window.
	 */
	final public static int WINDOW_EXPOSE = 202;

	/**
	 * The user has asked the window manager to iconify the window.
	 */
	final public static int WINDOW_ICONIFY = 203;

	/**
	 * The user has asked the window manager to de-iconify the window.
	 */
	final public static int WINDOW_DEICONIFY = 204;

	/**
	 * The user has asked the window manager to move the window.
	 */
	final public static int WINDOW_MOVED = 205;
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

	/**
	 * The user has pressed a normal key.
	 */
	final public static int KEY_PRESS = 401;

	/**
	 * The user has released a normal key.
	 */
	final public static int KEY_RELEASE = 402;

	/**
	 * The user has pressed a non-ASCII action key. The key field contains a value that
	 * indicates that the event occurred on one of the action keys, which comprise the
	 * 12 function keys, the arrow (cursor) keys, Page Up, Page Down, Home, End, Print
	 * Screen, Scroll Lock, Caps Lock, Num Lock, Pause, and Insert.
	 */
	final public static int KEY_ACTION = 403;

	/**
	 * The user has released a non-ASCII action key. The key field contains a value that
	 * indicates that the event occurred on one of the action keys, which comprise the 12
	 * function keys, the arrow (cursor) keys, Page Up, Page Down, Home, End, Print Screen,
	 * Scroll Lock, Caps Lock, Num Lock, Pause, and Insert.
	 */
	final public static int KEY_ACTION_RELEASE = 404;

//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	/**
	 * The user has pressed the mouse button. The ALT_MASK flag indicates that the middle
	 * button has been pressed. The META_MASKflag indicates that the right button has been pressed.
	 */
	final public static int MOUSE_DOWN = 501;

	/**
	 * The user has released the mouse button. The ALT_MASK flag indicates that the middle
	 * button has been released. The META_MASKflag indicates that the right button has been released.
	 */
	final public static int MOUSE_UP = 502;

	/**
	 * The mouse has moved with no button pressed.
	 */
	final public static int MOUSE_MOVE = 503;

	/**
	 * The mouse has entered a component.
	 */
	final public static int MOUSE_ENTER = 504;

	/**
	 * The mouse has exited a component.
	 */
	final public static int MOUSE_EXIT = 505;

	/**
	 * The user has moved the mouse with a button pressed. The ALT_MASK flag indicates that
	 * the middle button is being pressed. The META_MASK flag indicates that the right button
	 * is being pressed.
	 */
	final public static int MOUSE_DRAG = 506;

	/**
	 * The user has activated the line up area of a scroll bar.
	 */
	final public static int SCROLL_LINE_UP = 601;

	/**
	 * The user has activated the line down area of a scroll bar.
	 */
	final public static int SCROLL_LINE_DOWN = 602;

	/**
	 * The user has activated the page up area of a scroll bar.
	 */
	final public static int SCROLL_PAGE_UP = 603;

	/**
	 * The user has activated the page down area of a scroll bar.
	 */
	final public static int SCROLL_PAGE_DOWN = 604;

	/**
	 * The user has moved the bubble (thumb) in a scroll bar, moving to an "absolute" position, rather than to an offset from the last postion.
	 */
	final public static int SCROLL_ABSOLUTE = 605;

	/**
	 * The scroll begin event.
	 */
	final public static int SCROLL_BEGIN = 606;

	/**
	 * The scroll end event.
	 */
	final public static int SCROLL_END = 607;

	/**
	 * An item in a list has been selected.
	 */
	final public static int LIST_SELECT = 701;

	/**
	 * An item in a list has been deselected.
	 */
	final public static int LIST_DESELECT = 702;
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

	/**
	 * This event indicates that the user wants some action to occur.
	 */
	final public static int ACTION_EVENT = 1001;

	/**
	 * Not part of JDK 1.4
	 */
	final public static int EVENT_FLAG_ACTION = 0x01;

//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	/**
	 * Not part of JDK 1.4
	 */
	final public static int EVENT_FLAG_FOCUS = 0x02;
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

	/**
	 * Not part of JDK 1.4
	 */
	final public static int EVENT_FLAG_KEY = 0x04;

//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	/**
	 * Not part of JDK 1.4
	 */
	final public static int EVENT_FLAG_MOUSE = 0x08;

	/**
	 * Not part of JDK 1.4
	 */
	final public static int EVENT_FLAG_MOUSEMOTION = 0x10;
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

	/**
	 * Not part of JDK 1.4
	 */
	final public static int EVENT_FLAG_ALL = 0x1F;

//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	/**
	 * NDS SPECIFIC: The first AWT event code. Not part of JDK 1.4
	 */
    final public static int FIRST_ID = SHIFT_MASK;
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

	/**
	 * NDS SPECIFIC: The last AWT event code. Used by NDS classes that extend
	 * the Event class with iTV specific key codes.
	 */
    final public static int LAST_ID = 1025;


	/**
	 * Creates an instance of Event with the specified target component, event type, and argument.
	 *
	 * @param	target	the target component.
	 * @param	id		the event type.
	 * @param	arg		the specified argument.
	 */
	public
	Event(Object target, int id, Object arg)
	{
		this(target, 0, id, 0, 0, 0, 0, null);
	}


	/**
	 * Creates an instance of Event, with the specified target component, time stamp, event
	 * type, x and y coordinates, keyboard key, state of the modifier keys, and an argument
	 * set to null.
	 *
	 * @param	target	the target component.
	 * @param	when	the time stamp.
	 * @param	id		the event type.
	 * @param	x		the x coordinate.
	 * @param	y		the y coordinate.
	 * @param	key		the key pressed in a keyboard event.
	 * @param	modifiers	the state of the modifier keys.
	 */
	public
	Event(Object target, long when, int id, int x, int y, int key, int modifiers)
	{
		this(target, when, id, x, y, key, modifiers, null);
	}

	/**
	 * Creates an instance of Event, with the specified target component, time stamp, event
	 * type, x and y coordinates, keyboard key, state of the modifier keys, and an argument.
	 *
	 * @param	target	the target component.
	 * @param	when	the time stamp.
	 * @param	id		the event type.
	 * @param	x		the x coordinate.
	 * @param	y		the y coordinate.
	 * @param	key		the key pressed in a keyboard event.
	 * @param	modifiers	the state of the modifier keys.
	 * @param	arg		the specified argument.
	 */
	public
	Event(Object target, long when, int id, int x, int y, int key, int modifiers, Object arg)
	{
		this.target = target;
		this.when = when;
		this.id = id;
		this.x = x;
		this.y = y;
		this.key = key;
		this.modifiers = modifiers;
		this.arg = arg;
	}

//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
	/**
	 * Checks if the Control key is down.
	 * @return	<code>true</code> if the key is down; <code>false</code> otherwise.
	 */
	public
	boolean controlDown()
	{
	    return (false);
	}

	/**
	 * Checks if the Meta key is down.
	 * @return	<code>true</code> if the key is down; <code>false</code> otherwise.
	 */
	public
	boolean metaDown()
	{
	    return (false);
	}

	/**
	 * Checks if the Shift key is down.
	 * @return	<code>true</code> if the key is down; <code>false</code> otherwise.
	 */
	public
	boolean shiftDown()
	{
	    return (false);
	}
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

	/**
	 * Returns a string representing the state of this Event. This method is intended to be used only for debugging purposes, and the content and format of the returned string may vary between implementations. The returned string may be empty but may not be null.
	 */
	protected
	String paramString()
	{
		return "java.awt.Event [" + target + ", " + id + ", " + arg + ", " + x + "," + y + "]";
	}

	/**
	 * Returns a representation of this event's values as a string.
	 */
	public
	String toString()
	{
		return paramString();
	}

	/**
	 * Translates this event so that its x and y coordinates are increased by dx and dy, respectively.
	 * This method translates an event relative to the given component. This involves, at a minimum, translating the coordinates into the local coordinate system of the given component. It may also involve translating a region in the case of an expose event.
	 *
	 * @param
	 *        x    the distance to translate the x coordinate.
	 *        y    the distance to translate the y coordinate.
	 */
	public
	void translate(int x, int y)
	{
	    // nothing to do
	}

}
