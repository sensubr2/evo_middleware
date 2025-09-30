/*
	eblversion.h
	Copyright(c) 2005-2012 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/


/****************************************************************
 *                                                              *
 *    ATTENTION!                                                *
 *    This file has been automatically generated!               *
 *    Only change it if you exactly know what you are doing.    *
 *    Changing this file happens at your own risk!              *
 *                                                              *
 ****************************************************************/


#ifndef _EBLVERSION_H_
#define _EBLVERSION_H_

#ifdef __cplusplus
extern "C" 
{
#endif /*__cplusplus*/


#ifdef STB_PATCHES_113
/* Release version of Netfront EBL  - DON'T CHANGE IT MANUALLY !!! */
/* This is updated by an automated script netfront_libver.pl before compilation */
#define NETFRONT_EBL_RELEASE_VERSION	SLIM_T("05.01.05")
#define NETFRONT_EBL_RELEASE_DATE	SLIM_T("06/07/2012")
#define NETFRONT_EBL_RELEASE_SVNREV	SLIM_T("21296:21298M")
#endif /* STB_PATCHES_113 */


#ifdef STB_PATCHES_113
/*!
 *	\brief <h2>Returns the version number of the current Netfront release.</h2>
 *	\return a constant string containing the Netfront version release number and its type (debug/release)
 *			e.g. Access Netfront EBL STB Release Version xx.xx.xx RELEASE compile xx.xx.xxxx
 */
slim_char* EBL_Netfront_Ver(void);
#endif /*STB_PATCHES_113*/


#ifdef __cplusplus
}
#endif /*__cplusplus*/
#endif /*_EBLVERSION_H_*/
