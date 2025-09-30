/*****************************************************************************
*  Copyright (c) 1997-2001  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        	 :  HTML_Engine
*  Task/Module Name     :
*  File Name           	 :  jsappstrtconfig.h
*  Author              		 :  Vinay M
*
******************************************************************************/

/* NOTE: The below enums have to be in sync with the engineType and content type defined in
Appmgr.h */
enum JSAppStrtConfigEngineType
{
    LEGACY_ENGINE     			=	1,
    ADVANCED_ENGINE     			=	2,
 };

enum JSAppStrtConfigApplicationType
{
    APPLICATION_TYPE_UNKNOWN      	=	0,
    APPLICATION_TYPE_HTML      	=	1,
    APPLICATION_TYPE_JAVA     	=	8
 };

typedef struct _JSAPPSTRTCONFIG_PRIVATE
{
	UBYTE*	url;
	UBYTE*	appName;
	jsint		engineType;
	jsint		applicationType;
}JSAPPSTRTCONFIG_PRIVATE;


