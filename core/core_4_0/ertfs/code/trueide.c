/*
* EBS - RTFS (Real Time File Manager)
*
* Copyright EBS inc, 1996
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
*/
/* True IDE driver routines. These routines replace the equivalent routines
*  in pcmctrl.c and pcmcia.c when using true IDE instead of PC cards
*
*
*/

#ifdef FAT_SUPPORT

#include <mwpcdisk.h>

#if (USE_TRUE_IDE)

extern KS_CONSTANT word ata_io_addresses[2];
extern KS_CONSTANT int  ata_interrupts[2];
extern BOOLEAN  card_is_powered[2];
extern int card_device_type[2];


BOOLEAN trueide_card_is_ata(int socket)                                 /*__fn__*/
{
    ARGSUSED_INT(socket);
    return(TRUE);
}


BOOLEAN trueide_init(void)
{
int i;
    for (i = 0; i < 2; i++)
        trueide_card_down(i);
    return(TRUE);
}

BOOLEAN trueide_card_installed(int socket)          /*__fn__*/
{
    ARGSUSED_INT(socket);
    return(TRUE);
}

void trueide_card_down(int socket)                      /*__fn__*/
{
    card_is_powered[socket] = FALSE;
    card_device_type[socket] = PCMCIA_NO_DEVICE;
}


#endif

#else
static unsigned char dummy = 0;
#endif /*FAT_SUPPORT*/
