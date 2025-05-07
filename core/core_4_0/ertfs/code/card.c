/*
* EBS - RTFS (Real Time File Manager)
*
* Copyright EBS Inc. 1996
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
*/
/* card service functions.. Independent of pcmcia or true ide
*
*
*/

#ifdef FAT_SUPPORT

#include "mwpcdisk.h"

extern int card_device_type[2];

#if (defined(INCLUDE_ERTFS))

BOOLEAN floppy_open(word driveno);
void floppy_down(int driveno);
BOOLEAN floppy_installed(int driveno);
#if (USE_RAMDISK)
word ramdisk_size(word);
BOOLEAN do_ramdisk_format(int driveno, int nblocks);
#endif

#else

#undef USE_TRUE_IDE
#define USE_TRUE_IDE 0
#undef USE_FLOPPY
#define USE_FLOPPY 0
#undef USE_RAMDISK
#define USE_RAMDISK 0
#undef USE_ROMDISK
#define USE_ROMDISK 0
#endif


void card_controller_init(void)         /* __fn__*/
{
#if (USE_ROMDISK || USE_RAMDISK)
int i;
#endif
#if (USE_PCMCIA_ATA || USE_PCMCIA_SRAM || INCLUDE_PCMCIA)
        pcmctrl_init();
#endif
#if (USE_TRUE_IDE)
        trueide_init();
#endif
#if (USE_FLOPPY)
        floppy_open(0);
#endif
#if (USE_RAMDISK)
    for (i = 0; i < N_RAMDISK_UNITS; i++)
    {
        ramdisk_open(i);
        do_ramdisk_format(FIRST_RAMDISK_UNIT+i, ramdisk_size(FIRST_RAMDISK_UNIT+i));
    }
#endif
#if (USE_ROMDISK)
    for (i = 0; i < N_ROMDISK_UNITS; i++)
        romdisk_open(i);
#endif
}

#if (defined(INCLUDE_ERTFS))
void card_down(int driveno)             /*__fn__*/
{
#if (USE_PCMCIA_ATA)
   if (drno_to_devtype(driveno) == DEV_PCMCIA_ATA)
        pcmctrl_card_down(drno_to_socket(driveno));
#endif
#if (USE_PCMCIA_SRAM)
   if (drno_to_devtype(driveno) == DEV_PCMCIA_SRAM)
        pcmctrl_card_down(drno_to_socket(driveno));
#endif
#if (USE_TRUE_IDE)
   if (drno_to_devtype(driveno) == DEV_TRUE_IDE_ATA)
        trueide_card_down(drno_to_socket(driveno));
#endif
#if (USE_FLOPPY)
   if (drno_to_devtype(driveno) == DEV_FLOPPY)
        floppy_down(drno_to_socket(driveno));
#endif
#if (USE_RAMDISK || USE_ROMDISK)
    return;
#endif
}
#endif

#if (defined(INCLUDE_ERTFS))
BOOLEAN card_installed(int driveno)     /*__fn__*/
{
#if (USE_PCMCIA_ATA)
   if (drno_to_devtype(driveno) == DEV_PCMCIA_ATA)
    return(pcmctrl_card_installed(drno_to_socket(driveno)));
#endif
#if (USE_PCMCIA_SRAM)
   if (drno_to_devtype(driveno) == DEV_PCMCIA_SRAM)
    return(pcmctrl_card_installed(drno_to_socket(driveno)));
#endif
#if (USE_TRUE_IDE)
    /* Check if a card is installed and powered up */
   if (drno_to_devtype(driveno) == DEV_TRUE_IDE_ATA)
    return (trueide_card_installed(drno_to_socket(driveno)));
#endif
#if (USE_FLOPPY)
   if (drno_to_devtype(driveno) == DEV_FLOPPY)
        return(floppy_installed(drno_to_socket(driveno)));
#endif
#if (USE_RAMDISK || USE_ROMDISK)
    return(TRUE);   /* Fixed */
#endif
    return(TRUE);   /* Fixed */
}
#endif

BOOLEAN pcmcia_card_is_linksys(int socket,  int irq, int iobase);

#if (INCLUDE_NE2000)

BOOLEAN card_is_ne2000(int socket, int irq, int iobase) /*__fn__*/
{
#if (INCLUDE_PCMCIA)
    /* Make sure the pcmcia controller is alive */
    if (!pcmctrl_init())
        return(FALSE);
    if (card_device_type[socket] == PCMCIA_LINKSYS_DEVICE)
        return(TRUE);
    if (card_device_type[socket] != PCMCIA_NO_DEVICE)
        return(FALSE);
    if (pcmctrl_card_installed(socket) && pcmcia_card_is_linksys(socket, irq, iobase))
    {
        card_device_type[socket] = PCMCIA_LINKSYS_DEVICE;
        return(TRUE);
    }
    else
#endif
        return(FALSE);
}
#endif

#if (INCLUDE_SMC91C9X)

BOOLEAN pcmcia_card_is_smc(int socket, int irq, int iobase, PFBYTE phys_addr);

BOOLEAN card_is_smc(int socket, int irq, int iobase, PFBYTE phys_addr) /*__fn__*/
{
#if (INCLUDE_PCMCIA)
    /* Make sure the pcmcia controller is alive */
    if (!pcmctrl_init())
        return(FALSE);
    if (card_device_type[socket] == PCMCIA_SMC_DEVICE)
        return(TRUE);
    if (card_device_type[socket] != PCMCIA_NO_DEVICE)
        return(FALSE);
    if (pcmctrl_card_installed(socket) && pcmcia_card_is_smc(socket, irq, iobase, phys_addr))
    {
        card_device_type[socket] = PCMCIA_SMC_DEVICE;
        return(TRUE);
    }
    else
#endif
        return(FALSE);
}
#endif
#if (INCLUDE_3C589)
BOOLEAN card_is_3com(int socket, int irq, int iobase, byte *phys_addr) /*__fn__*/
{
#if (INCLUDE_PCMCIA)
    /* Make sure the pcmcia controller is alive */
    if (!pcmctrl_init())
        return(FALSE);
    if (card_device_type[socket] == PCMCIA_3C589_DEVICE)
        return(TRUE);
    if (card_device_type[socket] != PCMCIA_NO_DEVICE)
        return(FALSE);
    if (pcmctrl_card_installed(socket) && pcmcia_card_is_3com(socket, irq, iobase, phys_addr))
    {
        card_device_type[socket] = PCMCIA_3C589_DEVICE;
        return(TRUE);
    }
    else
#endif
        return(FALSE);
}
#endif

#if (defined(INCLUDE_ERTFS))
int drno_to_controller_no(int driveno);

BOOLEAN card_is_ata(int driveno)            /*__fn__*/
{
#if (USE_PCMCIA_ATA)
   if (drno_to_devtype(driveno) == DEV_PCMCIA_ATA)
#if (0)
// BUG Fix 5-1-99
        return (pcmcia_card_is_ata(drno_to_socket(driveno),
                            drno_to_controller_no(drno_to_socket(driveno))));
#else
        return (pcmcia_card_is_ata(drno_to_socket(driveno),
                            drno_to_controller_no(drno_to_devlun(driveno))));
#endif

#endif
#if (USE_TRUE_IDE)
   if (drno_to_devtype(driveno) == DEV_TRUE_IDE_ATA)
        return (trueide_card_is_ata(drno_to_socket(driveno)));
#endif
    return(TRUE);   /* Fixed */
}

#if (USE_PCMCIA_SRAM)

BOOLEAN card_is_sram(int driveno)           /*__fn__*/
{
   if (drno_to_devtype(driveno) == DEV_PCMCIA_SRAM)
        return (pcmcia_card_is_sram(drno_to_socket(driveno)))                                       ;
   else
    return(FALSE);  /* Fixed */
}
#endif
#endif

#else
static unsigned char dummy = 0;
#endif /*FAT_SUPPORT*/
