/*****************************************************************************
*  Copyright 2019 Synamedia, All rights reserved
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Synamedia without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : CORE
*  Task/Module Name    : OFS
*  File Name           : ofslinuxfsutil.h
*  Author              : Basavantakumar
*  Originated          :
*
*  Description         : Utilitiy file for handliong linux file system operations.
*
******************************************************************************/

/****************************************************************************
 *  Function Name       : OFSConvertOFSModeToLinuxfsMode
 *  Description         : Convert ofs mode to linux flag and mode required by linux file 
 *                        operation functions
 *  Arguments In        : app_mode
 *
 *  Argument Out        : flag based on the fcntl.h
 *                        mode based on the fcntl.h
 *  Modifies            : none
 *  Returns             : status
 *
 ******************************************************************************/

STATUS OFSConvertOFSModeToLinuxfsMode(UBYTE *app_mode, ULONG *flag, ULONG *mode);

