/****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  Flash Filing System (FFS)
*  File Name           :  ffsutil.c
*  Author              :
*  Originated          :  25/01/2012
*
*  Description         :  FFS Support.
*                      :
*
*****************************************************************************/

/* Please do not include api_ffs.h file as the flag values are picked from fcntl.h based on the values
   from the api_ffs.h file   */

#ifdef  JFFS_USED

/*lint -e19 -e10*/

#include "fcntl.h"

/*lint +e19 +e10*/


extern int ConvertOpenFlags(int open_mode);

/****************************************************************************
 *  Function Name       : ConvertOpenFlags
 *  Description         : Convert Open flags
 *  Arguments In        : open_mode
 *
 *  Modifies            : none
 *  Returns             : open_mode based on the fcntl.h
 *
 ******************************************************************************/
int ConvertOpenFlags(int open_mode)
{
    int opn_mode = open_mode;
    switch (open_mode)
    {
        case 0x0100:
            opn_mode = O_CREAT;
            break;
        case 0x00:
            opn_mode =  O_RDONLY;
            break;
        case  0x01:
            opn_mode = O_WRONLY;
            break;
        case 0x02:
            opn_mode =  O_RDWR;
            break;
        default:
            opn_mode  = open_mode;
    }
    return opn_mode;
}
#else

static const char dummy=0; /* ST20 compiler doesn't like empty files */

#endif /*JFFS_USED */
