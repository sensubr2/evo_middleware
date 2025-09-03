#ifndef _RESET_H_
#define    _RESET_H_

/*************************************************************************
**     Broadcom Corp. Confidential
**     Copyright 1999, 2001 Broadcom Corp.  All Rights Reserved.
**
**  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
**  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
**  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
**
**    File:             reset.h
**    Description:    low level board dependent startup code
**    Created:          sjeck
**
**    REVISION:
**
***************************************************************************/

/* JPF Use Tab = 4spaces for pretty formatting */

/***********************************************************************
 * romReserved -     Handle a jump to an unknown vector
 ***********************************************************************/
void romReserved (void);

/***********************************************************************
 * romExcHandle - rom based exception/interrupt handler
 * This routine is invoked on an exception or interrupt while
 * the status register is using the bootstrap exception vectors.
 * It saves a state frame to a known uncached location so someone
 * can examine the data.  It also displays a summary of the
 * error.
 **********************************************************************/
void romExcHandle(void);

/******************************************************************
 * led_init() : write them to the led
 ******************************************************************/
void led_init(void);

/******************************************************************
 * led_out(led1,led2,led3,led4) : write them to the led
 ******************************************************************/
void led_out(int led1, int led2, int led3, int led4);

/************************************************************************
 *     InitSdram: Initializes the Sdram for proper operation            *
 *                                                                      *
 *      SYNTAX: void  InitSdram(void);                                  *
 *     RETURNS:                                                         *
 *  Note:  We must be running UnCached before executing this routine    *
 *         for delay purposes                                           *
 ************************************************************************/
void InitSdram(void);

/************************************************************************
 *     InitEbi: Initializes the EBI for proper chip-select operation    *
 *                                                                      *
 *      SYNTAX: void  InitEbi(void);                                    *
 *     RETURNS:                                                         *
 *                                                                      *
 *     Configuration                                                    *
 *       CS[0] - Boot Rom    @ 1fc0_0000  BASE_ADDR must already be set *
 *                                        because we have boot from rom *
 *       CS[1] - Sram        @ 0020_0000                                *
 *       CS[2] - Unused      Reserved for BCM3300                       *
 *       CS[3] - Mailbox     @ fffe_4000                                *
 *       CS[4] - Unused                                                 *
 *       CS[5] - Unused                                                 *
 *       CS[6] - Unused                                                 *
 *       CS[7] - Unused                                                 *
 *                                                                      *
 ************************************************************************/
void InitEbi(void);

/************************************************************************
 * initserial:  Initialize Serial Port to 115200,N,8,1                  *
 *                                                                      *
 *      Syntax: initserial(void)                                        *
 *        Note:                                                         *
 ************************************************************************/
void initserial(void);

/************************************************************************
 * _writeasm: Write character to Serial Port                            *
 *                                                                      *
 *  Syntax: _writeasm (char)                                            *
 *  Note:                                                               *
 ************************************************************************/
void _writeasm(char ch);

/************************************************************************
 * _writegpio: Write character to Gpio Port                             *
 *                                                                      *
 * Syntax: _writegpio(uint16)                                           *
 ************************************************************************/
void _writegpio(unsigned short ch);

/************************************************************************
 * _writeasm2: Write character to Serial Port                           *
 *                                                                      *
 *    Syntax: _writeasm (char)                                          *
 *      Note:                                                           *
 ************************************************************************/
void _writeasm2(char ch);

/************************************************************************
 *     ReadPRid: Read the PRid (Processor Version Register)             *
 *                                                                      *
 *      SYNTAX: unsigned long ReadPRid(void);                           *
 *     RETURNS: PRid value                                              *
 *                                                                      *
 ************************************************************************/
unsigned long ReadPRid(void);

/***********************************************************************
 *    ReadSR : Read the SR (Status Register)                           *
 *                                                                     *
 *     SYNTAX: unsigned long ReadSR(void);                             *
 *    RETURNS: SR value                                                *
 *                                                                     *
 ***********************************************************************/
unsigned long ReadSR(void);
 
/***********************************************************************
 *    SetSR  : Set the SR (Status Register)                            *
 *                                                                     *
 *     SYNTAX: unsigned long SetSR(unsigned long);                    *
 *    RETURNS: SR value                                                *
 *                                                                     *
 ***********************************************************************/
unsigned long SetSR(unsigned long);
 
/***********************************************************************
 *    ReadEPC: Read the EPC register (Exception Program Counter)       *
 *                                                                     *
 *     SYNTAX: unsigned long ReadEPC(void);                            *
 *    RETURNS: EPC value                                               *
 *                                                                     *
 ***********************************************************************/
unsigned long ReadEPC(void);
 
/***********************************************************************
 *    ReadCONFIG: Read the EPC register (Exception Program Counter)    *
 *                                                                     *
 *     SYNTAX: unsigned long ReadCONFIG(void);                         *
 *    RETURNS: Config register contents                                *
 *                                                                     *
 ***********************************************************************/
unsigned long ReadCONFIG(void);
 
/***********************************************************************
 *    ReadCAUSE: Read the CPU Cause register                           *
 *                                                                     *
 *     SYNTAX: unsigned long ReadCAUSE(void);                          *
 *    RETURNS: Cause register contents                                 *
 *                                                                     *
 ***********************************************************************/
unsigned long ReadCAUSE(void);

/***********************************************************************
 *    ReadSTATUS: Read the CPU STATUS register                         *
 *                                                                     *
 *     SYNTAX: unsigned long ReadSTATUS(void);                         *
 *    RETURNS: Status register contents                                *
 *                                                                     *
 ***********************************************************************/
unsigned long ReadSTATUS(void);

/***********************************************************************
 *    ReadPROCCONFIG: Read the Processor Configuration Register        *
 *                                                                     *
 *     SYNTAX: unsigned long ReadCONFIG(void);                         *
 *    RETURNS: Config register contents                                *
 *                                                                     *
 ***********************************************************************/
unsigned long ReadCONFIG(void);
 
/***********************************************************************
 *    ReadBadVaddr: Read the BadVaddr register (Fault Address )        *
 *                                                                     *
 *     SYNTAX: unsigned long ReadBadVaddr(void);                       *
 *    RETURNS: BadVaddr value                                          *
 *                                                                     *
 ***********************************************************************/
unsigned long ReadBadVaddr(void);

/***********************************************************************
 *    ReadMEMORY: Read memory at the location specified by a0          *
 *                                                                     *
 *     SYNTAX: unsigned long ReadMEMORY(address);                      *
 *                                                                     *
 ***********************************************************************/
unsigned long ReadMEMORY(unsigned long address);
 
/***********************************************************************
 *   writeMEMORY: write memory at the location specified by a0 by      *
 *                writing and reading value in a1                      *
 *                                                                     *
 *     SYNTAX: unsigned long writeMEMORY(address,value);               *
 *                                                                     *
 ***********************************************************************/
unsigned long writeMEMORY(unsigned long address, unsigned long value);

/***********************************************************************
 ***********************************************************************/
void sbdberrenb(void);
unsigned long sbdberrcnt(void);
void wbflush(void);
void mips_wbflush(void);
void mips_cycle(unsigned long);    /* ? */

void mips_clean_cache(void);
void mips_clean_dcache(unsigned long addr, int nbytes);
void r3k_dclean(void);

void noCacheExe(void);

/*******************************************************
 *  void InstallVector(unsigned long offset,unsigned long isr_addr);
 *******************************************************/
void InstallVector(unsigned long offset,unsigned long isr_addr);

/********************************************************    
 * void WriteCpuCount(long count)
 *
 * Write the value to the MIPS counter register
 ********************************************************/
void WriteCpuCount(long count);
/********************************************************    
 * long ReadCpuCount(void)
 *
 * Return the counter register inside the cpu
 ********************************************************/
long ReadCpuCount(void);

/*************************************************************
*  sbrk(size)
*    returns a pointer to a block of memory of the requested size.
*    Returns zero if heap overflow is detected. Heap overflow occurs
*    when the upper limit of the requested size, overlaps the stack
*    pointer.
*/
unsigned long sbrk(unsigned long size);

/*********************************************************************
 * if imask == 0 then set IEc bit (enable)
 * if imask == 1 then clear IEc bit (disable)
 * return previous setting
 *********************************************************************/
unsigned long splx(unsigned long imask);
#endif /* _RESET_H_ */
