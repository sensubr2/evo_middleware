/****************************************************************************/ 
 /*                   CONEXANT PROPRIETARY AND CONFIDENTIAL                  */
 /*                       SOFTWARE FILE/MODULE HEADER                        */
 /*                      Conexant Systems Inc. (c) 2004                      */
 /*                         All Rights Reserved                              */
 /****************************************************************************/
 /*
  * Filename: WARNFIX.H
  *
  * Description:        Public header file containing various items to
  *                     fix up otherwise bothersome warnings from the
  *                     compiler. It is preferable to have this in a
  *                     separate header to avoid making changes to
  *                     'delivered' source code, such as pSOS header files
  *                     or OpenTV delivered files which generate benign
  *                     warnings.
  *
  * Author:             Steve Glennon
  *
  ****************************************************************************/
 /* $Id: warnfix.h,v 1.1, 2004-10-14 16:21:32Z, Lucy Allevato$
  ****************************************************************************/ 

#ifndef _WARNFIX_H_
#define _WARNFIX_H_

#ifndef __GNUC__
#define __GNUC__ 0
#endif

/* to fix undefined __CADUL__ in stddef.h */
#ifndef __CADUL__
#define __CADUL__ 0
#endif


#endif


/****************************************************************************
 * Modifications:
 * $Log: 
 *  2    mpeg      1.1         10/14/2004 11:21:32 AM Lucy Allevato   CR(s) 
 *        11053 : Deleted legacy code
 *  1    mpeg      1.0         3/29/2004 8:48:11 PM   Joe Kroesche    CR(s) 
 *        8697 : header used to fix compiler warnings for various toolsets
 * $
 *
 ****************************************************************************/ 

