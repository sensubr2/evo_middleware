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
*  Task/Module Name    :   com.nds.core.Application.CoreMain object implementation
*  File Name           :  CoreMain.java
*  Author              :  James Wilson
*  Originated          :  James Wilson
*  Purpose             :  The startup code for a K2 application. This class contains
*                         the main() function that performs platform specific startup
*                         code and invokes the start() and stop() methods on the application.
*                         The application must sub-class com.nds.core.CoreApp.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.27  $$Author:   ishab  $$Date:   May 16 2007 13:04:08  $
*
******************************************************************************/

package com.nds.core;

import java.awt.Event;
import java.net.URL;
import java.util.Timer;

import com.nds.core.event.CoreEventCodes;
import com.nds.core.event.CoreEventManager;
import com.nds.core.event.CoreKeyEvent;
import com.nds.core.event.CoreKeyEventListener;

class EventCodeTranslator
{
    public static int translateCoreCodeToAWTCode(int coreCode)
    {
        int AWTEventCode;
        switch (coreCode)
        {
            case CoreEventCodes.EV_IR_KEY_ZERO:
            case CoreEventCodes.EV_FP_KEY_ZERO:
                AWTEventCode = STBEvent.ZERO;
                break;
            case CoreEventCodes.EV_IR_KEY_ONE:
            case CoreEventCodes.EV_FP_KEY_ONE:
                AWTEventCode = STBEvent.ONE;
                break;
            case CoreEventCodes.EV_IR_KEY_TWO:
            case CoreEventCodes.EV_FP_KEY_TWO:
                AWTEventCode = STBEvent.TWO;
                break;
            case CoreEventCodes.EV_IR_KEY_THREE:
            case CoreEventCodes.EV_FP_KEY_THREE:
                AWTEventCode = STBEvent.THREE;
                break;
            case CoreEventCodes.EV_IR_KEY_FOUR:
            case CoreEventCodes.EV_FP_KEY_FOUR:
                AWTEventCode = STBEvent.FOUR;
                break;
            case CoreEventCodes.EV_IR_KEY_FIVE:
            case CoreEventCodes.EV_FP_KEY_FIVE:
                AWTEventCode = STBEvent.FIVE;
                break;
            case CoreEventCodes.EV_IR_KEY_SIX:
            case CoreEventCodes.EV_FP_KEY_SIX:
                AWTEventCode = STBEvent.SIX;
                break;
            case CoreEventCodes.EV_IR_KEY_SEVEN:
            case CoreEventCodes.EV_FP_KEY_SEVEN:
                AWTEventCode = STBEvent.SEVEN;
                break;
            case CoreEventCodes.EV_IR_KEY_EIGHT:
            case CoreEventCodes.EV_FP_KEY_EIGHT:
                AWTEventCode = STBEvent.EIGHT;
                break;
            case CoreEventCodes.EV_IR_KEY_NINE:
            case CoreEventCodes.EV_FP_KEY_NINE:
                AWTEventCode = STBEvent.NINE;
                break;
            case CoreEventCodes.EV_IR_KEY_SELECT:
            case CoreEventCodes.EV_FP_KEY_SELECT:
                AWTEventCode = STBEvent.SELECT;
                break;
            case CoreEventCodes.EV_IR_KEY_CANCEL:
            case CoreEventCodes.EV_FP_KEY_CANCEL:
                AWTEventCode = STBEvent.CANCEL;
                break;
            case CoreEventCodes.EV_IR_KEY_LEFT:
            case CoreEventCodes.EV_FP_KEY_LEFT:
                AWTEventCode = Event.LEFT;
                break;
            case CoreEventCodes.EV_IR_KEY_UP:
            case CoreEventCodes.EV_FP_KEY_UP:
                AWTEventCode = Event.UP;
                break;
            case CoreEventCodes.EV_IR_KEY_RIGHT:
            case CoreEventCodes.EV_FP_KEY_RIGHT:
                AWTEventCode = Event.RIGHT;
                break;
            case CoreEventCodes.EV_IR_KEY_DOWN:
            case CoreEventCodes.EV_FP_KEY_DOWN:
                AWTEventCode = Event.DOWN;
                break;
            case CoreEventCodes.EV_IR_KEY_RED:
            case CoreEventCodes.EV_FP_KEY_RED:
                AWTEventCode = STBEvent.RED;
                break;
            case CoreEventCodes.EV_IR_KEY_GREEN:
            case CoreEventCodes.EV_FP_KEY_GREEN:
                AWTEventCode = STBEvent.GREEN;
                break;
            case CoreEventCodes.EV_IR_KEY_YELLOW:
            case CoreEventCodes.EV_FP_KEY_YELLOW:
                AWTEventCode = STBEvent.YELLOW;
                break;
            case CoreEventCodes.EV_IR_KEY_BLUE:
            case CoreEventCodes.EV_FP_KEY_BLUE:
                AWTEventCode = STBEvent.BLUE;
                break;
            case CoreEventCodes.EV_IR_KEY_CHANNEL_UP:
            case CoreEventCodes.EV_FP_KEY_CHANNEL_UP:
                AWTEventCode = STBEvent.CHANNEL_UP;
                break;
            case CoreEventCodes.EV_IR_KEY_CHANNEL_DOWN:
            case CoreEventCodes.EV_FP_KEY_CHANNEL_DOWN:
                AWTEventCode = STBEvent.CHANNEL_DOWN;
                break;
            case CoreEventCodes.EV_IR_KEY_VOLUME_UP:
            case CoreEventCodes.EV_FP_KEY_VOLUME_UP:
                AWTEventCode = STBEvent.VOLUME_UP;
                break;
            case CoreEventCodes.EV_IR_KEY_VOLUME_DOWN:
            case CoreEventCodes.EV_FP_KEY_VOLUME_DOWN:
                AWTEventCode = STBEvent.VOLUME_DOWN;
                break;
            case CoreEventCodes.EV_IR_KEY_MUTE:
            case CoreEventCodes.EV_FP_KEY_MUTE:
                AWTEventCode = STBEvent.MUTE;
                break;
            case CoreEventCodes.EV_IR_KEY_INFO:
            case CoreEventCodes.EV_FP_KEY_INFO:
                AWTEventCode = STBEvent.INFO;
                break;
            case CoreEventCodes.EV_IR_KEY_GUIDE:
            case CoreEventCodes.EV_FP_KEY_GUIDE:
                AWTEventCode = STBEvent.GUIDE;
                break;
            case CoreEventCodes.EV_IR_KEY_MOSAIC:
            case CoreEventCodes.EV_FP_KEY_MOSAIC:
                AWTEventCode = STBEvent.MOSAIC;
                break;
            case CoreEventCodes.EV_IR_KEY_HELP:
            case CoreEventCodes.EV_FP_KEY_HELP:
                AWTEventCode = STBEvent.HELP;
                break;
            case CoreEventCodes.EV_IR_KEY_TV:
            case CoreEventCodes.EV_FP_KEY_TV:
                AWTEventCode = STBEvent.TV;
                break;
            case CoreEventCodes.EV_IR_KEY_INTERACTIVE:
            case CoreEventCodes.EV_FP_KEY_INFO_INTERACTIVE:
                AWTEventCode = STBEvent.INTERACTIVE;
                break;
            case CoreEventCodes.EV_IR_KEY_BMAIL:
            case CoreEventCodes.EV_FP_KEY_BMAIL:
                AWTEventCode = STBEvent.BMAIL;
                break;
            case CoreEventCodes.EV_FP_KEY_A_INTERACTIVE:
                AWTEventCode = STBEvent.PRIVATE_03;
                break;
            case CoreEventCodes.EV_FP_KEY_B_INTERACTIVE:
                AWTEventCode = STBEvent.PRIVATE_04;
                break;
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
            case CoreEventCodes.EV_KEYBOARD_KEY_ESCAPE:
                AWTEventCode = Event.ESCAPE;
                break;
            case CoreEventCodes.EV_KEYBOARD_KEY_DELETE:
                AWTEventCode = Event.DELETE;
                break;
            case CoreEventCodes.EV_KEYBOARD_KEY_BACKSPACE:
                AWTEventCode = Event.BACK_SPACE;
                break;
            case CoreEventCodes.EV_KEYBOARD_KEY_ENTER:
                AWTEventCode = Event.ENTER;
                break;
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
            case CoreEventCodes.EV_KEYBOARD_KEY_UP:
                AWTEventCode = Event.UP;
                break;
            case CoreEventCodes.EV_KEYBOARD_KEY_DOWN:
                AWTEventCode = Event.DOWN;
                break;
            case CoreEventCodes.EV_KEYBOARD_KEY_LEFT:
                AWTEventCode = Event.LEFT;
                break;
            case CoreEventCodes.EV_KEYBOARD_KEY_RIGHT:
                AWTEventCode = Event.RIGHT;
                break;
            case CoreEventCodes.EV_IR_KEY_PLAY:
            case CoreEventCodes.EV_FP_KEY_PLAY:
                AWTEventCode = STBEvent.PLAY;
                break;
            case CoreEventCodes.EV_IR_KEY_STOP:
            case CoreEventCodes.EV_FP_KEY_STOP:
                AWTEventCode = STBEvent.STOP;
                break;
            case CoreEventCodes.EV_IR_KEY_PAUSE:
            case CoreEventCodes.EV_FP_KEY_PAUSE:
                AWTEventCode = STBEvent.PAUSE;
                break;
            case CoreEventCodes.EV_IR_KEY_RECORD:
            case CoreEventCodes.EV_FP_KEY_RECORD:
                AWTEventCode = STBEvent.RECORD;
                break;
            case CoreEventCodes.EV_IR_KEY_FF:
            case CoreEventCodes.EV_FP_KEY_FF:
                AWTEventCode = STBEvent.FF;
                break;
            case CoreEventCodes.EV_IR_KEY_REW:
            case CoreEventCodes.EV_FP_KEY_REW:
                AWTEventCode = STBEvent.REW;
                break;
            default:
                AWTEventCode = 0;
        }
        return AWTEventCode;
    }

    public static int translateActionKeyToAWTCode(int actionKey)
    {
        int AWTEventCode;
        switch (actionKey)
        {
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
            case CoreEventCodes.EV_KEYBOARD_ACTION_PAGE_UP:
                AWTEventCode = Event.PGUP;
                break;
            case CoreEventCodes.EV_KEYBOARD_ACTION_PAGE_DOWN:
                AWTEventCode = Event.PGDN;
                break;
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
            case CoreEventCodes.EV_KEYBOARD_ACTION_HOME:
                AWTEventCode = Event.HOME;
                break;
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
            case CoreEventCodes.EV_KEYBOARD_ACTION_END:
                AWTEventCode = Event.END;
                break;
            case CoreEventCodes.EV_KEYBOARD_ACTION_INSERT:
                AWTEventCode = Event.INSERT;
                break;
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
            case CoreEventCodes.EV_KEYBOARD_ACTION_LANG_TOGGLE:
                AWTEventCode = STBEvent.LANGUAGE_TOGGLE;
                break;
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
            case CoreEventCodes.EV_KEYBOARD_ACTION_F1:
                AWTEventCode = Event.F1;
                break;
            case CoreEventCodes.EV_KEYBOARD_ACTION_F2:
                AWTEventCode = Event.F2;
                break;
            case CoreEventCodes.EV_KEYBOARD_ACTION_F3:
                AWTEventCode = Event.F3;
                break;
            case CoreEventCodes.EV_KEYBOARD_ACTION_F4:
                AWTEventCode = Event.F4;
                break;
            case CoreEventCodes.EV_KEYBOARD_ACTION_F5:
                AWTEventCode = Event.F5;
                break;
            case CoreEventCodes.EV_KEYBOARD_ACTION_F6:
                AWTEventCode = Event.F6;
                break;
            case CoreEventCodes.EV_KEYBOARD_ACTION_F7:
                AWTEventCode = Event.F7;
                break;
            case CoreEventCodes.EV_KEYBOARD_ACTION_F8:
                AWTEventCode = Event.F8;
                break;
            case CoreEventCodes.EV_KEYBOARD_ACTION_F9:
                AWTEventCode = Event.F9;
                break;
            case CoreEventCodes.EV_KEYBOARD_ACTION_F10:
                AWTEventCode = Event.F10;
                break;
            case CoreEventCodes.EV_KEYBOARD_ACTION_F11:
                AWTEventCode = Event.F11;
                break;
            case CoreEventCodes.EV_KEYBOARD_ACTION_F12:
                AWTEventCode = Event.F12;
                break;
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
            default:
                AWTEventCode = 0;
        }
        return AWTEventCode;
    }
}

final
class FinalizerObject
{
	CoreApp	app		=	null;

	public
	void run()
	{
		if ( app != null )
		{
			if (natIsJEPGinTransitToFreeze() == true)
			{
				//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
				app.freeze();
				EngineManagerRepository.getInstance().cleanAll();
				//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
				/*
				 *invocation of cleanAll API of EngineManagerRepository 
				 *can be put outside the  if else , if issue is found with related to 
				 *Managers which is used by ITV as well.
				 *For more on this please refer the review link of ULive01943735
				 */
				Timer.cancelAllTimers();
			}
			else
			{
				app.stop();
				System.exit(0);
			}
		}
	}

	protected
	FinalizerObject( CoreApp app )
	{
		this.app = app;
	}

    private static native boolean natIsJEPGinTransitToFreeze();
}

/**
 * <code>CoreMain</code> is an internal class, used as a boot strap for launching
 * interactive applications which are based around the <code>CoreApp</code> base class.
 *
 * <p>Please see the overview section on <i>Building a CoreApp</i><p>
 */
public class CoreMain
{
    /* These are defined here rather than in CoreEventCodes as a user should not be able to get to them.
       The App Manager needs the caps lock key to pick the appropriate char mapping table, and space is
       special case handling due to fact it is defined as a fixed event rather than a redefinable key */
    private final static int EV_KEYBOARD_KEY_SPACE  = 0x00080605;

	private static native void setLauncherFinalizerObject( CoreApp app, FinalizerObject finalizerObject );

    /* Call to register the version of classes.zip with the native code. See CQ10567 */
    private static native void registerVersion (String major, String mid, String minor);

    /* Call to get the Java EPG launch state (whether in unfreeze or fresh start) */
    private static native boolean natIsJEPGinTransitToUnFreeze();

	private static native boolean isDebugMode();
	private static native void natSetAppicationStartListenerCallBack(AppicationStartListener h);
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START]//
	private static native void natSetApplicationHideListenerCallBack(ApplicationHideListener h);
	private static native void natSetApplicationShowListenerCallBack(ApplicationShowListener h);
	private static native void natSetApplicationPauseListenerCallBack(ApplicationPauseListener h);
	private static native void natSetApplicationResumeListenerCallBack(ApplicationResumeListener h);
	private static native void natSetApplicationReplaceFailedListenerCallBack(ApplicationReplaceFailedListener h);
	private static native void natResetSpecialKeyHandler();
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
    static CoreApp app = null;
	static FinalizerObject appFinal = null;

    static class AWTKeyListener implements CoreKeyEventListener
    {
        public boolean eventReceived (CoreKeyEvent e)
        {
            int     awt_code;
            Event   awt_event;
            int     id;
            boolean actionKey = false;
            boolean status = false;

            if (
                ((e.code >= CoreEventCodes.EV_KEYBOARD_KEY_FIRST_REDEFINABLE) &&
                 (e.code <= CoreEventCodes.EV_KEYBOARD_KEY_LAST_REDEFINABLE))
                || (e.code == EV_KEYBOARD_KEY_SPACE)
               )
            {
                // key is from the keyboard - could be a character
                int translation;
                translation = CoreEventManager.translateKeyPress(e.code);
                if (translation > CoreEventCodes.EV_KEYBOARD_ACTION_BASE)
                {
                    // The key translated to an action key
                    // translate the action key to an AWT code
                    awt_code = EventCodeTranslator.translateActionKeyToAWTCode(translation);
                    actionKey = true;
                }
                else
                {
                    // The key is a character - set the AWT code to the translated Unicode caracter
                    awt_code = translation;
                    actionKey = false;
                }
            }
            else
            {
                // an ordinary event - treat as an action key
                // translate key code to AWT code
                awt_code = EventCodeTranslator.translateCoreCodeToAWTCode(e.code);
                actionKey = true;
            }

            if (actionKey)
            {
                // create an AWT action Event object to pass to the apps keyDown method
                id = Event.KEY_ACTION;
            }
            else
            {
                id = Event.KEY_PRESS;
            }
            // call AWT handler method
            // create an AWT key press Event object to pass to the apps keyDown method
            awt_event = new Event(null /*target*/, 0 /*when*/,
                                  id, 0 /*x*/, 0 /*y*/,
                                  awt_code/*key*/, 0/*modifiers*/);
            // return the AWT keyDown return value (defaults to false = continue routing) */
            status = app.keyDown(awt_event, awt_code, e);
            if (status == false)
            {
                return app.keyDown(awt_event, awt_code);
            }

            return status;
        }
    }

	class AppicationStartListener {
		public void AppicationStartListenerCallback() {
			app.start();
		}
		public AppicationStartListener() {
			/* Default Constructor */
		}
	}
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START]//

	class ApplicationHideListener {
		public void ApplicationHideListenerCallback() {
			app.hide();
		}
		public ApplicationHideListener() {
			/* Default Constructor */
		}
	}

	class ApplicationShowListener {
		public void ApplicationShowListenerCallback() {
			app.show();
		}
		public ApplicationShowListener() {
			/* Default Constructor */
		}
	}

	class ApplicationPauseListener {
		public void ApplicationPauseListenerCallback() {
			app.pause();
		}
		 public ApplicationPauseListener() {
			 /* Default Constructor */
		}
	}

	class ApplicationResumeListener {
		public void ApplicationResumeListenerCallback() {
			app.resume();
		}

		public ApplicationResumeListener() {
			/* Default Constructor */
		}
	}

	class ApplicationReplaceFailedListener {
		public void ApplicationReplaceFailedListenerCallback() {
			app.newAppLaunchNotify(0);
		}

		public ApplicationReplaceFailedListener() {
			/* Default Constructor */
		}
	}
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
	private static AppicationStartListener appicationStartListener = null;

	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START]//
	private static ApplicationHideListener  applicationHideListener = null;
	private static ApplicationShowListener applicationShowListener = null;
	private static ApplicationPauseListener  applicationPauseListener = null;
	private static ApplicationResumeListener applicationResumeListener = null;
	private static ApplicationReplaceFailedListener applicationReplaceFailedListener = null;
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

	private void addAppicationStartListener() {
		appicationStartListener = new AppicationStartListener();
		natSetAppicationStartListenerCallBack(appicationStartListener);
	}

	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START]//
	private void addApplicationShowHideListener() {
		applicationHideListener = new ApplicationHideListener();
		applicationShowListener = new ApplicationShowListener();
		natSetApplicationHideListenerCallBack(applicationHideListener);
		natSetApplicationShowListenerCallBack(applicationShowListener);
	}

	private void addApplicationPauseResumeListener() {
		applicationPauseListener = new ApplicationPauseListener();
		applicationResumeListener = new ApplicationResumeListener();
		natSetApplicationPauseListenerCallBack(applicationPauseListener);
		natSetApplicationResumeListenerCallBack(applicationResumeListener);
	}

	private void addApplicationReplaceFailedListener() {
		applicationReplaceFailedListener = new ApplicationReplaceFailedListener();
		natSetApplicationReplaceFailedListenerCallBack(applicationReplaceFailedListener);
	}
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

	/**
	 * Main Application Entry Point. Installs default key handler and launches
	 * an application class instance, derived from <code>CoreApp</code>.
	 */
	public static void main(String[] args) {
		Class app_class;
		URL app_url;
		String app_name;
		String startApplicationName = null;
		final CoreMain coreMain = new CoreMain();
		/* registerVersion ("2", "1", "A"); */
		try {
			/*
			 * Find the app class name which will be the name of the FDR running
			 */
			app_url = com.nds.core.Environment.getDocumentBase();
			app_name = app_url.toString();
			startApplicationName = com.nds.core.Environment.getDocumentName();

			if (startApplicationName == null) {
				app_name = app_name.substring(app_name.lastIndexOf('/') + 1);
				/* get the class of the app */
				app_name = app_name.substring(0, app_name.lastIndexOf('.'));
			} else {
				app_name = startApplicationName;
			}
			app_class = java.lang.Class.forName(app_name);
			try {
				/* Create an object of the app class */
				app = (CoreApp) app_class.newInstance();

				appFinal = new FinalizerObject(app);
				setLauncherFinalizerObject(app, appFinal);

				if (natIsJEPGinTransitToUnFreeze() == true) {
					//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
					/* and finally call the applications unFreeze() method */
					app.unFreeze();
					//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
				} else {
					/*
					 * CQ#780508 : Engine key listener will get registered only
					 * at the time of boot up and will not be registered on EPG
					 * unfreeze
					 */

					/* Create the AWT 1.0 key listener */
					final AWTKeyListener h = new AWTKeyListener();
					CoreEventManager em = new CoreEventManager();
					em.addCoreKeyEventListener(null, h);
					em = null;

					//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START]//
					natResetSpecialKeyHandler();
					//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
					/* and finally call the applications start() method */
					if (isDebugMode() == false) {
						app.start();
					} else { /*
							 * Application start will be suspended in debugging
							 * mode
							 */
						coreMain.addAppicationStartListener();
					}
					//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START]//
					/* Register callbacks for show and hide of application */
					coreMain.addApplicationShowHideListener();

					/* Register callbacks for pause and resume of application */
					coreMain.addApplicationPauseResumeListener();

					/* Register callbacks for application replace fail */
					coreMain.addApplicationReplaceFailedListener();
					//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//

				}
			} catch (InstantiationException e) {
				e.printStackTrace();
			} catch (IllegalAccessException e) {
				e.printStackTrace();
			}
		} catch (ClassNotFoundException e) {
			e.printStackTrace();
		}
	}
}

