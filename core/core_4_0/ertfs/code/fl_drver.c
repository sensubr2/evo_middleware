/*
* EBS - RTFS (Real Time File Manager)
*
* Copyright Peter Van Oudenaren , 1993
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
*/

/* fl_drver.c - Generic floppy disk driver routines.

    Routines in this file are generic routines to control an NEC765 class
    floppy disk controller in AT mode. The routines should be independent 
    of executive environment and of the system hosting the 765 controller.

Public routines:
  These routines are  pointed to by the RTFS bdevsw table.

    floppy_ioctl        -   IO control function. Does nothing
    floppy_open         -   Drive open routine. Initializes the controller and
                            establishes interrupt vector if open count is zero.
                            Increments the open count.
    floppy_close        -   Decreases the open count. If the open count goes
                            to zero it releases interrupts.
    floppy_io           -   Performs reads/writes on the drives

  This routine is public but is not in the device table. You may call it 
  directly. 

    fl_format           -   
  
  The rest of the routines are internal to the driver.

    fl_claim            -   Claims the controller for a drive. Establishes 
                            the media type if need be and sets the data rate
                            so the disk may be read/written.
    fl_establish_media  -   Determines the media type of the floppy disk in
                            the drive by varying the data rate and attempting to
                            read the sector ID off of the disk. Also seeks the
                            head to clear the disk changed line.
    fl_sense_interrupt  -   Requests sense (staust registers) from the floppy 
                            after reset,recal and seek
    fl_read_id          -   Reads sector IDs from a floppy. Used by establish
                            media
    fl_seek             -   Seeks the head.
    fl_recalibrate      -   Seeks the head to track 0 and resets chips internal 
                            head position counter
    fl_specify          -   Specify head load/unload times and seek step rate
    fl_controller_init  -   Clears internal floppy tables, establishes interrupts
                            and resets the 765 chip.
    fl_reset_controller -   Called by fl_controller_init. Issues a reset to 
                            the chip.
    fl_motor_on         -   Turns the floppy motor on and starts a daemon to 
                            shut it off.
    fl_motor_off        -   The daemon calls this to shut off the floppy motor
    fl_command_phase    -   Sends command phase values to the chip. Called by
                            higher level routines like fl_read_id, fl_io etc.
    fl_results_phase    -   Reads results phase values from the chip. Called by
                            higher level routines like fl_read_id, fl_io etc.
    fl_ready            -   Determines what data transfer state the floppy 
                            controller's state machine is in. TO, FROM or 
                            none.
    fl_change_line      -   Called by floppy_io to check the drive's change
                            line to see if the floppy disk has been removed.
                            If the drive has been removed we call establish
                            media to clear it. We should probaly add a call 
                            back mechanism here to alert the user to replace the
                            disk and possibly to give the file system a
                            chance to recover.
    fl_cp_parms         -   Copy parameters from the parameter table to the
                            _floppy structure.
    fl_dma_chk          -   Takes an address and returns the number of blocks
                            that may be transferd to that address before a 
                            dma segment wrap occurs.
    fl_dma_init         -   Sets up the dma controller for a to or from memory
                            transfer from/to the floppy controller
    fl_read_data        -   Reads a byte from the 765 data register
    fl_read_drr         -   Reads a byte from the 765 data rate register
    fl_read_msr         -   Reads a byte from the 765 master status register
    fl_write_data       -   Writes a byte to the 765 data register
    fl_write_dor        -   Writes a byte to the 765 digital output register
    fl_write_drr        -   Writes a byte to the 765 data rate register
    fl_report_error     -   Converts floppy errors to strings and prints them
    fl_waitdma          -   Waits for dma to complete and checks status
    fl_waitint          -   Waits for a floppy disk interrupt. Or tiomes out

*/
#ifdef FAT_SUPPORT

#include <mwpcdisk.h>
/*#include <stdio.h>   */

#if USE_FLOPPY
#include <dos.h>
#include <conio.h>
#include <ctype.h>

#if (defined(ERTFS_SA))
void hook_floppy_interrupt(int irq);
void ks_clear_floppy_signal(void);
void ks_invoke_floppy_interrupt(int controller_no);
#define OS_FLOPPY_SIGNAL_BIND(X)
#define OS_FLOPPY_SIGNAL_CLEAR(X)   ks_clear_floppy_signal()
#endif

byte os_floppy_type(int driveno);

#if (USE_DMA)

#ifdef PME
/* for pmiSetBaseAddr(), etc */
//#include "pme.h"
//#include "cpmi.h"
#endif

#if (N_FLOPPY_UNITS > 2)
#error Reduce N_FLOPPY_UNITS in PCCONF.H. Floppy driver supports up to 2 drives.
#endif

#if !defined(PME)
extern unsigned char _dma_buffer[512];
extern DMAPTYPE dma_buffer;

DMAPTYPE alloc_dma_buffer(void)
{
    return((DMAPTYPE) &_dma_buffer[0]);
}
#endif // PME

static void far_copybuf(DMAPTYPE to, DMAPTYPE from, int size)
{
    while (size--)
        *to++ = *from++;
}

//DM: added
#if defined(PME)
#define DMA_BUF_SECTS  18
#define LO_BUF_SIZE    (DMA_BUF_SECTS*512)
/* USER: The absolute address below is the start of the DMA buffer used when
   running under pmEasy.  Set it to an unused location in real memory.
   Ensure the buffer is not split across 64K boundary (size is LO_BUF_SIZE).
   This buffer is necessary because the DMA controller can not write to
   the user buffer in extended memory. It can only write to mem below 1MB. */
#define LO_BUF_SEG 0x9000  
word lo_buf_sel = 0;
byte far *lo_buf_prot;  // needed by us for copying results to/from user's buffer
byte far *lo_buf_real;  // needed by DMA controller to initiate read/write
#endif

#endif /* USE_DMA */


#if (!USE_DMA)
int polled_read(byte KS_FAR *buffer, word n, byte cmd);
int polled_write(byte KS_FAR *buffer, word n, byte cmd);
#endif

/* Shadow of the digital output register. We write to this each time we
   write to the dig. output reg. */
extern byte shadow_dig_out;
extern int shut_mo_off_in;
extern _FL_DEVPARMS fl_devparms[7];

/* Current selected floppy for use by fl_claim. 
 Note: We use the following confusing convention:
    0 = None selected
    1 = Drive one selected
    2 = Drive two selected
  This is confusing because usually driveno == 0, 1 for the first two drives */
/* Open function. This is pointed to by the bdevsw[] table */
extern int fl_controller_open_count;
extern word selected_floppy;
extern _FLOPPY floppy[N_FLOPPY_UNITS];
extern BOOLEAN change_checked[N_FLOPPY_UNITS];

BOOLEAN floppy_open(word driveno);
BOOLEAN floppy_close(word driveno);
BOOLEAN floppy_io(word driveno, dword l_sector, void KS_FAR *in_buffer, word count, BOOLEAN reading);
BOOLEAN floppy_format(word driveno, int drivesize, int interleave, void (*callback)(int, int));
static BOOLEAN fl_controller_init(void);
static BOOLEAN fl_reset_controller(void);
static BOOLEAN fl_claim(word driveno);
BOOLEAN fl_establish_media(word driveno);
static BOOLEAN fl_sense_interrupt(COMMAND_BLOCK *p);
static BOOLEAN fl_read_id(word driveno, COMMAND_BLOCK *p);
static BOOLEAN fl_seek(word driveno, word cyl, word head);
static BOOLEAN fl_recalibrate(word driveno);
static BOOLEAN fl_specify(word driveno);
void fl_motor_off(void);
static void fl_motor_on(word driveno);
static BOOLEAN fl_command_phase(COMMAND_BLOCK *p);
static BOOLEAN fl_results_phase(COMMAND_BLOCK *p);
static int fl_ready(void);
BOOLEAN fl_change_line(word driveno);
static void fl_cp_parms(word driveno, int parmindex);
static BOOLEAN fl_waitint(int ticks);
static BOOLEAN fl_report_error(int error, BOOLEAN return_me);
#if (USE_DMA)
static BOOLEAN fl_waitdma(int ticks);
static BOOLEAN fl_dma_init(DMAPTYPE in_address, word length, BOOLEAN reading);
//DM: added conditional to comment out if !PME
#if !defined(PME)
static word fl_dma_chk(DMAPTYPE in_address);
#endif
#endif
static void  fl_write_drr(byte value);
static byte fl_read_drr(void);
static void  fl_write_dor(byte value);
static void  fl_write_data(byte value);
static byte fl_read_data(void);
static byte fl_read_msr(void);
BOOLEAN map_floppy_drive(word *pdriveno);

/* floppy_isr() - Implementation specific ISR routines.
*
*   This routine is the IBM-PC specific interupt service routine. It 
*   calls ide_interrupt(controller_number), the platform independent
*   portion of the interrupt routine, and then clears the PIC
*
*/
void  KS_FAR floppy_isr(int controller_no)                          /*__fn__*/
{
    /* Signal interrupt complete */
    ks_invoke_floppy_interrupt(controller_no);
}


BOOLEAN _floppy_open(word driveno);


BOOLEAN floppy_open(word driveno)                                 /*__fn__*/
{
    int i;

    for (i = 0; i < 3; i++)
        if (_floppy_open(driveno))
            return(TRUE);
    return(FALSE);
}

BOOLEAN _floppy_open(word driveno)                                 /*__fn__*/
{
    /* Supports only A: and B: drives */
    if (!map_floppy_drive(&driveno))
        return(FALSE);

#if (USE_DMA)
//DM: added:
 #if defined(PME)
  #ifdef FM 
    lo_buf_prot = (byte *) (LO_BUF_SEG << 4);
    lo_buf_real = (byte *) (LO_BUF_SEG << 4);  // is actually linear address, not far pointer
  #else
    if (lo_buf_sel == 0)
    {
        if (pmiAllocLD(1, &lo_buf_sel) != 0)
            return(FALSE);   /* error: insuff descr */
        pmiSetBaseAddr(lo_buf_sel, (dword)LO_BUF_SEG << 4);
        pmiSetLimit(lo_buf_sel, (dword)LO_BUF_SIZE - 1);
        pmiSetRights(lo_buf_sel, wData, 0);
        lo_buf_prot = (byte far *)MK_FP(lo_buf_sel,0);
        lo_buf_real = (byte far *)MK_FP(LO_BUF_SEG,0);
    }
  #endif
//DM: (end of added)
 #else //DM: added #else -- real mode case

    /* Make sure we have a dma buffer in real memory. if not fail */
    if (!dma_buffer)
        dma_buffer = alloc_dma_buffer();
    if (!dma_buffer)
        return(FALSE);
 #endif //DM: added #endif
#endif
    /* Initialize the controller */
    if (!fl_controller_open_count)
    {
        if (!fl_controller_init())
            return(FALSE);
    }
    fl_controller_open_count += 1;
    return(TRUE);
}

/* floppy_down() - Note that the floppy disk either not installed or
*  not formatted. Sets the media type to NONE.
*
*
*/
void floppy_down(int driveno)                                   /*__fn__*/
{
    floppy[driveno].media_type = (byte) DT_NONE;
    selected_floppy = 0;
}

/* Check if a floppy disk is installed. */

BOOLEAN floppy_installed(int driveno)                                   /*__fn__*/
{
    if (fl_claim((word)driveno))
        return(TRUE);
    else
        floppy_down(driveno);
    return(FALSE);
}



/* Close function. This is pointed to by the bdevsw[] table */
BOOLEAN floppy_close(word driveno)                                   /*__fn__*/
{
   map_floppy_drive(&driveno);
   if (fl_controller_open_count)
   {
        if (!(--fl_controller_open_count))
        {
            floppy[0].media_type = (byte) DT_NONE;
#if (N_FLOPPY_UNITS == 2)
            floppy[1].media_type = (byte) DT_NONE;
#endif
            selected_floppy = 0;
        }
    }
    return(TRUE);
}



/* floppy_io - Floppy disk read write routine (in bdevsw[] table.)
* 
* Summary:
*
* BOOLEAN floppy_io(driveno, l_sector, in_buffer,  count, reading)
*
*
* Inputs:
*   word driveno      - 0 or 1 = a: b:
*   dword l_sector      - absolute sector to read/write
*   void *in_buffer     - address of data buffer
*   word count        - sectors to transfer
*   BOOLEAN reading        - TRUE if a read FALSE if a write
*
* Returns:
*   TRUE on success else FALSE.
*   
* This routine performs read and writes from to the floppy disk. It calculates
* head:sector:track from the physical sector number, then it reads/write of 
* track or count, whichever is less. If more data needs to be transfered it
* adjusts the current sector number, recalculates head:sector:track and repeats
* the IO procedure. This occurs until the process is completed.
*
* Note: On a PC AT the dma controller is a 16 BIT device. A 4 bit bank
*       switch register is used to address the lower 1 MEG. A segment 
*       wrap occurs when a transfer spans two banks. When this routine
*       senses this condition it breaks the request into two or 
*       more operations so the wrap does not occur.
*
* Note: This routine is basically portable except for the the DMA wrap 
*       calculation. Also in protected mode 386/486 systems a double
*       buffering scheme needs to be added since we can only dma to the
*       first 1 meg. This double buffer logic will be identical to the
*       logic used for double buffering in the DMA segment wrap situation, 
*       the only exception being the transfer should be larger than 1.
*       
*/

BOOLEAN _floppy_io(word driveno, dword l_sector, void KS_FAR *in_buffer, word count, BOOLEAN reading);

BOOLEAN floppy_io(word driveno, dword l_sector, void KS_FAR *in_buffer, word count, BOOLEAN reading)   /*__fn__*/
{
int i;
    for (i = 0; i < 3; i++)
        if(_floppy_io(driveno, l_sector, in_buffer, count, reading))
            return(TRUE);
    return(FALSE);
}

BOOLEAN _floppy_io(word driveno, dword l_sector, void KS_FAR *in_buffer, word count, BOOLEAN reading)   /*__fn__*/
{
    COMMAND_BLOCK b;
    word cyl;
    word head;
    word sec;
    word final_sec;
    word final_cyl;
    word final_head;
    word utemp;
    word sector;
    word nleft_track;
    word n_todo;
    byte  KS_FAR *buffer = (byte KS_FAR *) in_buffer;    
#if (!USE_DMA)
    int i;
    int ready;
#else
   #if !defined(PME) //DM: added this conditional around use_dma_buff
    BOOLEAN   use_dma_buff;
   #endif
#endif


    if (!map_floppy_drive(&driveno))
        return(FALSE);
    if (!count)                         /* Must have a count */
        return(FALSE);

    /* Establish media if the drive is different from before */
    /* fl_claim has its own error reporting */
    if (!fl_claim(driveno))
        return(FALSE);
    sector = (word) l_sector;

    /* cylinder == sector / sectors/cylinder */
    cyl =   (word) (sector/floppy[driveno].sectors_per_cyl);
    utemp = (word) (sector%floppy[driveno].sectors_per_cyl);
    head =  (word) (utemp/floppy[driveno].sectors_per_track);
    sec =   (word) (utemp%floppy[driveno].sectors_per_track);

    nleft_track = (word) (floppy[driveno].sectors_per_track - sec);
    if (count > nleft_track)
        n_todo =  nleft_track;
    else 
        n_todo = count;

    while (count)
    {
        if (fl_change_line(driveno))
        {
            /* establish media. It has a hack in here to clear change line */
            /* establish media has its own error reporting */
            if (!fl_establish_media(driveno))
                return(FALSE);
        }

#if (USE_DMA)

//DM: added
 #if defined(PME)
        // use buffer we created in memory below 1MB
        if (n_todo > DMA_BUF_SECTS)
            n_todo = DMA_BUF_SECTS;
 #else
        /* see how many blocks are left in the dma page containing buffer */
        utemp = fl_dma_chk((DMAPTYPE) buffer);
        if (!utemp)
        {
            /* None left in this page. use a local buffer for 1 block */
            n_todo = 1;
            use_dma_buff = TRUE;
        }
        else
        {
            /* Dma right to user space. Don't wrap the segment */
            use_dma_buff = FALSE;
            if (utemp < n_todo)
                n_todo = utemp;
        }
 #endif /* PME */ //DM: end of added

#endif /* (USE_DMA) */

        utemp = cyl;
        /* Double step on 360 K disks in 1.2M drives */
        if (floppy[driveno].double_step)
            utemp <<= 1;

        fl_motor_on(driveno);

        if (!fl_seek(driveno, utemp, head))
            return(fl_report_error(FLERR_SEEK, FALSE));
#if (!USE_DMA)
        shadow_dig_out &= ~DORB_DMAEN;
        fl_write_dor(shadow_dig_out);
#else
        /* Set up the dma controller */

//DM: added conditional for PME
       #if defined(PME)
        if (!reading)          /* copy to a low buf before writing */
            WriteRealMem(lo_buf_prot, buffer, (n_todo << 9));
        if (!fl_dma_init(lo_buf_real, (word) (n_todo << 9), reading))
            return(fl_report_error(FLERR_DMA, FALSE));
       #else

        if (use_dma_buff)
        {
            if (!reading)       /* copy to a local buf before writing */
                WriteRealMem(dma_buffer, buffer, (n_todo << 9));
            if (!fl_dma_init((DMAPTYPE)dma_buffer, (word) (n_todo << 9), reading))
                return(fl_report_error(FLERR_DMA, FALSE));
        }
        else
        {
            /* Never run in protoected mode */
            if (!fl_dma_init((DMAPTYPE) buffer,(word) (n_todo << 9), reading))
                return(fl_report_error(FLERR_DMA, FALSE));
        }
       #endif // PME
#endif /* USE_DMA */

        /* Send the command to the 765 floppy controller */
        b.n_to_send = 9;       
        b.n_to_get = 7;
#if (USE_DMA)
        if (reading)
            b.commands[0] = MTBIT|MFMBIT|FL_READ;
        else
            b.commands[0] = MTBIT|MFMBIT|FL_WRITE;
#else
        if (reading)
            b.commands[0] = MFMBIT|FL_READ;
        else
            b.commands[0] = MFMBIT|FL_WRITE;
#endif

        b.commands[1] = (byte) ((head << 2)|driveno);
        b.commands[2] = (byte) cyl;
        b.commands[3] = (byte) head;
        b.commands[4] = (byte) (sec+1);
        b.commands[5] = (byte) 2;               /* byte length 512 */ 
#if (USE_DMA)
        b.commands[6] = (byte) (floppy[driveno].sectors_per_track);/*  EOT */
#else
        b.commands[6] = (byte) (sec+n_todo); /* HACK SET EOT to the sector */
#endif
        b.commands[7] = (byte) floppy[driveno].gpl_read;    /*  GPL */
        b.commands[8] = (byte) 0xff;            /*  DTL = ff since N == 512 */

        fl_motor_on(driveno);
#if (USE_DMA)
        /* Clear any outstanding interrupt complete messages */

        OS_FLOPPY_SIGNAL_BIND(0);
        OS_FLOPPY_SIGNAL_CLEAR(0);
        if (!fl_command_phase(&b))
        {
            return(fl_report_error(FLERR_CHIP_HUNG, FALSE));
        }

        /* Wait for the transfer to complete. (In programmed IO situations
           do the actual transfer) */
        if (!fl_waitdma((int)FLTMO_IO))
            return(fl_report_error(FLERR_IO_TMO, FALSE));

        /* If we read into a local buffer we need to copy it now to user space */
//DM: added PME conditional
       #if defined(PME)
        if (reading)
            ReadRealMem(buffer, lo_buf_prot, (n_todo << 9));
       #else
        if (use_dma_buff && reading)
            ReadRealMem(buffer, dma_buffer, (n_todo << 9));
       #endif // PME
#else
        for (i = 0; i < 10; i++)
            if ((ready = fl_ready())== FL_TOHOST)
                fl_read_data();
            else
                break;
        for (i = 0; i < b.n_to_send; i++)
        {
            if ((ready = fl_ready()) != FL_FRHOST)
            {
            do {
                fl_read_data();
                } while ((ready = fl_ready())== FL_TOHOST);
            }
            /* Write command bytes. On the last byte call the read routine
               so it can set up the last command byte and be ready to
               read the data without overruns */
            if (i < (b.n_to_send-1))
                fl_write_data(b.commands[i]);
            else
            {
                if (reading)
                    polled_read(buffer, n_todo<<9, b.commands[i]);
                else
                    polled_write(buffer, n_todo<<9, b.commands[i]);
            }
        }
        /* Out of dma mode */
        shadow_dig_out |= DORB_DMAEN;
        fl_write_dor(shadow_dig_out);
#endif /* USE_DMA */

        if (!fl_results_phase(&b))
            return(fl_report_error(FLERR_CHIP_HUNG, FALSE));

#if (USE_DMA)
            /* Check status registers. We will elaborate on this later */
        if (b.results[0] & (BIT7|BIT6))
            return(fl_report_error(FLERR_ABN_TERM, FALSE));

        /* Check the head/sector/track against what it should be */
        final_sec = (word) (sec + n_todo);
        final_cyl = cyl;
        final_head = head;

        if (final_sec > floppy[driveno].sectors_per_track)
        {
            final_head = 1;
            final_sec = (word) (final_sec - floppy[driveno].sectors_per_track);
        }

        if (final_sec < floppy[driveno].sectors_per_track)
            final_sec += (word)1;
        else if (final_sec == floppy[driveno].sectors_per_track)
        {
            final_sec = 1;
            if (final_head == 1)
            {
                final_cyl += (word)1;
                final_head = 0;
            }
            else
                final_head = 1;
        }

        if ( (b.results[3] != (byte) final_cyl)  ||
             (b.results[4] != (byte) final_head) ||
             (b.results[5] != (byte) final_sec) )
        {
            return(fl_report_error(FLERR_IO_SECTOR, FALSE));
        }
#else
        /* Check status registers. We will elaborate on this later */
        if (b.results[0] & (BIT7|BIT6))
        {
            if ((b.results[0]&(BIT7|BIT6)) == BIT6)
            {
                if (b.results[1] & BIT4)
                {
                    return(FALSE);
                }
                else if (b.results[1] & BIT7)
                {
                    goto ignore_eot;
                }
            }
            return(fl_report_error(FLERR_ABN_TERM, FALSE));
        }
ignore_eot:
        /* Check the head/sector/track against what it should be */
        final_sec = (word) (sec + n_todo);
        final_cyl = cyl;
        final_head = head;
/* NOTE: In nondma mode finals are all set */
        if ( (b.results[3] != (byte) final_cyl)  ||
             (b.results[4] != (byte) final_head) ||
             (b.results[5] != (byte) final_sec) )
        {
                return(fl_report_error(FLERR_IO_SECTOR, FALSE));
        }

#endif
         if (!count)
            break;

        /* Add n transfered to the sector.
           If we wrapped the track reset the sector pointer.
           This wrap will occur almost every time. When we have a dma 
           wrap condition we truncated the sector count and will not
           wrap
        */

        sec = (word) (sec + n_todo);
        if (sec >= floppy[driveno].sectors_per_track)
        {
            sec = 0;
            if (head)
            { 
                head = 0;
                cyl += (word)1;
            }
            else
                head = 1;
        }

        count = (word) (count - n_todo);
        buffer += (n_todo<<9);

        /* Read the rest of the blocks or to the end of track. Whichever is less */
        /* Note: sec will usually be 0. unless a dma segment wrap occured. */
        utemp = (word) (floppy[driveno].sectors_per_track - sec);
        if (count < utemp)
            n_todo = count;
        else
            n_todo = utemp;
    }

    return (TRUE);
}


/* floppy_format - Format a floppy disk.
* 
* Summary:
*
* BOOLEAN floppy_format(driveno, drivesize, interleave, callback())
*
*
* Inputs:
*   word driveno      - 0 or 1 = a: b:
*   int drivesize     - 360,1200,1440,720
*   int interleave    - interleave factor. (1 ==s no interleave gap)
*   void (*callback)()  - If non null this routine is called at each
*                         cylinder is formatted. The arguments are 
*                         cylinder number and highest cylinder. This
*                         may be used to print a progress summary.
*                         (see pcmkfs for a sample)
*
* Returns:
*   TRUE on success else FALSE.
*   
*   This routine formats every track on the drive. Before doing so it 
*   validates the interleave and returns if it is wrong. The interleave
*   must be either 1 or it must follow these two rules. 
*   It may not divide evenly into sectors/track and if sectors/track is an
*   even number interleave must be odd. If  sectors/track is an odd number
*   interleave must be even.
*
*   This routine is portable
*       
*/

BOOLEAN floppy_format(word driveno, int drivesize, int interleave, void (*callback)(int, int)) /*__fn__*/
{
COMMAND_BLOCK b;
int parmindex;
byte cylinder;
byte sector;
byte head;
int index;

//DM: added PME16 case
#if defined(PME16)
byte far *sec_info;
#else
byte *sec_info;
#endif

word utemp;
BLKBUFF *buf;
byte *parms_buffer;
#if (!USE_DMA)
int i;
int ready;
int residual;
#endif    

    if (!map_floppy_drive(&driveno))
        return(FALSE);

    if (!interleave)
        return(FALSE);

    buf = pc_scratch_blk();
     parms_buffer = buf->data;

    for (parmindex = 0; fl_devparms[parmindex].drive_size; parmindex++)
    {
        if ( (fl_devparms[parmindex].drive_size == drivesize) &&
            (floppy[driveno].drive_type == fl_devparms[parmindex].drive_type) )
            break;
    }
    if (!fl_devparms[parmindex].drive_size)
     {
          pc_free_buf(buf,TRUE);
        return(fl_report_error(FLERR_UNK_DRIVE, FALSE));
     }

    if ((interleave > 1))
    {
        /* Interleave can not be an even multiple of sec/per track */
        if ( (fl_devparms[parmindex].sectors_per_track%interleave == 0) ||
        /* Must be odd/even  or even/odd */
           ((fl_devparms[parmindex].sectors_per_track & 0x01) == (interleave & 0x01) ) )
              {
                     pc_free_buf(buf,TRUE);
                return(fl_report_error(FLERR_INVALID_INTERLEAVE, FALSE));
              }
    }

    /* load the floppy table from the device desc table. */
    fl_cp_parms(driveno, parmindex);

    fl_write_drr(floppy[driveno].data_rate);
    if (!fl_specify(driveno))
     {
         pc_free_buf(buf,TRUE);
        return(fl_report_error(FLERR_SPECIFY, FALSE));
     }

    fl_motor_on(driveno);
    if (!fl_recalibrate(driveno))
     {
          pc_free_buf(buf,TRUE);
        return(fl_report_error(FLERR_RECAL, FALSE));
     }

    for (cylinder = 0; cylinder < fl_devparms[parmindex].cylinders_per_disk; cylinder++)
    {
        /* If a callback is provided print running status */
        if (callback)
            callback((int)cylinder, (int)(fl_devparms[parmindex].cylinders_per_disk-1));

        fl_motor_on(driveno);
        for (head = 0; head < 2; head++)
        {
            utemp = cylinder;
            if (floppy[driveno].double_step)
                utemp <<= 1;
            if (!fl_seek(driveno, utemp, head))
                {
                     pc_free_buf(buf,TRUE);
                return(fl_report_error(FLERR_SEEK, FALSE));
                }
            index = 0;
            /* build of the sector IDs. Include interleave calculation */
            for (sector = 1; sector <= fl_devparms[parmindex].sectors_per_track; sector++)
            {
//DM: added PME conditional
               #if defined(PME)
                sec_info    = lo_buf_prot+(index*4);
               #else
                sec_info    = &parms_buffer[(index*4)];
               #endif

                *sec_info++ = cylinder;
                *sec_info++ = head;
                *sec_info++ = sector;
                *sec_info   = 0x02;         /* N = 2 for 512 byte sectors */
                /* These three line do the interleave calulation */
                index = (int)(index + interleave);
                if (index >= (int) fl_devparms[parmindex].sectors_per_track)
                    index = (int) (index - fl_devparms[parmindex].sectors_per_track);
            }

            b.n_to_send = 6;       
            b.n_to_get = 7;
            b.commands[0] = (byte) (MFMBIT|FL_FORMAT);
            b.commands[1] = (byte) ((head << 2)|driveno);
            b.commands[2] = (byte) 0x02;   /* bytes/sector */
            b.commands[3] = (byte) fl_devparms[parmindex].sectors_per_track;
            b.commands[4] = (byte) fl_devparms[parmindex].gpl_format;
            b.commands[5] = (byte) FORMAT_FILLER;
#if (USE_DMA)
            /* Set up to write sec_per_track * 4 bytes */
            /* Copy the format parameters to a real mode buffer */
//DM: added PME conditional
           #if defined(PME)
            if (!fl_dma_init((DMAPTYPE) lo_buf_real,(word)((fl_devparms[parmindex].sectors_per_track)<<2), FALSE))
           #else
            WriteRealMem(dma_buffer, parms_buffer, 512);
            if (!fl_dma_init((DMAPTYPE) dma_buffer,(word)((fl_devparms[parmindex].sectors_per_track)<<2), FALSE))
           #endif
                {
                     pc_free_buf(buf,TRUE);
                return(fl_report_error(FLERR_DMA, FALSE));
                }

            /* Clear any outstanding interrupt complete messages */
            OS_FLOPPY_SIGNAL_BIND(0);
            OS_FLOPPY_SIGNAL_CLEAR(0);

            fl_motor_on(driveno);

            if (!fl_command_phase(&b))
            {
                goto fmterr;
            }
            /* Wait for the io to complete */
            if (!fl_waitdma((int)FLTMO_FMTTRACK))
                goto fmterr;
#else
            shadow_dig_out &= ~DORB_DMAEN;
            fl_write_dor(shadow_dig_out);

            fl_motor_on(driveno);

            for (i = 0; i < 10; i++)
                if ((ready = fl_ready())== FL_TOHOST)
                    fl_read_data();
                else
                    break;
            for (i = 0; i < b.n_to_send; i++)
            {
                if ((ready = fl_ready()) != FL_FRHOST)
                {
                    shadow_dig_out |= DORB_DMAEN;
                    fl_write_dor(shadow_dig_out);
                          pc_free_buf(buf,TRUE);
                    return(fl_report_error(FLERR_CHIP_HUNG, FALSE));
                }

                /* Write command bytes. On the last byte call the read routine
                   so it can set up the last command byte and be ready to
                   read the data without overruns */
                if (i < (b.n_to_send-1))
                    fl_write_data(b.commands[i]);
                else
                    residual = polled_write(
                               (byte KS_FAR *) parms_buffer,
                               (word)((fl_devparms[parmindex].sectors_per_track)<<2)
                                , b.commands[i]);
                    if (residual)
                    {
#if (!defined(ERTFS_SA))
                       DEBUG_ERROR("Format failed resid", NOVAR, 0, 0);
#else
                        tm_printf("Format failed resid\n");
#endif
                       goto fmterr;
                    }
            }

            /* Out of dma mode */
            shadow_dig_out |= DORB_DMAEN;
            fl_write_dor(shadow_dig_out);
#endif

            if (!fl_results_phase(&b))
                goto fmterr;

            /* Check status register 0 for abnormal termination */
            if (b.results[0] & (BIT7|BIT6))
                goto fmterr;


        }
    }
     pc_free_buf(buf,TRUE);
    return(TRUE);

fmterr:
     pc_free_buf(buf,TRUE);
    return(fl_report_error(FLERR_FORMAT, FALSE));
}



/*  fl_controller_init - Initialize the floppy controller
* 
* summary
* BOOLEAN fl_controller_init()
*
*
* Inputs:
*
* Returns:
*   TRUE on success else FALSE.
*   
* This routine zeroes out our data structures (floppy[0,1]). Then calls
* the host specific initialization code fl_establish() (sets up vectors/
* watchdogs). Then it attempts to reset the controller. If all is succesful
* it returns TRUE. 
*
* Called by floppy_open()
*
*/

static BOOLEAN fl_controller_init()                                    /* __fn__ */
{
    selected_floppy = 0;
    pc_memfill(&floppy[0], sizeof(_FLOPPY), 0);
#if (N_FLOPPY_UNITS == 2)
    pc_memfill(&floppy[1], sizeof(_FLOPPY), 0);
#endif
    /* Initialize interrupt vectors, timer, motor timer etc */
#if (defined(ERTFS_SA))
    hook_floppy_interrupt(6);
#else
    ks_hook_interrupt(6, (PFVOID) 0, floppy_isr, (RTIPINTFN_POINTER) 0, 0);
#endif
    /* Clear any pending signals */
    OS_FLOPPY_SIGNAL_CLEAR(0);

    floppy[0].drive_type = os_floppy_type(0);
    floppy[0].media_type = (byte) DT_NONE;
#if (N_FLOPPY_UNITS == 2)
    floppy[1].drive_type = os_floppy_type(1);
    floppy[1].media_type = (byte) DT_NONE;
#endif
    return(fl_reset_controller());
}

/* Issue a reset through the digital output register and wait for 
   an interrupt. */
static BOOLEAN    fl_reset_controller()                                  /*__fn__*/
{
COMMAND_BLOCK b;

    /* Clear any outstanding interrupt complete messages */
    OS_FLOPPY_SIGNAL_BIND(0);
    OS_FLOPPY_SIGNAL_CLEAR(0);
    
     /* reset the floppy by toggling the reset line (BIT 3) */
    shadow_dig_out = 0;

    fl_write_dor(shadow_dig_out);
    /* Clear reset. Enable DMA and interrupts */
    shadow_dig_out |= (DORB_SRSTBAR|DORB_DMAEN);
    fl_write_dor(shadow_dig_out);

    /* Wait up to 5 seconds for the interrupt to occur.*/
    if (!fl_waitint((int)FLTMO_RESET))
    {
        return(fl_report_error(FLERR_RESET, FALSE));
    }
    /* Delay a little otherwise sense interrupt fails */
    ks_sleep((word)(FL_SPINUP));
    if (!fl_sense_interrupt(&b))
        return(fl_report_error(FLERR_RESET, FALSE));

    return(TRUE);
}

/* fl_claim - Claim the controller for IO to a drive
* 
* Summary:
*
* BOOLEAN fl_claim(driveno)
*
*
* Inputs:
*   word driveno      - 0 or 1 = a: b:
*
* Returns:
*   TRUE on success else FALSE.
*   
*   This routine is called by floppy_io each time it will do io to a drive.
*   if the drive is the current active drive it writes the data rate reg and 
*   returns. Otherwise the other drive will be accessed. If the medai type
*   has not been established this is done. The controller timing parameters
*   are specified and the data rate is set.
*       
*/

static BOOLEAN fl_claim(word driveno)                                  /*__fn__*/
{
    if (selected_floppy != (driveno+1))
    {
        selected_floppy = (word) (driveno+1);
        if (floppy[driveno].media_type == DT_NONE)
        {
            if (!fl_establish_media(driveno))
                return(FALSE);
        }
        else if (!fl_specify(driveno))
            return(fl_report_error(FLERR_SPECIFY, FALSE));
        selected_floppy = (word) (driveno+1);
    }
    fl_write_drr(floppy[driveno].data_rate);
    return(TRUE);
}

/* fl_establish_media - Vary the data rate and read until succesful
* 
* Summary:
*
* BOOLEAN fl_establish_media(driveno)
*
*
* Inputs:
*   word driveno      - 0 or 1 = a: b:
*
* Returns:
*   TRUE on success else FALSE.
*   
* For each possible media type for this drive type in the devparms table. 
* Set the data rate, recal ,seek and read sector ID information from the
* drive. If the read ID works return TRUE. If all possible media are exhausted
* return FALSE.
*
* NOTE: The floppy change line is cleared by the seek operations.
*/

BOOLEAN fl_establish_media(word driveno)                        /*__fn__*/
{
int i;
COMMAND_BLOCK b;

    /* Find the first drive description entry for the drive type */
    for (i = 0; fl_devparms[i].drive_type; i++)
    {
        if (fl_devparms[i].drive_type == floppy[driveno].drive_type)
            break;
    }
    /* Now scan through all drive descriptions for this drive type until
      we get get one we can read */
    while (fl_devparms[i].drive_type == floppy[driveno].drive_type)
    {
        /* Copy params from the drive table to the device */
        fl_cp_parms(driveno, i);
        /* Set the data rate */
        fl_write_drr(floppy[driveno].data_rate);
        if (fl_specify(driveno))
        {
            fl_motor_on(driveno);
            if (fl_recalibrate(driveno))
            {
                /* read sector markers. if we get a normal terminaton we're ok */
                fl_motor_on(driveno);
                /* See if we can read the sector ID field */
                if (fl_read_id(driveno, &b))
                {
                    if ((b.results[0] & (BIT6|BIT7)) == 0)
                    {
                        /* Now we seek to cyl 2 and back to zero. This will 
                           clear the change line if needed */
                        fl_motor_on(driveno);
                        if (!(fl_seek(driveno, 2, 0) && fl_seek(driveno, 0, 0)))
                            break;
                        else
                            return(TRUE);
                    }
                }
            }
        }
        i++;
    }
    floppy[driveno].media_type = DT_NONE;
    return(fl_report_error(FLERR_MEDIA, FALSE));
}

/*  fl_sense_interrupt - Issue a sense interrupt command
* 
* Summary:
*
* BOOLEAN fl_sense_interrupt(COMMAND_BLOCK *p)
*
*
* Inputs:
*   COMMAND_BLOCK *p - storage area. On return the results[0,1,2] will contain
*                      status registers 0,1,2
*
* Returns:
*   TRUE on success else FALSE.
*   
* This routine issues a sense interrupt command. It is called after
* seeks/recals and resets. The status registers are interpreted by
* the calling routine
*
*/

static BOOLEAN fl_sense_interrupt(COMMAND_BLOCK *p)                      /*__fn__*/
{
    p->n_to_send = 1;       
    p->n_to_get = 2;
    p->commands[0] = FL_SENSE_INTERRUPT;
    /* commands to the chip (always) */
    if (fl_command_phase(p))
        return(fl_results_phase(p));
    return(FALSE);
}

/*  fl_read_id - Read sector ID 
* 
* Summary:
*
* BOOLEAN fl_read_id(word driveno, COMMAND_BLOCK *p)
*
*
* Inputs:
*   word driveno      - 0 or 1 = a: b:
*   COMMAND_BLOCK *p - storage area. On return the results[0,1,N] will
*                      be valid.
*
* Returns:
*   TRUE on success else FALSE.
*   
* This routine is called by fl_establish_media. If the data rate is set
* right this routine should work. If it does work we know what the 
* installed media is. fl_establish_media checks the return codes in the
* status registers.
*
*/

static BOOLEAN fl_read_id(word driveno, COMMAND_BLOCK *p)              /*__fn__*/
{
    p->n_to_send = 2;       
    p->n_to_get = 7;
    p->commands[0] = MFMBIT|FL_READID;
    p->commands[1] = (byte) driveno; 

    /* Clear any outstanding interrupt complete messages */
    OS_FLOPPY_SIGNAL_BIND(0);
    OS_FLOPPY_SIGNAL_CLEAR(0);

    /* commands to the chip (always) */
    if (fl_command_phase(p))
    {
        if (fl_waitint((int)FLTMO_READID))
            return(fl_results_phase(p));
    }

    return(FALSE);
}

/*  fl_seek - Seek to cylinder/head
* 
* Summary:
* BOOLEAN fl_seek(word driveno, word cyl, word head)
*
*
* Inputs:
*   word driveno      - 0 or 1 = a: b:
*   word cyl
*   word head
*
* Returns:
*   TRUE on success else FALSE.
*   
* This routine issues a seek waits for an interupt and then checks
* the status by issueing a sense interupt command. If all went
* well it returns TRUE.
*
*/

static BOOLEAN fl_seek(word driveno, word cyl, word head)          /*__fn__*/
{
COMMAND_BLOCK b;

//AM: Only seek if moving to different track.  In that case, recalibrate.
//AM: You may speed up floppy by removing the recalibrate call which was inserted
//AM: to remedy problems with certain floppy controllers.  
#if (0)
// Removed because it was causing problems
   if ((cyl == floppy[driveno].last_cyl) && (head == floppy[driveno].last_head))
      return(TRUE);
   fl_recalibrate(driveno);
#endif
    
    b.n_to_send = 3;       
    b.n_to_get = 0;
    b.commands[0] = FL_SEEK;
    b.commands[1] = (byte) ((head<<2)| ((byte) driveno));
    b.commands[2] = (byte) cyl;

    /* Clear any outstanding interrupt complete messages */
    OS_FLOPPY_SIGNAL_BIND(0);
    OS_FLOPPY_SIGNAL_CLEAR(0);

    if (fl_command_phase(&b))
    {
        if (fl_waitint((int)FLTMO_SEEK))
        {
            if (fl_sense_interrupt(&b))
            {
                /* Should have BIT5 (seek end == 1) and bits 6 & 7 == 0 
                   the cylinder should be the same as passed in */           
                if ( ((b.results[0] & (BIT5|BIT6|BIT7)) == BIT5) &&
                     (b.results[1] == (byte) cyl) )
                     {
                     //AM: save information for last successful seek so will know
                     //AM: to recalibrate if seeking new cylinder/head.
                     floppy[driveno].last_cyl = (byte)cyl;     
                     floppy[driveno].last_head = (byte)head;
                     return(TRUE);
                     }
            }
        }
    }

    return(FALSE);
}

/*  fl_recalibrate - Seek to cylinder 0, clear 765's internal PCN register
* 
* Summary:
* BOOLEAN fl_reclaibrate(word driveno)
*
*
* Inputs:
*   word driveno      - 0 or 1 = a: b:
*
* Returns:
*   TRUE on success else FALSE.
*   
* This routine issues a recal, waits for an interupt and then checks
* the status by issueing a sense interupt command. If all went
* well it returns TRUE.
*
*/

static BOOLEAN fl_recalibrate(word driveno)                           /*__fn__*/
{
COMMAND_BLOCK b;
int i;
byte status_0;

    floppy[driveno].last_cyl = 0;      //AM: clear saved sector.
    floppy[driveno].last_head = 0;

    for (i = 0; i < 2; i++)
    {
        b.n_to_send = 2;       
        b.n_to_get = 0;
        b.commands[0] = FL_RECALIBRATE;
        b.commands[1] = (byte) driveno;

        /* Clear any outstanding interrupt complete messages */
        OS_FLOPPY_SIGNAL_BIND(0);
        OS_FLOPPY_SIGNAL_CLEAR(0);

        if (fl_command_phase(&b))
        {
            if (fl_waitint((int)FLTMO_RECAL))
            {
                if (fl_sense_interrupt(&b))
                {
                    status_0 = b.results[0];
                    if (status_0 & BIT4)        /* Missed track 0 on recal */
                    {
                        continue;
                    }
                    if (!(status_0 & BIT5))
                        continue;
                    if (status_0 & (BIT6|BIT7)) /* Not normal termination */
                        continue;
                    if (b.results[1])      /* PCN Should be 0 */
                        continue;
                    return(TRUE);
                }
            }
        }
    }
    return(FALSE);
}


/*  fl_specify - Issue a specify command to the drive
* 
* Summary:
* BOOLEAN fl_specify(word driveno)
*
*
* Inputs:
*   word driveno      - 0 or 1 = a: b:
*
* Returns:
*   TRUE on success else FALSE.
*   
* This routine issues a specify command for the drive to the controller
* this process sets the head load/unload delays. The delay values come
* from the _floppy[] structure which was copied from the devtable.
*
*/

static BOOLEAN fl_specify(word driveno)                          /*__fn__*/
{
COMMAND_BLOCK b;

    b.n_to_send = 3;       
    b.n_to_get = 0;
    b.commands[0] = FL_SPECIFY;
    b.commands[1] = floppy[driveno].specify_1;
    b.commands[2] = floppy[driveno].specify_2;

    if (fl_command_phase(&b))
        return(TRUE);
    else
        return(FALSE);
}

/* This is a callback that allows the floppy to shut the motor off */
void fl_motor_off(void)                                      /*__fn__*/
{
    if (shut_mo_off_in && !(--shut_mo_off_in))
    {
        shadow_dig_out &= ~(DORB_DSEL|DORB_MOEN2|DORB_MOEN1); 
        fl_write_dor(shadow_dig_out);
    }
}

static void fl_motor_on(word driveno)                               /*__fn__*/
{
BOOLEAN must_sleep;
#if (defined(ERTFS_SA))
    shut_bios_timer_off();
#else
#if (defined(__BORLANDC__) || defined(_MSC_VER) || __WATCOMC__)
#if (!IS_MS_PM && !IS_BCC_PM && !IS_WC_PM )
/* This is for PC hosted environments... */
static PFBYTE bios_motor_timer = 0;
    if (!bios_motor_timer)
    {
        bios_motor_timer = (PFBYTE) (MK_FP(0x40, 0x40));
    }
    *bios_motor_timer = 0xff;
#endif
#endif
#endif


    /* rearm the motor timeout daemon for 3 seconds. Do this first so we are
       sure that the daemon won't shut off the motors while we are in here */

    shut_mo_off_in = MOTOR_TIMEOUT;
    must_sleep = FALSE;
    if (driveno==1)
    {
        /* Turn on motor 2 and off motor 1 */
        if (!(shadow_dig_out & DORB_MOEN2))
        {
            shadow_dig_out |= DORB_DSEL|DORB_MOEN2;
            shadow_dig_out &= ~DORB_MOEN1;
            must_sleep = TRUE;
        }
    }
    else
    {
        /* Turn on motor 1 and off motor 2 */
        if (!(shadow_dig_out & DORB_MOEN1))
        {
            shadow_dig_out |= DORB_MOEN1;
            shadow_dig_out &= ~(DORB_DSEL|DORB_MOEN2);
            must_sleep = TRUE;
        }
    }
    fl_write_dor(shadow_dig_out);
    if (must_sleep)
    {
        /* Wait for the motor to come up to speed */
        ks_sleep((word)(FL_SPINUP));

        /* Set the daemon again (3 seconds) */
        shut_mo_off_in = MOTOR_TIMEOUT;
    }
}


/*  Send command phase info to the floppy chip */
static BOOLEAN  fl_command_phase(COMMAND_BLOCK *p)                      /*__fn__*/
{
int  i;
int ready;

    /* If the floppy is in the results phase clear it */
    for (i = 0; i < 10; i++)
    {
        ready = fl_ready();
        if (ready == FL_TOHOST)
            fl_read_data();
        else
            break;
    }
    for (i = 0; i < p->n_to_send; i++)
    {
        if (ready != FL_FRHOST)
            return(FALSE);
        fl_write_data(p->commands[i]);
        ready = fl_ready();
    }
    return(TRUE);
}

/*  Get results phase info from the floppy chip Return TRUE if results match expected */
static BOOLEAN  fl_results_phase(COMMAND_BLOCK *p)                       /*__fn__*/
{
int  i;
 
    p->n_gotten = 0;
    for (i = 0; i < p->n_to_get; i++)
    {
        if (fl_ready() != FL_TOHOST)
            return(FALSE);
        p->results[i] = fl_read_data();
    }
    p->n_gotten = p->n_to_get;
    return(TRUE);
}


/* Check the master status register. Return FL_TOHOST if the chip has data for
   the CPU, FL_FRHOST if it expects data, 0 IF The chip doesn't assert RQM */
static int fl_ready()                                              /*__fn__*/
{
byte main_status_register; /* Master status register */
int timeout;
int i;

    timeout = 32000;
/* Check the master status register for RQM. */
    main_status_register = 0;
    while (!(main_status_register & BIT7))
    {
        if (!timeout--)
        { 
            return(0);
        }

        main_status_register = fl_read_msr();
        if (!(main_status_register & BIT7))
        {
            /* Sleep at least 25 uSeconds after reading MSR */
            for (i = 0; i < 25; i++) io_delay();
        }
    }

    /* If bit 6 is high the chip will send data to the CPU. */
    if (main_status_register & BIT6)
        return(FL_TOHOST);
    else
        return(FL_FRHOST);
}

/* Check the floppy disk change line. Return TRUE if the line has changed */
/* Note: We use change_checked[] to test if we just came up. Need to do 
   this because change is false at first but we still need to repower */
BOOLEAN fl_change_line(word driveno)                            /*__fn__*/
{
    fl_motor_on(driveno);
    if (fl_read_drr() & BIT7)
    {
        change_checked[driveno] = TRUE;
        return(TRUE);
    }
    else
    {
        if (!change_checked[driveno])
        {
            change_checked[driveno] = TRUE;
            return(TRUE);
        }
        else
        {
            change_checked[driveno] = TRUE;
            return(FALSE);
        }
    }
}

/* copy values from the parameter table to the floppy structure */
static void fl_cp_parms(word driveno, int parmindex)                /*__fn__*/
{
    floppy[driveno].drive_type = fl_devparms[parmindex].drive_type;
    floppy[driveno].media_type = fl_devparms[parmindex].media_type;
    floppy[driveno].specify_1 =  fl_devparms[parmindex].specify_1;
    floppy[driveno].specify_2 =  fl_devparms[parmindex].specify_2;
    floppy[driveno].data_rate =  fl_devparms[parmindex].data_rate;
    floppy[driveno].sectors_per_track = fl_devparms[parmindex].sectors_per_track;
    floppy[driveno].sectors_per_cyl = (byte) (2 * fl_devparms[parmindex].sectors_per_track);
    floppy[driveno].cylinders_per_disk = fl_devparms[parmindex].cylinders_per_disk;
    floppy[driveno].gpl_read = fl_devparms[parmindex].gpl_read;
    if ((fl_devparms[parmindex].drive_type == DT_12)&&( fl_devparms[parmindex].media_type == DT_360))
        floppy[driveno].double_step = TRUE;
    else
        floppy[driveno].double_step = FALSE;
}


/*
* Name:
*    fl_waitint() - Wait for a floppy interrupt. If one doesn't come. Fail.
*
* Summary:
*   fl_waitint(int ticks)
*
* Inputs:
*   ticks - Number of ticks to wait for the interrupt to occur.
*
*  
* Returns:
*   TRUE if the interrupt occured, FALSE if it timed out
* 
* Description:
*   This function is called when the driver is waiting for an interrupt from the
*   controller. On entry the controller interrupt is masked off. This routine must
*   turn the interrupt on and then wait for the the interrupt service routine to
*   occur. 
*
* Porting considerations:
*
* In the reference port we enter a loop and wait for either the floppy interrupt
* to occur or for the tick count to occur. In a real time kernel you would 
* probably wait on a event channel with a timeout that will be signaled by
* the floppy interrupt service routine or time out
*
*/

static BOOLEAN fl_waitint(int ticks)                                     /*__fn__*/
{
    /* Wait for an interrupt or timeout */
#if (defined(ERTFS_SA))
    return (ks_test_floppy_signal(ticks));
#else
    return(OS_FLOPPY_SIGNAL_TEST(0, ticks));
#endif
}

/*
* Name:
*    fl_report_error()                Report and clear an error
*
* Summary:
*    BOOLEAN fl_report_error(int error, BOOLEAN return_me)
*
* Inputs:
*   error       - Error number
*   return_me   - This is returned
* Returns:
*   return_me
* 
* Description:
*   This routine reports and clears errors. The table of error strings and
*   the printing of the errors is optional. Clearing the error consists of
*   reseting the controller and clearing the known media type. When IO is 
*   is resumed the media type will be re-established. 
*  
* Porting considerations:
*
*/

char * fl_errors[] = {
/* 0 */ "",
/* FLERR_ABN_TERM */            "Abnormal Termination Error",
/* FLERR_CHIP_HUNG */           "Floppy controller not responding",
/* FLERR_DMA */                 "Dma Error",
/* FLERR_FORMAT */              "Error during format",
/* FLERR_INVALID_INTERLEAVE */  "Invalid Interleave For Media Type",
/* FLERR_IO_SECTOR */           "Sector Not Found",
/* FLERR_IO_TMO */              "Time out",
/* FLERR_MEDIA */               "Can't determine Media",
/* FLERR_RECAL */               "Error During Recal",
/* FLERR_RESET */               "Error resetting drive",
/* FLERR_SEEK */                "Error during seek",
/* FLERR_SPECIFY */             "Error during specify",
/* FLERR_UNK_DRIVE */           "Unknown Drive type"
};

static BOOLEAN fl_report_error(int error, BOOLEAN return_me)      /*__fn__*/
{
    switch(error)
    {
    case FLERR_ABN_TERM:
    case FLERR_CHIP_HUNG:
    case FLERR_DMA:
    case FLERR_FORMAT:
    case FLERR_IO_SECTOR:
    case FLERR_IO_TMO:
    case FLERR_MEDIA:
    case FLERR_RECAL:
    case FLERR_SEEK:
    case FLERR_SPECIFY:
         floppy[0].media_type = (byte) DT_NONE;
#if (N_FLOPPY_UNITS == 2)
         floppy[1].media_type = (byte) DT_NONE;
#endif
         fl_reset_controller();
//         break;
    case FLERR_RESET:
    case FLERR_INVALID_INTERLEAVE:
    case FLERR_UNK_DRIVE:
    case FLERR_EXEC_EST:
#if (!defined(ERTFS_SA))
         DEBUG_ERROR(fl_errors[error], NOVAR, 0 , 0);
#else
        tm_printf_2("%s\n", fl_errors[error]);
#endif
        break;
    default:
#if (!defined(ERTFS_SA))
         DEBUG_ERROR("Unspecified floppy error", NOVAR, 0 , 0);
#else
        tm_printf("Unspecified floppy error");
#endif
        break;
    }
    return(return_me);
}

#if (USE_DMA)

/*
* Name:
*    fl_waitdma() - Wait for a dma transfer to complete
*
* Summary:
*   fl_waitdma(int ticks)
*
* Inputs:
*   ticks - Fail if more than ticks elapses
*
*  
* Returns:
*   TRUE if the dma transfer was sucessful.
* 
* Description:
*   This function is called when the driver is waiting for a dma transfer to
*   complete. The transfer was set up by fl_dma_setup().
*
*   This routine calls pc_wait_int(ticks) for the floppy to interrupt 
*   and then verifies that the dma channel has reach terminal count.
*   need to do is wait for the floppy interrupt. We seperated the two 
*
*   Note: In a system using programmed transfer the transfer loop 
*   would go inside here. The addresses and could would come from 
*   fl_dma_init().
*
*/

/* DMA registers */
#define STATUS_REGISTER     0x08
#define MASK_REGISTER       0x0a
#define MODE_REGISTER       0x0b
#define FLIPFLOP_REGISTER   0x0c
#define BANK_REGISTER       0x81

/* Channel 2 register bank */
#define ADDRESS_REGISTER    0x04
#define int_REGISTER       0x05

static BOOLEAN fl_waitdma(int ticks)                                     /*__fn__*/
{
byte status;
    if (fl_waitint(ticks))
    {
        /*      Check terminal count flag  */
        status = (byte) INBYTE(STATUS_REGISTER);
        if (status & BIT2)
        {
            return(TRUE);
        }
        else 
        {
            return(FALSE);
        }
    }
    return(FALSE);
}

/*
* Name:
*    fl_dma_init() - Initialize a dma transfer
*
* Summary:
*    BOOLEAN fl_dma_init(DMAPTYPE in_address, word length, BOOLEAN reading)
*
* Inputs:
*   in_address - Address to transfer data to/from
*   length     - Length in bytes to transfer
*   reading    - If TRUE, floppy to memory, else mem to floppy
* Returns:
*   TRUE if the setup was successful. FALSE on a boundary wrap.
* 
* Description:
*   This function is called to set up a dma transfer. 
*
* Porting instructions:
*   This routine should be ported to support your dma controller. If you are
*   using programmed IO the input values should be stored away for use by
*   the transfer routine in fl_waitdma()
*/

dword kvtodma(DMAPTYPE in_address)
{
dword laddress;
#if (FLAT_ADDRESSING || IS_MS_PM || IS_BCC_PM || IS_WC_PM || IS_HC_PM) 
    laddress = (dword) in_address;
#else
    laddress = (dword) POINTER_SEGMENT(in_address);
    laddress <<= 4;
    laddress += (dword) POINTER_OFFSET(in_address);
#endif
    return(laddress);
}

static BOOLEAN fl_dma_init(DMAPTYPE in_address, word length, BOOLEAN reading) /*__fn__*/
{
byte dma_page;
byte addr_low;
byte addr_high;
dword laddress;
word *p;
byte mode;


    length -= (word)1;
    laddress = kvtodma(in_address);


    p = (word *) &laddress;
//    dma_page = (byte) (*(p+1) & 0xf);
    dma_page = (byte) (*(p+1) & 0xff);
    addr_high = (byte) ((*p) >> 8);
    addr_low = (byte) ((*p) & 0xff);

    /* Convert from generic xfer request to dma processor specific */
    if (reading)
        mode = 0x46;        /* SINGLE MODE, READ, CHANNEL 2 */
    else
        mode = 0x4a;        /* SINGLE MODE, WRITE, CHANNEL 2 */


    ks_disable();
    OUTBYTE(MASK_REGISTER,BIT2|0x02);  /* disable channel 2 */
    ks_enable();

    OUTBYTE(MODE_REGISTER,mode);

    /* Write the bank switch register */ 
    OUTBYTE(BANK_REGISTER,dma_page);
    /* Write the address */ 
    OUTBYTE(FLIPFLOP_REGISTER,0x00);  /* clear flfl before writing address */
    /* Write the address. low byte high byte */
    OUTBYTE(ADDRESS_REGISTER,addr_low);
    OUTBYTE(ADDRESS_REGISTER,addr_high);

    /* Write the length. low byte high byte */
    OUTBYTE(FLIPFLOP_REGISTER,0x00);  /* clear flfl before writing count */
    OUTBYTE(int_REGISTER, (byte) (length & 0xff));
    OUTBYTE(int_REGISTER, (byte) (length >> 8));
    OUTBYTE(MASK_REGISTER,0x02);  /* re-enable channel 2 */
    return (TRUE);
}

//DM: added conditional to comment out if !PME
#if !defined(PME)
/*
* Name:
*    fl_dma_chk() -           Returns the number of blocks beyond the current
*                               addesss in the address's dma page
* Summary:
*   word fl_dma_chk(byte far *in_address)
*   
*
* Inputs:
*   in_address - Address to check
*
*  
* Returns:
*   The number of blocks beyond the current in the dma page.
* 
* Description:
*   This function is called when the driver is preparing for a dma transfer.
*   It returns the number of blocks left in the page beyond the current
*   address.
*
*/

static word fl_dma_chk(DMAPTYPE in_address)                    /*__fn__*/
{
word utemp;
dword laddress;

    laddress = kvtodma(in_address);
    utemp = (word) (laddress & 0xffff);

    if (utemp == 0)
        return(128);
    else
    {
        /* bytes between here and the top */
        utemp = (word) (0xffff - utemp);
        utemp += (word)1;
        return((word)(utemp >> 9));
    }
}
#endif // PME
#endif // USE_DMA

/* Register access functions -
*
*   The following functions access the the 37c65 floppy disk registers
*   We segregated these into simple routines to make it easier on NON-AT
*   systems.
*
*
*/
/* Write data rate register */
static void  fl_write_drr(byte value)                             /*__fn__*/
{
    OUTBYTE(0x3f7, value);
}
/* Read data rate register */
static byte fl_read_drr()                                           /*__fn__*/
{
    return((byte) INBYTE(0x3f7));
}
/* Write to digital output register */
static void  fl_write_dor(byte value)                             /*__fn__*/
{
    OUTBYTE(0x3f2, value);
}
/* Write to data register */
static void  fl_write_data(byte value)                             /*__fn__*/
{
    OUTBYTE(0x3f5, value);
}
/* Read data register */
static byte fl_read_data()                                        /*__fn__*/
{
    return((byte) INBYTE(0x3f5));
}
/* Read master status register */
static byte fl_read_msr()                                        /*__fn__*/
{
    return((byte) INBYTE(0x3f4));
}


int ph_first_floppy(void)
{
    return(0);  /* This can't happen */
}
int ph_last_floppy(void)
{
    return(0); 
}
BOOLEAN map_floppy_drive(word *pdriveno)
{
int fl;
    fl = (int) *pdriveno;
    
    if (fl > ph_last_floppy() || fl < ph_first_floppy())
        return(FALSE);
    else
    {
        *pdriveno = (word) (fl - ph_first_floppy());
        return(TRUE);
    }
}


#if (!USE_DMA)

int polled_read(byte KS_FAR *buffer, word n, byte cmd)
{
unsigned int timeout2;
word seg_1,offs;

timeout2 = 10;
seg_1 = FP_SEG(buffer);
offs = FP_OFF(buffer);

#if (GNU)
/*  Comment out this code so it doesn't make gcc choke.
We could do this with conditional #includes, but GNU preprocessor
chokes anyway
#endif   
#if (EBSENV)   // This commented stuff gets noticed by ifstrip.
*/             // NOTE: These hacks do NOT allow us to build RTFS
#endif         // in our environment under GNU.         -Ansel.
__asm
{
    cli             ; disable interrupts
    mov dx, 3f5h    ; send cmd to the data port to complete the command block
    mov al, cmd
    out dx, al      ; command now send
    push di         ; di register needs to be saved under C environment
    mov ax, seg_1   ; es is segment of destination buffer
    mov es, ax      ; 
    mov di, offs    ; di is offset of destination

    mov cx, n       ; # bytes to transfer. cx is decremented by loop instruction

more:
    mov dx, 3f4h    ; dx contains main status register address
    mov bx,0        ; bx is 0. we'll timeout when it counts backwords to zero 
                    ; again
poll:
    dec bx           ; note: zero-- ==s 0xffff 
    jnz check        ; no timeout. chech the msr for xfer conditions
    mov ax, timeout2 ; we hit 0. decrement the second level timeout counter
    dec ax           ;
    jz  done         ; if 2nd level counter hit zero bail
    mov timeout2, ax ; save the decremented second level timer
    mov bx,0         ; reset the first level timer
check:
    in al, dx        ; read the main status refgister
                     ; test bits in the main status register
    test al, 10h     ; if not BUSY the command hasn't started
    jz poll
    test al, 80h     ; if not RQM it's not ready for io 
    jz poll
    test al, 40h     ; if not DIO it isn't in to host mode (probably hosed)
    jz poll
    test al, 20h     ; if not NDMA it isn't in ndam mode (definately hosed)
    jz done
                     ; If we get here we're ok. read the data
    mov dx, 3f5h     ; address of data port
    in al, dx        ; data to al

    mov es:[di], al  ; al to the destination buffer
    inc di           ; update the buffer
    loop more        ; decrement cx. if non zero go to more
done:
    mov n, cx        ; move cx to n so we can return it. It should be zero. 
                     ; otherwise it is a residual count indicating we broke
                     ; out early
    pop di           ; restore the di register for the c environment
    sti
}
#if (EBSENV)   // Please see the notice at the top of this assembly code.
/*             
#endif         
#if (GNU)
*/
#endif         
return(n);
}


int polled_write(byte KS_FAR *buffer, word n, byte cmd)
{
unsigned int timeout2;
word seg_1,offs;

timeout2 = 10;
seg_1 = FP_SEG(buffer);
offs = FP_OFF(buffer);

#if (GNU)
/*  Comment out this code so it doesn't make gcc choke.
We could do this with conditional #includes, but that GNU preprocessor
still chokes on it
#endif  
#if (EBSENV)   // This commented stuff gets noticed by ifstrip.
*/             // NOTE: These hacks do NOT allow us to build RTFS
#endif         // in our environment under GNU.         -Ansel.
__asm
{
    cli             ; disable interrupts
    mov dx, 3f5h    ; send cmd to the data port to complete the command block
    mov al, cmd
    out dx, al      ; command now send
    push si         ; si register needs to be saved under C environment
    mov ax, seg_1   ; es is segment of source buffer
    mov es, ax      ; 
    mov si, offs    ; si is offset of source

    mov cx, n       ; # bytes to transfer. cx is decremented by loop instruction

more:
    mov dx, 3f4h    ; dx contains main status register address
    mov bx,0        ; bx is 0. we'll timeout when it counts backwords to zero 
                    ; again
poll:
    dec bx           ; note: zero-- ==s 0xffff 
    jnz check        ; no timeout. chech the msr for xfer conditions
    mov ax, timeout2 ; we hit 0. decrement the second level timeout counter
    dec ax           ;
    jz  done         ; if 2nd level counter hit zero bail
    mov timeout2, ax ; save the decremented second level timer
    mov bx,0         ; reset the first level timer
check:
    in al, dx        ; read the main status refgister
                     ; test bits in the main status register
    test al, 10h     ; if not BUSY the command hasn't started
    jz poll
    test al, 80h     ; if not RQM it's not ready for io 
    jz poll
    test al, 40h     ; if DIO it isn't in from host mode (probably hosed)
    jnz poll
    test al, 20h     ; if not NDMA it isn't in ndam mode (definately hosed)
    jz done
                     ; If we get here we're ok. write the data

    mov al, es:[si]  ; source buffer to al
    inc si           ; update the buffer
    mov dx, 3f5h     ; address of data port
    out dx, al      ; command now send

    loop more        ; decrement cx. if non zero go to more
done:
    mov n, cx        ; move cx to n so we can return it. It should be zero. 
                     ; otherwise it is a residual count indicating we broke
                     ; out early
    pop di           ; restore the di register for the c environment
    sti
}
#if (EBSENV)   // Please see the notice at the top of this assembly code.
/*             
#endif         
#if (GNU)
*/
#endif         
return(n);
}

#endif  /* (!USE_DMA) */

#endif

#else
static unsigned char dummy = 0;
#endif /*FAT_SUPPORT*/


