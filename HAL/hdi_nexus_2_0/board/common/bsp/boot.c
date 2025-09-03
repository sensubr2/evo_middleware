/****************************************************************************
*     Copyright (c) 2006-2011, Broadcom Corporation
*     All Rights Reserved
*     Confidential Property of Broadcom Corporation
*
*  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
*  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
*  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
*
* $brcm_Workfile: boot.c $
* $brcm_Revision: NDS_HDI4_M3_Int/sureshkn_97358_NDS_HDI4_M3.1/1 $
* $brcm_Date: 8/18/11 6:44p $
*
* Module Description:
*   
* Revision History:
*
* $brcm_Log:
*
****************************************************************************/

#include <stdio.h>
#include <stdarg.h>

#include "archMips.h"

#include "bstd.h"
#include "bdbg.h" 
#include "bkni.h"

#include "board.h"
#include "bchp_irq0.h"
#include "cpuctrl.h"
#include "bspcfg.h"


extern void devinit(void);
extern void main(int argc, char **argv);
extern void dbg_print();


extern unsigned long _ftext, _fdata, _fbss, _end;
extern unsigned int  allocp1;
extern unsigned char OSIntNesting;
extern unsigned char OSLockNesting;

#define INT_LVL_TIMER       SR_IBIT8 /* timer */
#define BCM7401_SR             (SR_CU0 | SR_CU1 | SR_FR | (SR_IMASK0 & ~INT_LVL_TIMER) | SR_IE)

void 
romStart(int argc, char **argv)
{
    dbg_print("romStart\n");

    devinit();

    {
        unsigned driverMemory;
        unsigned totalMemory;
        unsigned driverStartAddress;

        BSPCFG_GetMemoryConfig(&driverMemory, &totalMemory, &driverStartAddress);
        driverMemory |= 0x80000000;
    
        printf("_ftext=%x _fdata=%x _fbss=%x _end=%x heap=%x stack=%x total=%08x\n", 
        (int)&_ftext, (int)&_fdata, (int)&_fbss, (int)&_end, allocp1, driverMemory, totalMemory);
    }


    CpuStatusSet(BCM7401_SR);
    
//    printf("MIPS C0_SR = 0x%x\n", CpuStatusGet());

    /* The expected fix is {argc=1, argv[0][0]='\0';} Since we don't want to 
       allocate argv, argc=0 should be a reasonable choice
    */
    argc = 0;
    argv = NULL;

    main(argc, argv);

}

void
dbg_print(const char *str)
{
    void _writeasm(char c);
    
    while(*str)
    {
        if (*str == '\n')
            _writeasm('\r');
         _writeasm(*str++);
    }
}

#if 0
void
dbg_write(const char *str, int n)
{
    int i;
    void _writeasm(char c);
    
    for (i = 0; i < n; i++) {
        if (str[i] == '\n')
            _writeasm('\r');
         _writeasm(str[i]);
    }
}

int (*writedivert)(int fd, const char *data, int n, int bBlocking, int bCritSec);
int (*readdivert)(int fd, const char *data, int n);

int
write(int fd, const char *data, int n)
{
    if (writedivert) {
        return (*writedivert)(fd, data, n, OSIntNesting == 0, OSLockNesting != 0);
    }
    dbg_write(data, n);
    return n;
}

int
_read (int fd, char *buf, int n)
{
    int i;
    char ch;
    if (readdivert == 0) {
        return -1;
    }
    for (i = 0; i < n;) {
        (*readdivert)(fd, &ch, 1);
        if (1/*(p->t.c_iflag & ICRNL)*/ && ch == '\r')
            ch = '\n';
        if (1/*p->t.c_lflag & ICANON*/) {
            buf[i] = ch;
#if 0
            if (ch == p->t.c_cc[VERASE]) {
                if (i > 0) {
                    i--;
                    if (p->t.c_lflag & ECHOE)
                          write (fd, "\b ", 2);
                    else if (p->t.c_lflag & ECHO)
                          write (fd, "\b", 1);
                }
                else {
                      continue;
                }
            }
            else
#endif
                  i++;

            if (1/*p->t.c_lflag & ECHO*/)
                write (fd, &ch, 1);

#if 0
            if (ch == p->t.c_cc[VEOL] || ch == p->t.c_cc[VEOL2])
                  break;
#endif
            break;
        } else { /* not ICANON */
            buf[i++] = ch;
        }
        
    } /* end of for loop */
    return (i);
}

int
read(int fd, char *data, int n)
{
    return _read(fd, data, n);
}

int
close(int fd)
{
    return 0;
}

int
ioctl(int fd)
{
    return 0;
}

off_t
lseek(int fd, off_t off, int end)
{
    printf("unexpected lseek(%d, %ld, %d)\n", fd, (long)off, end);
    return 0;
}
#endif

/****************************************************************
 * ExceptReport() : print an Exception Context to console and hang
 ****************************************************************/
#if 1
void ExceptReport(unsigned long *GenRegs,unsigned long *Cp0Regs,unsigned long *Cp1Regs)
{
    printf("\n\r\n\nMIPS Exception\n\r");
    printf("*************************************************************\n\r");
    printf("STATUS=%08lx\tBEV=%lx\tIMask=%lx\tIEnable=%lx\n\r",
            Cp0Regs[(12)],
            (Cp0Regs[(12)]>>22)&1,
            (Cp0Regs[(12)]>>8)&0xff,
            (Cp0Regs[(12)])&1);
    printf("CAUSE=%08lx ExcCode=%ld\n\r",
            Cp0Regs[(13)],(Cp0Regs[(13)]>>2)&0x1f);
    
    printf("-------------------------------------------------------------\n\r");
    printf(" $0=%08lx\t%08lx\t%08lx\t%08lx\n\r",
            GenRegs[0],GenRegs[1],GenRegs[2],GenRegs[3]);

    printf(" $4=%08lx\t%08lx\t%08lx\t%08lx\n\r",
            GenRegs[4],GenRegs[5],GenRegs[6],GenRegs[7]);
    printf(" $8=%08lx\t%08lx\t%08lx\t%08lx\n\r",
            GenRegs[8],GenRegs[9],GenRegs[10],GenRegs[11]);
    printf("$12=%08lx\t%08lx\t%08lx\t%08lx\n\r",
            GenRegs[12],GenRegs[13],GenRegs[14],GenRegs[15]);
    printf("$16=%08lx\t%08lx\t%08lx\t%08lx\n\r",
            GenRegs[16],GenRegs[17],GenRegs[18],GenRegs[19]);
    printf("$20=%08lx\t%08lx\t%08lx\t%08lx\n\r",
            GenRegs[20],GenRegs[21],GenRegs[22],GenRegs[23]);
    printf("$24=%08lx\t%08lx\t%08lx\t%08lx\n\r",
            GenRegs[24],GenRegs[25],GenRegs[26],GenRegs[27]);
    printf("$28=%08lx\t%08lx\t%08lx\t%08lx\n\r",
            GenRegs[28],GenRegs[29],GenRegs[30],GenRegs[31]);

    printf("-------------------------------------------------------------\n\r");
    printf("EPC=0x%08lx\t%08lx\n\r\n\r",
            Cp0Regs[(14)],*(long*)Cp0Regs[(14)]);

    printf("-------------------------------------------------------------\n\r");
    printf("test : %08lx\n\r", Cp1Regs[1]);
    printf("floating point CP1 FCR0 : %08lx\n\r", Cp1Regs[0]);
    printf("floating point CP1 FCR31 : %08lx\n\r\n\r\n\r", Cp1Regs[31]);

}
#endif


