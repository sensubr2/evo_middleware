/*
* EBS - RTFS (Real Time File Manager)
*
* Copyright EBS inc, 1996
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
*/
/* pd67xx.c chip driver for the cirrus logic 6710, 6720 and intel 82365
*  compatible pcmcia bus controllers
*
*
*/

#ifdef FAT_SUPPORT

#include "mwpcdisk.h"

#if (USE_PCMCIA_ATA || USE_PCMCIA_SRAM || INCLUDE_PCMCIA)

#if (defined(ERTFS_SA))
void hook_pcmcia_interrupt(int irq);
#else
#if (defined(__BORLANDC__) || defined(_MSC_VER) || defined(__WATCOMC__))
#if (!defined(RTKBCP3) && !defined(RTPXBCP3) && !defined(RTKWCP3) && !defined(RTPXWCP3))
#include <dos.h>
#include <conio.h>
#endif
#endif

#endif

#if (USE_PCMCIA_ATA)
extern KS_CONSTANT word ata_io_addresses[2];
extern KS_CONSTANT int  ata_interrupts[2];
#endif

extern BOOLEAN pcmctrl_initted;

#if (NORTELPPC)
BOOLEAN base_offset_enabled = FALSE;
#endif



/* This structure is used to pass mapping information between subroutines. */
typedef struct pcmcia_map {
    byte address_low;
    byte address_high;
    byte offset_low;
    byte offset_high;
} PCMCIA_MAP;

/* bits for controlling the IO window characteristics. OR'ed together  */
/* when calling pcmcia_map_io() */
#define IO_CTL_AUTO     0x02
#define IO_CTL_8BIT     0x00
#define IO_CTL_16BIT    0x01
#define IO_CTL_TR0      0x00
#define IO_CTL_TR1      0x40

/* bits for controlling the management interrupt OR'ed together  */
/* when calling card_set_mgmt_int() */
#define MGMT_BDEAD      0x01        /* Battery dead */
#define MGMT_BWARN      0x02        /* Battery low warning */
#define MGMT_RCHANGE    0x04        /* Change in ready line */
#define MGMT_CCHANGE    0x08        /* Card removed or inserted */



/* Types particular to this implementation */
/* Pointer to pcmcia memory. change in protected mode. */
typedef unsigned char KS_FAR *PPCMCIAMEM;
/* See bss.c */
extern BOOLEAN card_is_powered[2];
extern int card_device_type[2];

/* See const.c */
/* Tables of offsets to PD67XX registers */
extern KS_CONSTANT byte mem_start_address_low[5];
extern KS_CONSTANT byte mem_start_address_high[5];
extern KS_CONSTANT byte mem_end_address_low[5];
extern KS_CONSTANT byte mem_end_address_high[5];
extern KS_CONSTANT byte mem_offset_low[5];
extern KS_CONSTANT byte mem_offset_high[5];

extern KS_CONSTANT byte mem_page[5];
extern KS_CONSTANT byte io_start_address_low[2];
extern KS_CONSTANT byte io_start_address_high[2];
extern KS_CONSTANT byte io_end_address_low[2];
extern KS_CONSTANT byte io_end_address_high[2];
extern KS_CONSTANT byte io_offset_low[2];
extern KS_CONSTANT byte io_offset_high[2];

extern KS_CONSTANT dword isa_cis_address[2];
extern KS_CONSTANT PFBYTE isa_cis_address_pointer[2];
extern KS_CONSTANT dword isa_8bit_address[2];
extern KS_CONSTANT PFBYTE isa_8bit_address_pointer[2];
extern KS_CONSTANT dword isa_16bit_address[2];
extern KS_CONSTANT PFBYTE isa_16bit_address_pointer[2];


/* Table mapping logical socket number to chip/socket. */
/* There should be one pair per logical socket number */
extern KS_CONSTANT byte chip_mask[2];
extern KS_CONSTANT byte socket_mask[2];

#define write_index_register(X) OUTBYTE(ADDR_INDEX,X)
#define read_data_register()    INBYTE(ADDR_DATA)
#define write_data_register(X)  OUTBYTE(ADDR_DATA,X)


static void pd67xx_nand(int socket, int index, byte value);
static void pd67xx_or(int socket, int index, byte value);
static byte pd67xx_read(int socket, int index);
static void pd67xx_write(int socket, int index, byte value);
static void pd67xx_index(int socket, int index);
static void pd67xx_unmap_io(int socket , int window);
static void pd67xx_map_io(int socket , int window, int size, word isa_address, byte w_cntrl);
static void pd67xx_calc_io(struct pcmcia_map *pmap, word isa_address, word pcmcia_address);
static void pd67xx_unmap_memory(int socket, int window);
PFBYTE  pd67xx_map_cis(int socket , dword offset);
static void pd67xx_calc_memory(struct pcmcia_map *pmap, dword isa_address, dword pcmcia_address);
static void pcmctrl_card_power_down(int socket);
void pcmctrl_device_power_up(int socket);
static void pcmctrl_enable_io_mode(int socket);
#if (USE_IDE_MEMMODE)
static void pd67xx_map_common(int socket, int window, KS_CONSTANT dword address, dword offset, int data_size);
#endif


#if (NORTELPPC)
int cis_base_offset = 0x0;          /* Offset to the CIS for ATA cards.. We'll
                                   fix this later */

void enable_base_offset();
void disable_base_offset();

int nortel_configInit(void);
void nortel_power_up(int sockNum);
void nortel_install_interrupts(void);
PFBYTE nortel_register_address(int socket, int index);
byte nortel_attribute_mem_page(int socket);
PFBYTE nortel_attribute_mem_address(int socket);
#endif

/* Macro used to manipulte the second argument to calc io.
   Calc io's second argument is the pcmcia address that corresponds to
   the host IO address. In cases where the pcmcia address is the same as the
   host IO address this value should be the same as the hosts start of window.
   For example: A window at 0x170 yields
   offset = 0x170-0x170 = 0 so a host access to 0x170 yields
   0x170 + 0 = 0x170.
   In cases where the pcmcia address is not the same this should pass a value
   such that host_address + (this_value - host_address) == desired pcmia addres
   In a case where there is a pure offset to pcmcia then this value should
   contain the 0.
   For example if Host 0x1000 =='s PCMCIA 0 then pass in 0.
   to yield an offset of 0x0 - 0x1000 == (-0x1000)
   so that for example host 0x1170 yields
   0x1170 + (-0x1000) == 0x170.
*/
#if (NORTELPPC)
#define ISA_IO_TO_PCMCIA_ADDRESS(X) 0
#else
#define ISA_IO_TO_PCMCIA_ADDRESS(X) X
#endif



#if (USE_PCMCIA_INTERRUPTS)

void  KS_FAR mgmt_isr(int arg)                          /*__fn__*/
{
int i;
byte card_status;


    for (i = 0; i < NSOCKET; i++)
    {
        card_status = pd67xx_read(i, 0x04);
        /* Write the status register to clear */
        pd67xx_write(i, 0x04, 0xff);
        if (card_status)
        {
            if (!pcmctrl_card_is_installed(i, FALSE))
            {
                pcmctrl_card_down(i);
            }
        }
    }
}

BOOLEAN pcmctrl_init(void)  /* __fn__ */
{
int i;
byte mask;

    if (pcmctrl_initted)
        return(TRUE);
#if (NORTELPPC)
    /* Configure the PCI-PCMCIA bridge */
    nortel_configInit();
#endif

    /* Make sure power is down on all sockets */
     ks_disable();
#if (NORTELPPC)
    /* Configure to clear management interrupt by writing to status register */
    for (i = 0; i < NSOCKET; i++)
        pd67xx_write(i, 0x1e, 0x1e);
#endif

    /* put the general control register in a known state */
    for (i = 0; i < NSOCKET; i++)
        pd67xx_write(i, 0x03, 0x40);

    for (i = 0; i < NSOCKET; i++)
        pcmctrl_card_down(i);
#if (NORTELPPC)
    nortel_install_interrupts();
#endif
#if (defined(ERTFS_SA))
    hook_pcmcia_interrupt(MGMT_INTERRUPT);
#else
    ks_hook_interrupt(MGMT_INTERRUPT, (PFVOID) 0, mgmt_isr, (RTIPINTFN_POINTER) 0, 0);
#endif
    /* write management interrupt configuration register
        interrupt 15, mask in card detect change */
    mask = (MGMT_INTERRUPT << 4);
    for (i = 0; i < NSOCKET; i++)
    {
        pd67xx_read(i, 0x04);           /* read the status register to clear */
        pd67xx_write(i, 0x05, (byte)(mask|8));
        pd67xx_read(i, 0x04);
    }
    ks_enable();
    pcmctrl_initted = TRUE;
    return(TRUE);
}
#else

BOOLEAN pcmctrl_init(void)
{
int i;

    if (pcmctrl_initted)
        return(TRUE);

    /* Make sure power is down on all sockets */

    /* put the general control regsiter in a known state */
    for (i = 0; i < NSOCKET; i++)
        pd67xx_write(i, 0x03, 0x40);

    for (i = 0; i < NSOCKET; i++)
        pcmctrl_card_down(i);
    /* write management interrupt configuration register
        interrupt 15, mask in card detect change */
    for (i = 0; i < NSOCKET; i++)
    {
    pd67xx_read(i, 0x04);           /* read the status register to clear */
    pd67xx_write(i, 0x05, 0);
    pd67xx_read(i, 0x04);
    }
    pcmctrl_initted = TRUE;
    return(TRUE);
}
#endif

void pcmctrl_close(void)        /* __fn__ */
{

}

static void pcmctrl_enable_interrupt(int socket, int irq, BOOLEAN on_off)
{
byte c;
#if (JMRTX3904)
/* For the JMR eval board the ISA interrupt is IRQ5 so hardwire it here to
   that value */
    irq = 5;
#endif
    /* Modify the interrupt and general control. */
    c = pd67xx_read(socket, 0x03);
    c &= 0xf0;          /* 0 card interrupt fields */
    if (on_off)
        c |= (byte) irq;
    pd67xx_write(socket, 0x03, c);
}

#if (INCLUDE_PCMCIA)

void pcmctrl_map_3com(int socket, int irq, int iobase)  /* __fn__ */
{
    pcmctrl_enable_io_mode(socket);
    /* Set up io windows */
    /* chip 0, Socket 0, window 0, size 16, isa_add = iobase pcmcia addr = iobase */
    /* Allow bus lines (CS16) to determine transfer size */
    pd67xx_map_io(socket, IO_WINDOW_0, 16, (word)iobase,
                  (word)(IO_CTL_AUTO|IO_CTL_16BIT|IO_CTL_TR1));
    pcmctrl_enable_interrupt(socket, irq, TRUE);

}



void pcmctrl_map_linksys_regs(int socket, int irq, int iobase)  /*__fn__*/
{
    /* enable IO mode. */
    pcmctrl_enable_io_mode(socket);

    /* Set up io windows */
    /* chip 0, Socket 0, window 0, size 16, isa_add = 0x170 pcmcia addr = 0x170 */
    /* Allow bus lines (CS16) to determine transfer size */
#if (NORTELPPC)
    pd67xx_map_io(socket, IO_WINDOW_0, 0x800, (word)iobase, (byte)(IO_CTL_AUTO|IO_CTL_16BIT|IO_CTL_TR1));
#else
    pd67xx_map_io(socket, IO_WINDOW_0, 32, (word)iobase, (byte)(IO_CTL_AUTO|IO_CTL_16BIT|IO_CTL_TR1));
#endif
    /* Turn on interrupts */
    pcmctrl_enable_interrupt(socket, irq, TRUE);
    /* Apply Vpp power (does nothing since we use auto Vpp) */
    pcmctrl_device_power_up(socket);

}
#endif

#if (USE_PCMCIA_ATA)

void pcmctrl_map_ata_regs(int socket, int ata_iface_no) /*__fn__*/
{
#if (USE_IDE_MEMMODE)
    /* In memory mode map in the 8bit and 16 bit windows */
/*  pd67xx_map_common(socket, CIS_WINDOW, 16); */
    pd67xx_map_common(socket, _8BIT_WINDOW, isa_8bit_address[socket], 0, 8);
    pd67xx_map_common(socket, _16BIT_WINDOW, isa_16bit_address[socket], 0, 16);
#else
    /* enable IO mode. */
    pcmctrl_enable_io_mode(socket);

    /* Set up io windows */
    /* chip 0, Socket 0, window 0, size 16, isa_add = 0x170 pcmcia addr = 0x170 */
    /* Allow bus lines (CS16) to determine transfer size */
#if (NORTELPPC)
    pd67xx_map_io(socket, IO_WINDOW_0, 0x800, ata_io_addresses[ata_iface_no],IO_CTL_AUTO);
#else
    pd67xx_map_io(socket, IO_WINDOW_0, 16, ata_io_addresses[ata_iface_no],IO_CTL_AUTO);
#endif
    /* chip 0, Socket 0, window 1, size 2. isa_add = 0x376 pcmcia addr = 0x376 */
    /* transfer size is always 8 bit */
#if (!USE_CONTIG_IO && !NORTELPPC)
    pd67xx_map_io(socket, IO_WINDOW_1, 2,
                  (word)(ata_io_addresses[ata_iface_no]+0x206), IO_CTL_8BIT);
#endif
#endif
    if (ata_interrupts[ata_iface_no] > 0)
        pcmctrl_enable_interrupt(socket, ata_interrupts[ata_iface_no], TRUE);

    /* Apply Vpp power (does nothing since we use auto Vpp) */
    pcmctrl_device_power_up(socket);

}
#endif

/*  pcmctrl_card_is_installed(int socket, BOOLEAN apply_power) - Check if a socket has a card installed */
/* */
/*  Check the pcmcia interface at logical socket 'socket' for the presence of  */
/*  a card. */
/* */
/*  Inputs: */
/*      Logical socket number */
/*  */
/*  Returns: */
/*      TRUE        - if a card is installed */
/*      FALSE           - if the socket is empty */

BOOLEAN pcmctrl_card_is_installed(int socket, BOOLEAN apply_power)          /*__fn__*/
{
byte c;

    /* Now read the interface status. Look for a card */
    c = pd67xx_read(socket, 1);
    if ( (c & 0x0c) == 0x0c)
    {
        if (apply_power && !card_is_powered[socket])
        {
            if (pcmctrl_card_power_up(socket))
                return(TRUE);
            else
            {
                pcmctrl_card_down(socket);
                return(FALSE);
            }

        }
        else
            return(TRUE);
    }
    return(FALSE);
}

/*  pcmctrl_card_installed(int socket) - Check if a socket has a card */
/*  and apply power installed */
/* */
/*  Check the pcmcia interface at logical socket 'socket' for the presence of  */
/*  a card. If found apply power and return TRUE. Otherwise return FALSE. */
/*  If the card is found and powered this routine must set the vriable */
/*  BOOLEAN card_is_powered[socket] to TRUE. */
/*  */
/* */
/*  Inputs: */
/*      Logical socket number */
/*  */
/*  Returns: */
/*      TRUE        - if a card is installed */
/*      FALSE           - if the socket is empty */

BOOLEAN pcmctrl_card_installed(int socket)          /*__fn__*/
{
    return(pcmctrl_card_is_installed(socket, TRUE));
}



/*  pcmctrl_power_up(int socket) - Enable power to a card. */
/* */
/*  This function clears the reset bit and enables power to a card. */
/*   */
/* Notes:  */
/*  1. The card is assumed to be in the slot (see card_is_installed(int socket)) */
/*  2. The power setting is 5.0 volts applied automatically when the card is */
/*  inserted. Other power options should be added as required. */
/*  Inputs: */
/*      Logical socket number */
/*  */
/*  Returns: */

BOOLEAN pcmctrl_card_power_up(int socket)                       /*__fn__*/
{
byte c;
word i;

    /* Set the *reset bit so the device comes up out of reset */
    c = pd67xx_read(socket, 0x03);
    c |= 0x40;
    pd67xx_write(socket, 0x03, c);
    /* Card not enabled no power  */
#if (!NORTELPPC)
    pd67xx_write(socket, 0x02, 0x0);
#endif
    /* Sleep 50 msecs */
    ks_sleep((word)(1+(50 + ks_msec_p_tick())/ks_msec_p_tick()));

#if (NORTELPPC)
{
byte c2;
  /* enable outputs */
  c2 = pd67xx_read(socket, 0x02);
  c2 |= 0x80;
  pd67xx_write(socket, 0x02, c2);
  nortel_power_up(socket);
}
#else
    /* Card enabled, autopower, vcc power   */
    pd67xx_write(socket, 0x02, 0xB0);
#endif

    /* Sleep 300 msecs */
    ks_sleep((word)((300 + ks_msec_p_tick())/ks_msec_p_tick()));

    /* Toggle reset */
    c &= ~0x40;
    pd67xx_write(socket, 0x03, c);

    /* Sleep 10 msecs */
    ks_sleep((word)(1+(10 + ks_msec_p_tick())/ks_msec_p_tick()));

    c |= 0x40;
    pd67xx_write(socket, 0x03, c);

    /* Sleep 20 msecs */
    ks_sleep((word)(1+(20 + ks_msec_p_tick())/ks_msec_p_tick()));

    /* Wait for pcmcia ready. wait up to 1 seconds. */
    for (i = 0; i < ks_ticks_p_sec(); i = (word)(i+2))
    {
        c = pd67xx_read(socket, 0x1);
        if (c & 0x20)
            break;
        ks_sleep(2);
    }
    if (!(c & 0x20))
        return(FALSE);
    card_device_type[socket] = PCMCIA_NO_DEVICE;
    card_is_powered[socket] = TRUE;
    return(TRUE);
}


void pcmctrl_device_power_up(int socket)                        /*__fn__*/
{

    /* Low Power Dynamic Mode. drive led on IRQ12. Tristat bit 7 on accesses to */
    /* 0x377/0x3f7 */
#if (!NORTELPPC)
/* 2-10-98 try removing     pd67xx_write(socket, 0x1E, 0x32); TBD */
#endif
}


static void pcmctrl_enable_io_mode(int socket)
{
byte c;
    c = pd67xx_read(socket, 0x03);
    c |= 0x60;                  /* IS io. *RESET is FALSE */
    pd67xx_write(socket, 0x03, c);
}


/*  pcmctrl_card_power_down(int socket) - Turn off power to a card. */
/* */
/*  This function turns off power and clears the reset bit */
/*   */
/*  */
/*  Returns: */

static void pcmctrl_card_power_down(int socket)                     /*__fn__*/
{
byte c;
#if (NORTELPPC)
    /* Write zeors to reg 2, thhis will shut power and clear card enabe */
    pd67xx_write(socket, 0x02, 0x00);
#else
    /* Clear card enable but leave autopower, Vcc  power    */
    pd67xx_write(socket, 0x02, 0x30);
#endif
    /* Set the *reset bit so the device comes up out of reset */
    c = pd67xx_read(socket, 0x03);
    c |= 0x40;
    pd67xx_write(socket, 0x03, c);
    card_is_powered[socket] = FALSE;
    card_device_type[socket] = PCMCIA_NO_DEVICE;
}

/*  pcmctrl_card_down(int socket) - Card down */
/* */
/*  The upper layers detected that the disk is not valid or is not  */
/*  installed. This routine is called so the slot is put in a known */
/*  state for re-insertion for pcmcia this is power down, for */
/*  True IDE this should probably assert -OE. */
/*   */
/*  */
/*  Returns: */


void pcmctrl_card_down(int socket)                      /*__fn__*/
{
int i;
    /* Unmap the io regions. */
    pd67xx_unmap_io(socket , 0);
    for (i = 0; i < 2; i++) pd67xx_unmap_io(socket, i);
    /* Unmap the memory regions. */
    for (i = 0; i < 5; i++) pd67xx_unmap_memory(socket, i);
    /* Make sure interrupts are disabled */
    pcmctrl_enable_interrupt(socket, 0, FALSE);
    /* Power it down */
    pcmctrl_card_power_down(socket);
}


byte pcmctrl_get_cis_byte(int socket, dword offset) /* __fn__ */
{
byte KS_FAR *p;
byte c;
    c = 0;
    p = pd67xx_map_cis(socket , offset);
    if (p)
        c = *p;
    return(c);
}

void pcmctrl_put_cis_byte(int socket, dword offset, byte c) /*__fn__*/
{
byte KS_FAR *p;
#if (NORTELPPC)
int save_base_offset;
    /* In the Nortel card version the CIS is offset by 0x20 bytes but the
       configuration option registers are NOT offset. To compensate for this
       we drop the base offset to zero when we write the option registers
       and restore the previous value afterwards
    */
    save_base_offset = cis_base_offset;
    cis_base_offset = 0;
#endif
    p = pd67xx_map_cis(socket , offset);
    if (p)
        *p = c;
#if (NORTELPPC)
    cis_base_offset = save_base_offset;
#endif
    pd67xx_unmap_memory(socket, CIS_WINDOW);
}



/* pd67xx_calc_memory - Calculate values for the address and offset values */
/* */
/* This routine take an ISA real memory address and a PCMCIA real memory  */
/* address and returns approriate address and offset register values */
/* to map the PCMCIA location into ISA space at the ISA memory address */

static void pd67xx_calc_memory(struct pcmcia_map *pmap, dword isa_address, dword pcmcia_address) /*__fn__*/
{
dword  uldiff;
    pmap->address_low  = (byte) ( (isa_address >> 12) & 0xff );
    pmap->address_high = (byte) ( (isa_address >> 20) & 0x0f );
    /* Calculate the difference of the two */
    uldiff = (dword) (pcmcia_address - isa_address);
    uldiff &= 0x03ffffffL;          /* 26 bits are significant for the offset */
    pmap->offset_low  = (byte) ( (uldiff >> 12) & 0xff );
    pmap->offset_high = (byte) ( (uldiff >> 20) & 0x3f );
}

/* pd67xx_map_cis - Set up a isa<->pcmcia memory window. */
/* */
/* This routine sets the memory address and offset registers up to map an */
/* ISA address range to a PCMCIA address range. The registers are configured */
/* and the window is enabled on the ISA bus */
/* */
/* Inputs: */
/* */
/*  socket              - Socket number. 0 or 1 */
/*  offset              - Offset into the CIS we're looking for */
/* */
/*  Outputs - Pointer to the memory window */
/* */


PFBYTE  pd67xx_map(int socket , dword offset, BOOLEAN is_cis)   /*__fn__*/
{
struct pcmcia_map map;
byte c;
byte mask;
dword ultemp;
PFBYTE p;
unsigned long window_offset;
unsigned long pointer_offset;



#define W(INDEX, VALUE) pd67xx_write((int)socket,(int)(INDEX),(byte)(VALUE))

    mask = 0x01; mask <<= CIS_WINDOW;       /* Memory control reg mask */
    pd67xx_nand(socket, 0x06, mask);/* Make sure the window is disabled. */
    window_offset =  offset;
    if (is_cis) /* CIS memory is every other byte */
        window_offset *= 2;
#if (NORTELPPC)
    /* Add in the CIS offset here: This is a trick to make Nortel's
       ATA cards unusable on a standard PC */
    window_offset = window_offset + cis_base_offset;
#endif
    pointer_offset = window_offset;

    pointer_offset &= 0xfff;      /* Keep only 12 bits for pointer offset */
    window_offset &= 0xfffff000L; /* Keep hi bits for window */

    /* Calculate appropriate address/offset to see the memory. */
    pd67xx_calc_memory(&map, isa_cis_address[socket], window_offset);
    W(mem_start_address_low[CIS_WINDOW], map.address_low);
    c = map.address_high;
    W(mem_start_address_high[CIS_WINDOW], c);
    W(mem_offset_low[CIS_WINDOW], map.offset_low);
    c = map.offset_high;
    if (is_cis)
        c |= (byte) 0x40;               /* Accessing CIS */
    W(mem_offset_high[CIS_WINDOW], c);

    /* Calculate appropriate end address. in 4K chunks */
    ultemp  = isa_cis_address[socket];
    ultemp += (dword) (0x1000 * (/*size==*/ 1-1));
    /* pcmcia address is ignored */
    pd67xx_calc_memory(&map, ultemp, 0);
    W(mem_end_address_low[CIS_WINDOW], map.address_low);
    c = map.address_high;
    W(mem_end_address_high[CIS_WINDOW], c);
    pd67xx_or(socket, 0x06, mask);          /* Enable window on the ISA BUS */
#if (NORTELPPC)
    /* Map in the memory page and return the socket memory pointer */
    W(mem_page[CIS_WINDOW], nortel_attribute_mem_page(socket));
    p = nortel_attribute_mem_address(socket);
#elif (JMRTX3904)
    p = isa_cis_address_pointer[socket];
#else
    phys_to_virtual( &p, isa_cis_address[socket]);
#endif
#undef W
    p = p + (int)pointer_offset;
    return (p);
}

PFBYTE  pd67xx_map_cis(int socket , dword offset)   /*__fn__*/
{
    return(pd67xx_map(socket , offset, TRUE));
}

PFBYTE  pd67xx_map_sram(int socket , dword offset)  /*__fn__*/
{
    return(pd67xx_map(socket , offset, FALSE));
}


#if (USE_IDE_MEMMODE)
/* pd67xx_map_common - Set up a isa<->pcmcia memory window. */
/* */
/* This routine sets the memory address and offset registers up to map an */
/* ISA address range to a PCMCIA address range. The registers are configured */
/* and the window is enabled on the ISA bus */
/* */
/* Inputs: */
/* */
/*  socket              - Socket number. 0 or 1 */
/*  window              - window number in the chip */
/*  data_size           - 8 or 16  */
/* */
/*  Outputs - None. The memory is mapped to the cis window region */
/* */


static void pd67xx_map_common(int socket, int window, KS_CONSTANT dword address, dword offset, int data_size)   /*__fn__*/
{
struct pcmcia_map map;
byte c;
byte mask;
dword ultemp;

#define W(INDEX, VALUE) pd67xx_write((int)socket,(int)(INDEX),(byte)(VALUE))

    mask = 0x01; mask <<= window;       /* Memory control reg mask */
    pd67xx_nand(socket, 0x06, mask);/* Make sure the window is disabled. */

    /* Calculate appropriate address/offset to see the memory. */
    pd67xx_calc_memory(&map, address, offset);
    W(mem_start_address_low[window], map.address_low);
    c = map.address_high;
    c &= 0x0f;              /* High four bits are unused */
    if (data_size == 16)
        c |= 0x80;
    W(mem_start_address_high[window], c);
    W(mem_offset_low[window], map.offset_low);
    c = map.offset_high;
    /* c |= (byte) 0x40;            NOT !!! Accessing CIS */
    W(mem_offset_high[window], c);

    /* Calculate appropriate end address. in 4K chunks */
    ultemp  = address;
    ultemp += (dword) (0x1000 * (/*size==*/ 1-1));
    /* pcmcia address is ignored */
    pd67xx_calc_memory(&map, ultemp, offset);
    W(mem_end_address_low[window], map.address_low);
    c = map.address_high;
    W(mem_end_address_high[window], c);
#undef W
    pd67xx_or(socket, 0x06, mask);          /* Enable window on the ISA BUS */
}
#endif


/* pd67xx_unmap_memory - Unmap up a isa<->pcmcia memory window. */
/* */
/* This routine disables the specified ISA memory window. */

static void pd67xx_unmap_memory(int socket, int window)  /* __fn__*/
{
byte mask;
    mask = 0x01; mask <<= window;       /* Memory control reg mask */
    pd67xx_nand(socket, 0x06, mask);/* Make sure the window is disabled. */
}

/* pd67xx_calc_io - Calculate values for the address and offset values */
/* */
/* This routine take an ISA real io address and a PCMCIA real io address */
/* and returns approriate address and offset register values */
/* to map the PCMCIA location into ISA space at the ISA memory address */

static void pd67xx_calc_io(struct pcmcia_map *pmap, word isa_address, word pcmcia_address) /* __fn__*/
{
word  ucdiff;
    pmap->address_low  = (byte) (isa_address&0xff);
    pmap->address_high = (byte) ((isa_address >> 8) & 0xff);
    /* Calculate the difference of the two */
    ucdiff = (word) (pcmcia_address - isa_address);
    pmap->offset_low  = (byte) (ucdiff&0xff);
    pmap->offset_high = (byte) ((ucdiff >> 8)&0xff);
}

/* pd67xx_map_io - Set up a isa<->pcmcia io window. */
/* */
/* This routine sets the memory address and offset registers up to map an */
/* ISA address range to a PCMCIA address range. The registers are configured */
/* BUT THE IO MAP IS NOT ENABLED IN THE IO MAP CONTROL REGISTER !!! */
/* Inputs: */
/* */
/*  socket              - Socket number. 0 or 1 */
/*  window              - io window 0 to 1 */
/*  size                - io window size in bytes */
/*  isa_address     - unsigned short physical ISA address for window */
/*  w_cntrl         - Bit map of window cntrl (access size, timing et al) */
/*                      See IO_CTL_xxx in the header */

static void pd67xx_map_io(int socket , int window, int size, word isa_address, byte w_cntrl)    /*__fn__*/
{
struct pcmcia_map map;
word uctemp;
byte mask,c;
#define W(INDEX, VALUE) pd67xx_write(socket,(int)(INDEX),(byte)(VALUE))


    mask = 0x40; mask <<= window;       /* IO control reg mask */
    pd67xx_nand(socket, 0x06, mask);/* Make sure the window is disabled. */

    /* set window control values to high or low nibble of control register */
    c = pd67xx_read(socket,0x07);
    if (window) c &= 0x0f; else c &= 0xf0;          /* Clear the nibble */
    w_cntrl <<= (window*4);
    c |= w_cntrl;
    W(0x07, c);  /* Write the approriate bits in the IO window control reg */

    /* Calculate appropriate address/offset to see the memory. */
    pd67xx_calc_io(&map, isa_address, ISA_IO_TO_PCMCIA_ADDRESS(isa_address));
    W(io_start_address_low[window], map.address_low);
    W(io_start_address_high[window], map.address_high);
    W(io_offset_low[window], map.offset_low);
    W(io_offset_high[window], map.offset_high);
    /* Calculate appropriate end address.  */
    uctemp  = (word)(isa_address + size - 1);
    /* pcmcia address is ignored */
    pd67xx_calc_io(&map, uctemp,  ISA_IO_TO_PCMCIA_ADDRESS(uctemp));
    W(io_end_address_low[window], map.address_low);
    W(io_end_address_high[window], map.address_high);

    pd67xx_or(socket, 0x06, mask);      /* Enable window on the ISA BUS */
#undef W
}
/* pcmcia_unmap_io - Unmap a isa<->pcmcia io window. */
/* */
/* This routine disables the specified ISA IO window. */

static void pd67xx_unmap_io(int socket , int window)  /* __fn__*/
{
byte mask;
    mask = 0x40; mask <<= window;       /* IO control reg mask */
    pd67xx_nand( socket, 0x06, mask);/* Make sure the window is disabled. */
}

/* pd67xx chip management functions. */
/* Write to the 6710 or 6720 chip.   */
/* chip == selects which CL-PD67XX to access 0 =='s first 1 =='s second */
/* socket == selects which socket  0 =='s first 1 =='s second */
/* index  == 0 - 64.  */
/* */
/* These table converts chip and socket id's to mask values  */
static void pd67xx_index(int socket, int index) /* __fn__ */
{
byte c;
    c = (byte) index;
    c |= (chip_mask[0]|socket_mask[socket]);
    write_index_register(c);
}

static void pd67xx_write(int socket, int index, byte value) /* __fn__ */
{
#if (NORTELPPC)
    byte *pregb;
    pregb = nortel_register_address(socket, index);
    *pregb = value;
#else
    pd67xx_index(socket,index);     /* Establish the register pointer */
    write_data_register(value);
#endif
}
/* Read from the 6710 or 6720 chip.   */
/* chip == selects which CL-PD67XX to access 0 =='s first 1 =='s second */
/* socket == selects which socket  0 =='s first 1 =='s second */
/* index  == 0 - 64.  */
static byte pd67xx_read(int socket, int index)      /* __fn__ */
{
#if (NORTELPPC)
    byte *pregb;
    pregb = nortel_register_address(socket, index);
    return(*pregb);
#else
    pd67xx_index(socket,index);     /* Establish the register pointer */
    return((byte)read_data_register());
#endif
}

/* Or a value to a 6710 or 6720 register.   */
/* chip == selects which CL-PD67XX to access 0 =='s first 1 =='s second */
/* socket == selects which socket  0 =='s first 1 =='s second */
/* index  == 0 - 64.  */
/* USED TO SET BITS */
/* */
static void pd67xx_or(int socket, int index, byte value) /* __fn__ */
{
byte c;
#if (NORTELPPC)
    byte *pregb;
    pregb = nortel_register_address(socket, index);
    c = *pregb;
    c |= value;
    *pregb = c;
#else
    pd67xx_index(socket,index);     /* Establish the register pointer */
    c = (byte)INBYTE(ADDR_DATA);
    c |= value;
    OUTBYTE(ADDR_DATA,c);
#endif
}

/* NAND a value to a 6710 or 6720 register.   */
/* chip == selects which CL-PD67XX to access 0 =='s first 1 =='s second */
/* socket == selects which socket  0 =='s first 1 =='s second */
/* index  == 0 - 64.  */
/* USED TO CLEAR BITS */
/* */
static void pd67xx_nand(int socket, int index, byte value) /* __fn__ */
{
#if (NORTELPPC)
byte *pregb;
byte c;
    pregb = nortel_register_address(socket, index);
    c = *pregb;
    c &= (byte)~(value);
    *pregb = c;
#else
byte c;

    pd67xx_index(socket,index);     /* Establish the register pointer */
    c = (byte)INBYTE(ADDR_DATA);
    c &= (byte) ~(value);
    OUTBYTE(ADDR_DATA,c);
#endif
}

#ifdef DEBUG_CIS
void dump_cis(int socket)
{
byte KS_FAR *p;
byte c;
char buf[42];
int i;
int j;
    c = 0;
    p = pd67xx_map_cis(socket , 0);
DEBUG_ERROR("CIS ADDRESS IS ", DINT1, (dword) p, 0);
    if (p)
    {
        for (j = 0; j < 8; j++)
        {
            for (i = 0; i < 40; i++)
            {
                c = *(p + j * 40 + i);
                if (c > 32 && c < 128)
                    buf[i] = c;
                else
                    buf[i] = '.';
            }
            buf[40] = 0;
            DEBUG_ERROR(">>> ", STR1, buf, 0);
        }
    }
    else
        DEBUG_ERROR("Map CIS Failed", NOVAR, 0, 0);
}
#endif

#endif /* USE_PCMCIA_ATA || INCLUDE_PCMCIA */

#if (NORTELPPC)


/* Nortel.c -
    PCI, PCMCIA and interrupt specific code for the Nortel/Telrad
    environment.
    This code is included in the pcmctrl.c file. It is specific to the
    Nortel/telrad environment but is attached to this file to ease
    source code control. It will be stripped on non Nortel releases.
*/
/*

   PCI initializer section. called by pcmctrl.c. This code was taken fro
   Misha's diagnostics

*/


/* These two routines can be called by applications code to enable and disable
   the feature to access the FLASH ATA cards with the CIS offset by 0x20

    if disable_special_ata_cards() is called then the system may be used to access
    standard ATA cards. call enable_special_ata_cards() to read the special ATA
    cards with the CIS offset by 0x20 bytes. (enabled is the default)

*/
void enable_special_ata_cards(void)
{
    base_offset_enabled = TRUE;
}

void disable_special_ata_cards(void)
{
    base_offset_enabled = FALSE;
}

/* These routines are called by the pcmcia code when it looks at the
   CIS of the flash ATA card
*/
void remap_cis_base(void)
{
    if (base_offset_enabled)
        cis_base_offset = 0x20;
}

void restore_cis_base(void)
{
    cis_base_offset = 0;
}

extern int card_device_type[2];

#define ulong dword
#define uchar byte
#define DEFAULT_BASE_ADDR 0x80801000
#define DEFAULT_EXC_BASE  0xF0000000
int nortel_configInit(void)
{
  ulong BaseAddr[2] = {DEFAULT_BASE_ADDR, DEFAULT_BASE_ADDR+0x100};
  ulong reg, data;

  reg = 0x04;
  data = 0x430110FB;                  // data to be stored is  0xFB100143,
                                      // bytes are swapped for PCMCIA.
  *(ulong *)(BaseAddr[0] + reg) = data;
  *(ulong *)(BaseAddr[1] + reg) = data;

  reg = 0x0C;
  data = 0x20008200;                  // Bytes are stored in reversed order
  *(ulong *)(BaseAddr[0] + reg) = data;
  *(ulong *)(BaseAddr[1] + reg) = data;

  reg = 0x10;
  data = 0x00000030;                  // Bytes are stored in reversed order
  *(ulong *)(BaseAddr[0] + reg) = data;
  data = 0x00100030;                  // Bytes are stored in reversed order
  *(ulong *)(BaseAddr[1] + reg) = data;

  reg = 0x14;
  data = 0x00010100;                  // Bytes are stored in reversed order
  *(ulong *)(BaseAddr[0] + reg) = data;
  *(ulong *)(BaseAddr[1] + reg) = data;

  reg = 0x18;
  data = 0x00020200;                  // Bytes are stored in reversed order
  *(ulong *)(BaseAddr[0] + reg) = data;
  *(ulong *)(BaseAddr[1] + reg) = data;

  // set 32 bytes (with offset 1C..3B) to 0x00 for both functions
  reg = 0x1C;
  memset((char *)(BaseAddr[0] + reg), 32, 1);
  memset((char *)(BaseAddr[1] + reg), 32, 1);


  reg = 0x3C;
  data = 0x0101E300;                  // Bytes are stored in reversed order
  *(ulong *)(BaseAddr[0] + reg) = data;
  *(ulong *)(BaseAddr[1] + reg) = data;

  reg = 0x44;
  data = 0xFFFFFFFF;                  // Bytes are stored in reversed order
  *(ulong *)(BaseAddr[0] + reg) = data;
  *(ulong *)(BaseAddr[1] + reg) = data;

  reg = 0x80;
  data = 0x72D0040E;                  // Bytes are stored in reversed order
  *(ulong *)(BaseAddr[0] + reg) = data;
  *(ulong *)(BaseAddr[1] + reg) = data;

  reg = 0x8C;
  data = 0x435DC200;                  // Bytes are stored in reversed order
  *(ulong *)(BaseAddr[0] + reg) = data;
  *(ulong *)(BaseAddr[1] + reg) = data;

  reg = 0x90;
  data = 0xEA016261;                  // Bytes are stored in reversed order
  *(ulong *)(BaseAddr[0] + reg) = data;
  *(ulong *)(BaseAddr[1] + reg) = data;

  reg = 0x94;
  data = 0x00000000;                  // Bytes are stored in reversed order
  *(ulong *)(BaseAddr[0] + reg) = data;
  *(ulong *)(BaseAddr[1] + reg) = data;

  reg = 0x98;
  data = 0xF2FF0000;                  // Bytes are stored in reversed order
  *(ulong *)(BaseAddr[0] + reg) = data;
  *(ulong *)(BaseAddr[1] + reg) = data;

  reg = 0xA4;
  data = 0x00808000;                  // Bytes are stored in reversed order
  *(ulong *)(BaseAddr[0] + reg) = data;
  *(ulong *)(BaseAddr[1] + reg) = data;

  reg = 0xA8;
  data = 0x1FC90000;                  // Bytes are stored in reversed order
  *(ulong *)(BaseAddr[0] + reg) = data;
  *(ulong *)(BaseAddr[1] + reg) = data;

  reg = 0xB0;
  data = 0x0000000B;                  // Bytes are stored in reversed order
  *(ulong *)(BaseAddr[0] + reg) = data;
  *(ulong *)(BaseAddr[1] + reg) = data;

  printf("Config. init completed\n");

  return 0;
}

unsigned long workMemOffs[2] = {COMM_MEM_SOCK_0, COMM_MEM_SOCK_1};

/* Interrupt handlers. These Three handlers are for the slot zero, slot 1
   and management interrupts respectively.
   nortel_install_interrupts() is called by pcmctrl_init() to install the
   three vectors.
   Note: Int3_handler and Int4_Handler have to be modified to support
   ethernet interrupts too.
   Note: MGMT_INTERRUPT,ATA_PRIMARY_INTERRUPT,ATA_SECONDARY_INTERRUPT
   in pcconf.h must agree with these
*/

#if (INCLUDE_NE2000)
void ne2000_interrupt(int minor_no);
#endif
#if (INCLUDE_SMC91C9X)
void smc91c9x_interrupt(int n);
#endif

void ide_isr(int controller_no);
void nortel_Int_p3_han(cpu_context_t * /*unUsed*/)
{
#if (INCLUDE_NE2000)
  if (card_device_type[0] == PCMCIA_LINKSYS_DEVICE)
    ne2000_interrupt(0);
#endif
#if (INCLUDE_SMC91C9X)
  else if (card_device_type[0] == PCMCIA_SMC_DEVICE)
    smc91c9x_interrupt(0);
  else
#endif
    ide_isr(0);
}


void nortel_Int_p4_han(cpu_context_t * /*unUsed*/)
{
#if (INCLUDE_NE2000)
  if (card_device_type[1] == PCMCIA_LINKSYS_DEVICE)
{
    ne2000_interrupt(0);    /* Call NE2000. Zero is correct here (first & only card */
}
#endif
#if (INCLUDE_SMC91C9X)
  else if (card_device_type[1] == PCMCIA_SMC_DEVICE)
    smc91c9x_interrupt(0);
  else
#endif
     ide_isr(1);
}

/* PCMCIA management ISR. Hardwired to 5 for Nortel.
   note: The constant MGMT_INTERRUPT in pcconf.h must agree with this */
void  mgmt_isr(int arg);
void nortel_Int_p5_han(cpu_context_t * /*unUsed*/)
{
  mgmt_isr(0);
}


void nortel_install_interrupts(void)
{
    ivtBase->setVector(PCMtcInt, nortel_Int_p5_han);
    hwUnMaskInt(PCMtcInt_mask);
    ivtBase->setVector(PC_AInt, nortel_Int_p3_han);
    hwUnMaskInt(PC_AInt_mask);
    ivtBase->setVector(PC_BInt, nortel_Int_p4_han);
    hwUnMaskInt(PC_BInt_mask);
}


void nortel_power_up(int sockNum)
{
  volatile ulong addr = DEFAULT_EXC_BASE;
  if (sockNum)
    addr += 0x1000;

  //Check the voltage is needed for disk, and give up power;
  volatile ulong data = *(ulong *)(addr + 0x08) >> 18 & 0x03;
  volatile ulong Vcc;
  if (data & 0x1 == 1)
    Vcc = 0x20000000;
  else
    Vcc = 0x30000000;
  data = *(ulong *)(addr + 0x10);
  *(ulong *)(addr + 0x10) = data & 0x8FFFFFFF | Vcc;

}

/* Get the alternate memory mapped address of an exca register */
PFBYTE nortel_register_address(int socket, int index)
{
    byte *pregb;
    pregb = (byte *) (DEFAULT_EXC_BASE +0x800 + (socket * 0x1000) + index);

    return(pregb);
}

/* Return the value to put in the Memory page register of CIS by socket*/
byte nortel_attribute_mem_page(int socket)
{
    if (socket)
        return(0x38);
    else
        return(0x34);
}


/* Return the memory address of the CIS area by socket */

PFBYTE nortel_attribute_mem_address(int socket)
{
PFBYTE p;
     if (socket)
        p = (PFBYTE) ATTR_MEM_SOCK_1;
    else
        p = (PFBYTE) ATTR_MEM_SOCK_0;
    return(p);
}

/* Return the register file address of the ATA drive in the socket.
   the address is a function of both the IO mode of the socket
   and the socket number */
PFBYTE nortel_register_file_address(int socket)
{

    if (socket)
    {
       return((PFBYTE) (0x80002000 + ATA_SOCKET1_IO_OFFSET));

    }
    else
    {
       return((PFBYTE) (0x80001000 + ATA_SOCKET0_IO_OFFSET));
    }
}

/* Return the base address of the NE2000 card IO registers in host space
   The PCMCIA card is at 0x300 */
PFBYTE nortel_ne2000_base_address(int socket)
{

    if (socket)
    {
       return((PFBYTE) (0x80002000 + 0x300));

    }
    else
    {
       return((PFBYTE) (0x80001000 + 0x300));
    }
}
/* IRQ number for the pcmcia controller to steer to */
int nortel_ne2000_irq(int socket)
{
    if (socket)
    {
       return(ATA_SECONDARY_INTERRUPT);

    }
    else
    {
       return(ATA_PRIMARY_INTERRUPT);
    }
}
/* Window base of the io window that the pcmcia sees from the pci side */
int nortel_ne2000_io_window_base(int socket)
{
    if (socket)
    {
       return(0x2000);

    }
    else
    {
       return(0x1000);
    }
}

/****************************************************************************
    PC_GETVOLUME - Retrieve the volume ID from a disk

 Description
    Given a path containing a valid drive specifier return the volume
    label from the drive in the user supplied buffer.

 Inputs
    char *path - A drive specifier (A: , B:)
    char *buffer - A character buffer to contain the volume ID. Must be at
    least 16 bytes.

 Returns
   TRUE is the drive is accessable (the volume label will be copied into buffer)
   FALSE if the drive is not accessable. buffer will contain \0

*****************************************************************************/

/* Return # free bytes on a drive     */
BOOLEAN pc_getvolume(char *path, char *buffer)
{
    int driveno;
    DDRIVE  *pdr;
    int i;
    BOOLEAN ret_val = FALSE;
    CHECK_MEM(BOOLEAN, 0)  /* Make sure memory is initted */
    OS_FS_ENTER()



    *buffer = 0;/* Get the drive and make sure it is mounted     */
    driveno = check_drive(path);
    if (driveno >= 0)
    {
        OS_CLAIM_LOGDRIVE(driveno)      /* Grab exclusive access to the drive */
        pdr = pc_drno2dr(driveno);
        if (pdr)
        {
            ret_val = TRUE;
        for (i = 0; i < 12; i++)
        {
              *buffer++ = pdr->volume_label[i];
            }
        }
        OS_RELEASE_LOGDRIVE(driveno)
    }
    /* Restore the kernel state     */
    OS_FS_EXIT()
    return(ret_val);
}

extern BOOLEAN drive_write_disabled[2];

/****************************************************************************
    PC_WRITEENABLE - Enable or disable writing to a pcmcia slot

 Description
    Given a slot number (0 or 1) and a value (TRUE or FALSE) enable
    or disable writing to the card.

    The default value is writing is enabled.
    To disable writing for a slot pass in false, to re-enable
    writing pass in true.

 Inputs
    char *path - A drive specifier (A: , B:)
    char *buffer - A character buffer to contain the volume ID. Must be at
    least 16 bytes.

 Note: This routine only sets an internal flag that either allows or disallows
 writing. The flag is never changed by an event such as a card insertion or
 removal. Is is completely managed by this routine.

 Examples:
Enable writing for the first slot:
     pc_writeenable(0, TRUE);

Disable writing for the first slot:
     pc_writeenable(0, FALSE);


Enable writing for the second slot:
     pc_writeenable(1, TRUE);

Disable writing for the second slot:
     pc_writeenable(1, FALSE);


 Returns
   TRUE is the drive the parameters are valid

*****************************************************************************/

BOOLEAN pc_writeenable(int slot, BOOLEAN enable_write)
{
    if (slot > 1 || slot < 0)
        return(FALSE);
    else
    {
/* Flip the sense of true and false. we store a DISABLE setting. THis way
we can have defaults in the array that are zero but still allow writing
this is good since the array should be initiallized to zero by the loader
not by us */
        drive_write_disabled[slot] = !enable_write;
    }
    return(TRUE);
}


BOOLEAN nortel_check_write(int driveno)
{
    if (driveno > 1 || driveno < 0)
        return(FALSE);
    else
        return(!drive_write_disabled[driveno]);
}

#endif

#else
static unsigned char dummy = 0;
#endif /*FAT_SUPPORT*/
