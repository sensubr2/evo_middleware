/*****************************************************************************
*  Copyright (c) 1997-2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Browser Configuration Header File
*  File Name           :  brow_cfg.h
*  Author              :  Steve Taylor
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.78  $$Author:   amits  $$Date:   Nov 20 2006 20:22:24  $
*
******************************************************************************/

#ifndef _BROWSER_CFG_H
#define _BROWSER_CFG_H

/* Change these defines to include/exclude functionality in the browser */

/* Support Video On Demand Engine */

#define JSVOD_SUPPORTED

/* Support Binary DOM */

#ifdef FEATURE_BDOM
#define JSDOM_SUPPORTED
#endif

/* Enable JavaScript Modem Class Support */
#ifdef RETURN_PATH_SUPPORTED
#define JSMODEM_SUPPORTED
#endif /* RETURN_PATH_SUPPORTED */

/* Enable JavaScript Sound Class Support */

#define JS_SOUNDCLIP_SUPPORTED

/**** Still plane and video plane support ****/
#ifndef EXCLUDE_STILLPLANE
#define STILLPLANE_SUPPORTED
#endif
#ifndef EXCLUDE_VIDEOPLANE
#define VIDEOPLANE_SUPPORTED
#endif

/**** HTML Forms support ****/
#define FORMS_INCLUDED

/**** GIF Decode ****/
#undef GIF_SUPPORTED

/**** PNG Decode ****/
#define PNG_SUPPORTED

/**** Bitstream Font Fusion Font support ****/
#define FFS_SUPPORTED

/**** Predefined URLs ****/
#define DEFAULT_HOME_PAGE   "file:/index.htm"

/**** Default page margins ****/
#define DEFAULT_TOP_MARGIN      (32)
#define DEFAULT_BOTTOM_MARGIN   (28)
#define DEFAULT_LEFT_MARGIN     (48)
#define DEFAULT_RIGHT_MARGIN    (48)

/* The following definition is taken from w:\core_2_5\scrnman\code\sm_priv.h to allow us
   to compensate for the offset when calculating still plane positions */
 /* any drivers other than issue two require an offset of 2
 */
#ifdef HDI2
#define API_Y_OFFSET 0
#else
#define API_Y_OFFSET 2
#endif

/**** OSD area move steps ****/
#define OSD_MOVE_STEPS       (10)

/******* allow translucency ******/
#define TRANSLUCENT_COLOURS_SUPPORTED

/******* Microsoft MARQUEE tag supported ********/
#define MARQUEE_SUPPORTED

/******* Netscape SPACER tag supported **********/
#define SPACER_SUPPORTED

#if defined(_WINDOWS)
#define REPORT_WARNINGS
#endif

/******* Support background PNG/GIF images - IFrames are supported by default *****/
/* NB: This doesn't currently work correctly... */
#undef BGIMAGES_SUPPORTED

/******* Support for Cookies (RAM only at the moment) ***/
#define COOKIES_SUPPORTED

/******* Support cascading style sheets *********/
#define CSS_SUPPORTED

/******* Support CSS contextual styles **********/
#ifdef CSS_SUPPORTED
#define CONTEXTUAL_STYLES_SUPPORTED
#endif /* CSS_SUPPORTED */

/******* Support input video window *****************/
/* This allows selection of a section of the video window to be the "input" and
   scale this up to full screen */
#define INPUT_VIDEO_WINDOW_SUPPORTED

/******* Support ATVEF Triggers *******/
/* CQ16386 Remove ATVEF trigger support */
#undef ATVEF_TRIGGERS_SUPPORTED

/******* Support SCALE form elements *******/
#undef SCALE_FORM_ELEMENTS_SUPPORTED

/******* Internal support for Alert boxes - use Windows MessageBox in WIN32 otherwise (not supported in STB) ******/
#define ALERT_BOX_SUPPORTED
#define ALERT_BOX_TIME_SECS			(5)

/* defined in core_3_0/code/rtc.c - should be constant for all STB variants and Windows */
#define NUMBER_OF_OS_TICKS_PER_SECOND (100)

#ifdef FEATURE_IVG
/* iVideoGuard JavaScript support */
#define JSIVG_SUPPORTED

/* Support for JS iVG CA Status */
#define JSIVGCS_SUPPORTED

/* Support for JS iVG Purchase Option */
#define JSIVGPO_SUPPORTED

/* Support for JS iVG ControlledData */
#define JSIVGCD_SUPPORTED
#endif /* FEATURE_IVG */




#endif /* _BROWSER_CFG_H */
