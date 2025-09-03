/*****************************************************************************
 *  Copyright (c) 2005  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  SHIM
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name           :  shim_digitaloutlet.h
 *  Author              :  
 *  Originated          :  17/11/2008
 *
 *  Description         :  Header file for Digital Outlets definitions, macros and prototypes
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   sitaramm  $$Date:  Nov 17 2008 11:00:00  $
 *
 ******************************************************************************/


#ifndef SHIM_DIGITAL_OUTLET_H
#define SHIM_DIGITAL_OUTLET_H

/* Digital Outlet Function Prototypes */
/* Refer corresponding definitions for more details about the API like description, input parameters and other  */

HDI_STATUS SHIM_DIGITAL_OUTLET_Open( char *devName,
		int *pFd
		);

HDI_STATUS SHIM_DIGITAL_OUTLET_Close(int *pFd);

#endif /*SHIM_DIGITAL_OUTLET_H */


