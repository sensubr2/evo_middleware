/*****************************************************************************
*  Copyright (c) 1995-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : iEngine
*  Task/Module Name    : iEngine configuration
*  File Name           : ieng_cfg.h
*  Author              : Will Gibson
*  Originated          : Will Gibson
*
*  Description         : Definitions for configuring the iEngine
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   kavithap  $$Date:   Dec 26 2005 14:37:56  $
*
******************************************************************************/ 

#ifndef _IENG_CFG_H
#define _IENG_CFG_H

/* Output warnings */
#if defined(_WINDOWS) || (defined(_ICC) && defined(_DEBUG))
#define REPORT_WARNINGS
#endif

#ifdef FEATURE_BDOM
#define BDOM_SUPPORTED
#endif

#define VOD_STUBBED

#define ALLOW_CASE_SENSITIVE_PATHNAMES

/* Add support for IVG */
#define IVIDEOGUARD_SUPPORTED

#ifdef CUSTOM_XMLPARSER_RELAX_LEVEL
#define XMLPARSER_RELAX_LEVEL (CUSTOM_XMLPARSER_RELAX_LEVEL)
#else
#define XMLPARSER_RELAX_LEVEL (1)
#endif

#endif /* _IENG_CFG_H */
