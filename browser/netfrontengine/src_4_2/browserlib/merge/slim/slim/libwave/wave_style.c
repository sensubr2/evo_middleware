/*
	wave_style.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


#include <slim/libwave.h>

/* variable */

/* function */

/* API */

void
TWave_GUIStyle_Initialize(TWave *in_wave)
{
	SLIM_ENTER(TWave_GUIStyle_Initialize);

	/* window scrollbar */
	/* fScrollSize must be 0, 5 or more. fScrollKnobMinSize must be 4 or more. */
	in_wave->fGUIStyle.fScroll.fScrollSize = 16;									/* width(vertical) or height(horizontal). */
	in_wave->fGUIStyle.fScroll.fSeparatorWidth = 1;								/* separator width between bar and cross area */
	in_wave->fGUIStyle.fScroll.fButtonBorder = 1;								/* button 3d border */
	in_wave->fGUIStyle.fScroll.fKnobBorder = 1;									/* knob 3d border */
	in_wave->fGUIStyle.fScroll.fScrollSeparatorColor = SLIM_COLOR_BLACK;			/* color of separator. */
	in_wave->fGUIStyle.fScroll.fScrollShaftColor = SLIM_COLOR_GRAY;				/* color of shaft (non-highlight) when there is knob. */
	in_wave->fGUIStyle.fScroll.fScrollHighlightShaftColor = SLIM_COLOR_DARKGRAY;	/* color of shaft (highlight) when there is knob. */
	in_wave->fGUIStyle.fScroll.fScrollNoKnobShaftColor = SLIM_COLOR_GRAY;		/* color of shaft when there is no knob. */
	in_wave->fGUIStyle.fScroll.fScrollKnobColor = SLIM_COLOR_LIGHTGRAY;			/* color of knob. */
	in_wave->fGUIStyle.fScroll.fScrollButtonColor = SLIM_COLOR_LIGHTGRAY;		/* color of direction arrow button. */
	in_wave->fGUIStyle.fScroll.fScrollArrowColor = SLIM_COLOR_BLACK;				/* color of arrow (non-dim) on direction arrow button. */
	in_wave->fGUIStyle.fScroll.fScrollDimArrowColor = SLIM_COLOR_GRAY;			/* color of arrow (dim) on direction arrow button. */
	in_wave->fGUIStyle.fScroll.fScrollCrossAreaColor = SLIM_COLOR_LIGHTGRAY;		/* color of cross area when there are vertical & horizontal scroll bar. */
	in_wave->fGUIStyle.fScroll.fScrollShowButton = slim_true;					/* show direction arrow button. */
	in_wave->fGUIStyle.fScroll.fScrollKnobMinSize = 7;							/* knob doesn't become less than this size. */
	in_wave->fGUIStyle.fScroll.fScrollAutoHideKnob = slim_false;					/* remove knob automatically when it becomes full knob. */
	in_wave->fGUIStyle.fScroll.fScrollBarAlignment = WAVE_SCROLLBARALIGN_RIGHTBOTTOM;
	in_wave->fGUIStyle.fScroll.fScrollRepeatInitialDelay = 500;
	in_wave->fGUIStyle.fScroll.fScrollRepeatDelay = 100;

	/* compo colors */
	in_wave->fGUIStyle.fCompoFocusColor = SLIM_COLOR_BLACK;
	in_wave->fGUIStyle.fCompoNonFocusColor = SLIM_COLOR_BLACK;
	in_wave->fGUIStyle.fFocusFrameThickness = 1;
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA_PEER
#ifdef  STB_PATCHES_183
	in_wave->fGUIStyle.fDesktopColor = SLIM_COLOR_TRANSPARENT;
#else
#ifdef WIN32
	in_wave->fGUIStyle.fDesktopColor = SLIM_COLOR_TRANSPARENT|0x00C1C1C1;
#else	
	in_wave->fGUIStyle.fDesktopColor = SLIM_COLOR_TRANSPARENT|0x00FFFFFF;
#endif /* WIN32 */
#endif /* STB_PATCHES_183 */
#else /* ASE_SLIM_CONFIG_SUPPORT_ALPHA_PEER */
	in_wave->fGUIStyle.fDesktopColor = SLIM_COLOR_LIGHTGRAY;
#endif /* ASE_SLIM_CONFIG_SUPPORT_ALPHA_PEER */
	in_wave->fGUIStyle.fKeyRepeatInitialDelay = 0;
	in_wave->fGUIStyle.fKeyRepeatDelay = 0;
}
