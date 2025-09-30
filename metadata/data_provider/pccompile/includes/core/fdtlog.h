
/*****************************************************************************
*  Copyright (c) 2004  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    NDS Core
*  Task/Module Name    :    Debug
*  File Name           :    fdtlog.h
*  Author              :    Harish Agrawal
*  Creation Date       :    10-July2010
*
*  Description         :    Header file for USB Log
*
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*
******************************************************************************/

#ifndef _FDTLOG_H_
#define _FDTLOG_H_

#define T_DBG(X) LOG_DBG_1(X)
#define LOG_DBG_1(X) LOG_DBG_2 X
#define LOG_DBG_2(X) LogDataToRAM  X
extern void LogDataToRAM(unsigned long  int filter, unsigned long  int parameter_def, const unsigned long  int key_identifier,  ... );
#endif /* _FDTLOG_H_ */

