/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  GET
*  Task/Module Name    :  CORE System
*  File Name           :  diagerror.h
*  Author              :  Susant Rathod
*  Originated          :  06/11/08
*
*  Description         :  Diagnostic Error Code Interfaces Implementation for CORE.
*
******************************************************************************/

#ifndef DIAGERROR_H
#define DIAGERROR_H

STATUS StoreDiagErrorInfo(DIAG_ERROR_TYPE error_type,
                          DIAG_ERROR_INFO * error_info,
                          UBYTE size);

#endif /* DIAGERROR_H */

