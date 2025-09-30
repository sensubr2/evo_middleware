/*
	eblapimapping.h
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/*!
*	\file eblapimapping.h
*	\brief EBLAPIMapping.h 
*/

#ifndef _EBL_H_
#define _EBL_H_

#ifdef EBL_USE_OLD_API

/* Macros */

#define EBL_C_API_VERSION					EBL_API_VERSION

#define EBL_E_MSG_OK						EZB_E_FRONT_MSG_OK
#define EBL_E_MSG_DEFAULT					EZB_E_FRONT_MSG_DEFAULT
#define EBL_E_MSG_WAIT						EZB_E_FRONT_MSG_WAIT
#define EBL_E_MSG_DEFAULT_WAIT				EZB_E_FRONT_MSG_DEFAULT_WAIT

#define EBL_E_BUTTON_NEXT_ENABLED			EZB_BF_BUTTON_NEXT_ENABLED
#define EBL_E_BUTTON_PREF_ENABLED			EZB_BF_BUTTON_PREV_ENABLED
#define EBL_E_BUTTON_RELOAD_ENALBED			EZB_BF_BUTTON_RELOAD_ENABLED
#define EBL_E_BUTTON_STOP_ENABLED			EZB_BF_BUTTON_STOP_ENABLED

/* Naming Convention */

#define EZ									EBL
#define EZB									EBL
#define EZFront								EBL
#define EZBFront							EBL

#endif
#endif