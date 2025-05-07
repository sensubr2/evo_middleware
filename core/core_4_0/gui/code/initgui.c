/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Phase One API
*  Task/Module Name    :    GUI
*  File Name           :
*  Author              :    Peter Rogers
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.7  $$Author:   TAYLORST  $$Date:   Jul 17 2000 14:28:54  $
*
******************************************************************************/

/* This module is used for any centrally located functions */
#include "type.h"
#include "apitype.h"
#include "apigui.h"

#include "coregui.h"
#include "ucos.h"

#include "guicfg.h"
#include "guipool.h"
#include "osdobj.h"
#include "gui.h"
#include "ffsif.h"

POOL *osdobj_pool;

static ULONG osdobj_pool_mem[(OSDOBJ_POOL_BLOCK_SIZE*OSDOBJ_POOL_NUM_BLOCKS) / 4];
	/* !!!CAUTION : OSDOBJ_POOL_BLOCK_SIZE should be word aligned for 32 bit processors. */

static OS_EVENT *line_buf_sem;

/* Local Functions */
/* InitGui                                                                                      */
/* Called by the startup code to initialise the gui code                                        */
/* Prototype                                                                                    */
/* void InitGui(void);                                                                          */
/* Parameters                                                                                   */
/* · none                                                                                       */
/* Return                                                                                       */
/* · OK                                                                                         */
/* . error code if fails                                                                        */

STATUS InitGUI(void)
{

    /* create pool for use of objects, store in global POOL */
    if(CreatePool(osdobj_pool_mem, OSDOBJ_POOL_BLOCK_SIZE, OSDOBJ_POOL_NUM_BLOCKS, &osdobj_pool))
    {
        return(1);
    }

    line_buf_sem = OSSemCreate(1);     /* available */

#ifdef FONTFUSION_USED
    /* Initialise FontFusion font engine environment */
    InitialiseFontFusion();
#endif /* FONTFUSION_USED */

    return(OK);
}

void AccessLineBuf(void)
{
    UBYTE err;
    OSSemPend(line_buf_sem, 0, &err);
}

void ReleaseLineBuf(void)
{
    OSSemPost(line_buf_sem);
}


