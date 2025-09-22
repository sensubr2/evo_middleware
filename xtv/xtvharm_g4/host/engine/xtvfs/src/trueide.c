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

#include <pcdisk.h>

extern KS_CONSTANT word ata_io_addresses[2];
//extern KS_CONSTANT int  ata_interrupts[2];
extern int card_device_type[2];

int trueide_init(void)
{
int i;
    for (i = 0; i < 2; i++)
        trueide_card_down(i);
    return(TRUE);
}

void trueide_card_down(int socket)                      /*__fn__*/
{
    card_device_type[socket] = PCMCIA_NO_DEVICE;
}





