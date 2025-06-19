/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MHC_ACM
*  Task/Module Name    :  ACM version
*  File Name           :  acmver.c
*  Author              :  brijum
*  Originated          :
*
*  Description         :  ACM version info
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:          $$Author:              $$Date:                         $
*
******************************************************************************/



#include "type.h"


#ifdef FEATURE_APPSTORE

#include "version.h"

#define MHC_ACM_BUILD_RCSID(version, target, buildtype) \
 	 "@@MHC_ACM@ObjectVer@"version"@"target"@"buildtype"@"MHC_ACM_VERSION_DATE" "MHC_ACM_VERSION_TIME"@"

static const char MhcAcmRcsId[] =
  	MHC_ACM_BUILD_RCSID(MHC_ACM_VERSION_STRING, MHC_ACM_BUILD_TARGET, MHC_ACM_BUILD_TYPE);

char *MhcAcm_GetVersion(void);
char *GetMhcAcmRcsId(void);


 /*******************************************************************************
 *
 *  Function Name 	: MhcAcm_GetVersion
 *  Description   	: Returns the ACM version.
 *
 *  Parameters    	: None
 *
 *  Returns      	: Version string.
 *
 ******************************************************************************/
 char *MhcAcm_GetVersion(void)
 {
 	return(MHC_ACM_VERSION_STRING " " MHC_ACM_VERSION_DATE);
 }

/*******************************************************************************
*
*  Function Name 	: GetMhcAcmRcsId
*  Description   	: Returns the RCSID for ACM.
*
*  Parameters     	: None
*
*  Returns       	: Charter pointer pointing to the RCSID string.
*
******************************************************************************/
char *GetMhcAcmRcsId(void)
{
	return((char *)MhcAcmRcsId);
}

#endif /*FEATURE_APPSTORE*/

