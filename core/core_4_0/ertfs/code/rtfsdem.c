/*
* EBS - RTFS (Real Time File Manager)
*
* Copyright Peter Van Oudenaren , 1993
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
*/
/*
*****************************************************************************
    REGRESS.C   - RTFS Excerciser

     This program performs two functions. It calls virtually all of the API
     routines plus it stress tests the system for driver bugs and memory leaks.
     It works by repeatedly opening a disk and then entering an inner loop
     which creates a directory and then creates N subdirectories beNow that.
     Finally the inner loop creates NUSERFILES files, writes to them, reads from
     them, seeks, truncates, closes, renames and deletes them. Along the way
     it check set current working directory and get working directory. Finally
     the inner loop deletes all of the subdirectories it created and compares
     the current disk free space to the free space before it started. These
     should be the same. After the inner loop completes the outer loop closes
     the drive and then reopens it to continue the test.

     There are a few functions that do not get tested, they are:
        pc_gfirst
        pc_gnext
        pc_gdone
        pc_abort

     Not all modes of po_open and po_lseek are tested either. Nor does it
     test your port in multitasking mode. You may modify this program and
     run it in multiple threads if you wish.

     The following parameters may be changed:

        USEPRINTF -  Set this to zero to run completely quietly. If this
                     is done you should set a break point in regress_error()
                     to catch errors.
        test_drive[] - The drive where the test will occur.
        test_dir[]   - The directory where the test will occur
        INNERLOOP   - The Number of times we run the inner loop
        OUTERLOOP   - The Number of times we run the inner loop
        SUBDIRDEPTH  - The depth of the tested subdirectories.
        NSUBDIRS     - The number of subdirectories below test_dir. Must
                       be less then 26. Each of these directories will
                       have SUBDIRDEPTH subdirectories below it.


To run the program type REGRESS.

*****************************************************************************/
#ifdef FAT_SUPPORT

#include <mwpcdisk.h>
#include "coredbg.h"

#ifndef ERTFS_SA
#include <rtfsapi.h>
#include "demo.h"
#define tm_printf_2(X,Y) tm_printf(X,Y)
#define tm_printf_3(X,Y,Z) tm_printf(X,Y,Z)
#endif

#define INCLUDE_REGRESS 1

#define RGE_FLTDRIVE       3
#define RGE_FREEERROR      4
#define RGE_LEAKERROR      5
#define RGE_MKDIR          6
#define RGE_SCWD           7
#define RGE_MKDIRERR       9
#define RGE_PWD           10
#define RGE_RMDIR         11
#define RGE_DSKCLOSE      12
#define RGE_OPEN          13
#define RGE_SEEK          14
#define RGE_WRITE         15
#define RGE_READ          16
#define RGE_TRUNC         17
#define RGE_FLUSH         18
#define RGE_CLOSE         19
#define RGE_UNLINK        20
#define RGE_MV            21

/* Porting issues */
/* Set this to zero if you don't have tm_printf */
#define USEPRINTF 1

/* Set this to 1 if you have tm_printf and want to see more */
#define VERBOSE   1
char test_drive[] = "A:";         /* The drive where the test will occur */
#define NLONGS 512                /* Longs to write in file write test */
#define SUBDIRDEPTH  4            /* Depth of subdirectories */
#define NSUBDIRS     8            /* <= 26 Number of subdirs at below RTFSTEST */
#define NTESTFILES NUSERFILES

dword test_rtfs_buf[NLONGS];      /* Used in the file write test */

unsigned char test_buf[ 32 *1024 ] = { 65 };


#if (VFAT)
char test_dir[] = "RTFS_Test_Directory";       /* Test will occur in this Directory */
#else
char test_dir[] = "RTFSTEST";      /* Test will occur in this Directory */
#endif
#define INNERLOOP   4              /* Number of times we run the tes suite
                                      between open and close. */
#define OUTERLOOP   6              /* Number of times we open the drive
                                      run the inner loop and close the drive */

int which_demo_running;

#if (VERBOSE)
#define DIAG_OUT(X,Y) tm_printf_3("%s %s\n", X, Y);
#else
#define DIAG_OUT(X,Y)
#endif


void do_test(void);
char get_test(void);
void do_file_test(void);
void do_rm(char *buffer, int level);
void regress_error(int error);
void regress_test(void);
void tst_shell(void);
void do_performance_test(int action);

#ifdef ERTFS_SA
#if (defined(PLUS))
void tc_main(dword arg);
#elif defined(RTPX) || defined(CMX)
void tc_main(void);
#elif (defined(UCOS))
void tc_main(void *p);
#endif /* PLUS */
#endif /* ERTFS_SA */

// ********************************************************************
// THIS TASK IS THE MAIN PROGRAM
// ********************************************************************

extern void tcd_error(int tasknumber, char *p);

#if (defined(ERTFS_SA))
#if (defined(PLUS))
void  app_entry(void);

#define MAIN_STACK_SIZE 4096

char main_stack[MAIN_STACK_SIZE];
NU_TASK main_task;
void tc_main(dword arg)
{
    app_entry();
}

void Application_Initialize(void *first_available_memory)
{
    // start the timer task
    if (NU_Create_Task(&main_task,
                       "MAIN",
                       tc_main,
                       0, 0,                    /* argc, argv */
                       main_stack,              /* stack */
                       MAIN_STACK_SIZE,         /* stack size */
                       (OPTION)10,              /* priority */
                       (OPTION)0,  /* time slice */
                       (OPTION)NU_PREEMPT, (OPTION)NU_START) != NU_SUCCESS)
        return(FALSE);   // failure
}
#elif (defined(RTPX))
void  app_entry(void);

#define MAIN_STACK_SIZE 4096

char main_stack[MAIN_STACK_SIZE];
TASK main_task;
void tc_main(void)
{
    app_entry();
}

#if (RTPXMSP0)
extern unsigned short STKHQQ;
#endif

void main()
{
#if (RTPXMSP0)
    STKHQQ = 0;
#endif

    px_init();
    main_task = px_task_create("MAIN", tc_main,
                                      10,
                                      TRUE, MAIN_STACK_SIZE,
                                      main_stack);
    if (!main_task)
        return(FALSE);   // failure
    px_run();
}

#elif (defined(CMX))
void  app_entry(void);

#define MAIN_STACK_SIZE 4096

char main_stack[MAIN_STACK_SIZE];
byte main_task;
void tc_main(void)
{
    app_entry();
}

void main()
{
    K_OS_Init();
#if (defined(CMXRM))
    ks_mask_isr_on(0);
    ks_clear_isr(0);
#endif

    /* initialize POWERPC. GNU does this from its crt0.o   */
    init_ppc();


    if (K_Task_Create_Stack((byte)10, &main_task, tc_main,
                (word32 *)(&main_stack[MAIN_STACK_SIZE-4])) != K_OK)
                    return;   // failure
    if (K_Task_Start(main_task) != K_OK)
            return;


    K_OS_Start();
}



#elif (defined(UCOS))
void  app_entry(void);

#define MAIN_STACK_SIZE 4096
UWORD            OldSP;
UWORD            OldBP;
void interrupt (*OldTickISR)(void);

char main_stack[MAIN_STACK_SIZE];
void tc_main(void *p)
{
    app_entry();
}

#if 0
void main()
{
    OldBP      = _BP;                                      /* Save current SP and BP                   */
    OldSP      = _SP;
    OldTickISR = getvect(0x08);                            /* Get MS-DOS's tick vector                 */
    setvect(0x81, OldTickISR);                             /* Store MS-DOS's tick to chain             */
    setvect(uCOS, (void interrupt (*)(void))OSCtxSw);      /* uC/OS's context switch vector            */
    OSInit();
    setvect(0x08, (void interrupt (*)(void))OSTickISR);    /* Install uC/OS's clock tick ISR           */

    if (OSTaskCreate(tc_main, (void *) 0,
            &main_stack[MAIN_STACK_SIZE-2],
            62) != OS_NO_ERR)
    {
        tm_printf("Spawn of main task failed. change priority ?\n");
        aos_exit();
    }
    OSStart();
}
#endif

#elif (defined(POLLOS))
void  app_entry(void);
void main()
{
    app_entry();
}
#else
#error implement main task entry point for your kernel
#endif
#endif


void  app_entry(void)                             /* __fn__ */
{
char option;

#if (EBSENV)
    aos_start_console_tasks();
#endif

#if (defined(INCLUDE_RTIP))
    /* Initialize the subsystem   */
    tm_puts("Starting Network Services");

    if (xn_rtip_init() != 0)
        tm_puts("xn_rtip_init failed");
#endif

#if (INCLUDE_REGRESS)
    do
    {
        option = get_test();

        switch (option)
        {
        case 'R':
            regress_test();
            break;
        case 'S':
            tst_shell();
            break;
        case 'Q':
        case 'q':
            aos_exit();
            break;
       default:
            DIAG_OUT("\n","Invalid Choice");
        }       // end of switch
    } while ( (option != 'Q') && (option != 'q') );
#else
    tst_shell();
#endif
}
#if (INCLUDE_REGRESS)

void regress_test(void)
{
int inner_loop;
int outer_loop;
long nfree, nfree_too;
dword blocks_total, blocks_free;

    for (outer_loop = 0; outer_loop < OUTERLOOP; outer_loop++)
    {
#if USEPRINTF
#if (!VERBOSE)
    tm_printf_2("\n %d:", outer_loop);
#endif
#endif
        if (!pc_set_default_drive(test_drive))
            regress_error(RGE_FLTDRIVE);

        /* If test_dir is not there, deltree will just fail */
        pc_deltree(test_dir);
        for (inner_loop = 0; inner_loop < INNERLOOP; inner_loop++)
        {
#if USEPRINTF
#if (!VERBOSE)
            tm_printf("+");
#endif
#endif
            /* Check freespace */
            nfree = pc_free(test_drive, &blocks_total, &blocks_free);
            if (!nfree)
                regress_error(RGE_FREEERROR);
            do_test();                    /* Call the main test routine */
            /* Check freespace again. They should match */

            nfree_too = pc_free(test_drive, &blocks_total, &blocks_free);
            if (!nfree_too)
                regress_error(RGE_FREEERROR);
            if (nfree_too != nfree)
                regress_error(RGE_LEAKERROR);
        }
    }
}

/*
    Make the test directory
    loop
        Step into the test directory
        Make another subdiretory
            loop
                Make N deep subdirectories
                    Change into each
                    compare what we know is the directory with
                    what pc_pwd returns.
            End loop
            In the lowest level directory
                loop
                    create a file
                    open it with multiple file descriptors
                    loop
                        write to it on multiple FDs
                    loop
                        seek and read  on multiple FDs. Testing values
                    flush
                    truncate
                    close
                end loop
                loop
                    rename
                    delete
                end loop
            now delete all of the subdirectories

*/

char get_test(void)
{
char option;
char io_buf[10];
char drive;
int driveno;

#if (EBSENV)
    // start the background console task again
    // (in order to capture ESC, q and Q)
    aos_stop_console_tasks();
#endif

    while(1)
    {
        tm_printf("Select test to run where:\n");
        tm_printf("S) RTFS Test Shell\n");
        tm_printf("R) Regression Test only\n");
        tm_printf("Q) Quit\n");
        tm_printf("Enter choice: ");
        tm_gets(io_buf);
        option = io_buf[0];
        if (option == 'R')
        {
            tm_printf("Select Drive (A, B, C, ..):\n");
            tm_printf("Enter choice: ");
            tm_gets(io_buf);
            drive = io_buf[0];
            driveno = (int) (drive - 'A');
            if (driveno < 0 || driveno >= NDRIVES)
            {
                tm_printf("Invalid Drive number\n");
            }
            else
            {
                test_drive[0] = drive;
                break;
            }
        }
        else
            break;
    }

#if (EBSENV)
    // start the background console task again
    // (in order to capture ESC, q and Q)
    aos_resume_console_tasks();
#endif

    return(option);
}

void do_test()                                        /* __fn__ */
{
    int i;
    int j;
#if (VFAT)
    char buffer[256];
    char home[64];
    char buffer3[256];
#else
    char buffer[132];
    char home[32];
    char buffer3[132];
#endif
    char c;
    char *p;
    char *p2;

    DIAG_OUT("Creating Subdirectory", test_dir)
    if (!pc_mkdir(test_dir))
        regress_error(RGE_MKDIR);
    if (!pc_set_cwd(test_dir))
        regress_error(RGE_SCWD);

    /* Make the top level subdirs and subdirs down to layer SUBDIRDEPTH */
    home[0] = '\0';
    tc_strcat(home, test_drive);
    tc_strcat(home, "\\");
    tc_strcat(home, test_dir);

#if 1
    for (i = 0; i < NSUBDIRS; i++)
    {
        if (!pc_set_cwd(home))
            regress_error(RGE_SCWD);
        /* Make the top level subdirs */
        buffer[0] = '\0';              /* These two lines are strcpy() */
#if (VFAT)
        tc_strcat(buffer, "Subdirectory_?");
#else
        tc_strcat(buffer, "SUB_?");
#endif
        c = 'A';
        c += (char) i;
#if (VFAT)
        buffer[13] = c;
#else
        buffer[4] = c;
#endif
        DIAG_OUT("  Creating Subdirectory", buffer)

        if (!pc_mkdir(buffer))
            regress_error(RGE_MKDIR);
        for (j = 0; j < SUBDIRDEPTH; j++)
        {
            if (!pc_set_cwd(home))
                regress_error(RGE_SCWD);
#if (VFAT)
            tc_strcat(buffer,"\\Subdirectory");
#else
            tc_strcat(buffer,"\\SUBDIR");
#endif
            DIAG_OUT("      Creating Subdirectory", buffer)

            if (!pc_mkdir(buffer))
                regress_error(RGE_MKDIR);
            /* Create a dir. We know this will fail. Force error recovery */
            if (pc_mkdir(buffer))
                regress_error(RGE_MKDIRERR);
            /* Go into the new directory */
            if (!pc_set_cwd(buffer))
                regress_error(RGE_SCWD);
            /* Get the dir string */
            if (!pc_pwd(test_drive, buffer3))
                regress_error(RGE_PWD);
            DIAG_OUT("PWD Returns", buffer3)
            /* Funky. skip D:\RTFSTEST\ and then compare pwd with what we
               set. Should match */
            p = buffer3;
            p2 = home;
            p2 += 2;
            while (*p2) { p++; p2++; };
            p++;
            if (tc_strcmp(p, buffer) != 0)
                regress_error(RGE_PWD);
        }
    }
#endif

#if 1
    /* Do the file test */
    do_file_test();
#endif

#if 1
    /* DELETE the  subdirs */
    if (!pc_set_cwd(home))
        regress_error(RGE_SCWD);
    for (i = 0; i < NSUBDIRS; i++)
    {
        /* Delete sub directories SUB_?\SUBDIR\SUBDIR ... */
        for (j = SUBDIRDEPTH; j > 0; j--)
        {
            buffer[0] = '\0';              /* These two lines are strcpy() */
#if (VFAT)
            tc_strcat(buffer, "Subdirectory_?");
#else
            tc_strcat(buffer, "SUB_?");
#endif
            c = 'A';
            c += (char)i;
#if (VFAT)
            buffer[13] = c;
#else
            buffer[4] = c;
#endif

            do_rm(buffer, j);
        }
        /* Delete sub directories SUB_? */
        buffer[0] = '\0';              /* These two lines are strcpy() */
#if (VFAT)
        tc_strcat(buffer, "Subdirectory_?");
#else
        tc_strcat(buffer, "SUB_?");
#endif
        c = 'A';
        c += (char)i;
#if (VFAT)
        buffer[13] = c;
#else
        buffer[4] = c;
#endif
        if (!pc_rmdir(buffer))
           regress_error(RGE_RMDIR);
    }

    /* Delete the test dir */
    if (!pc_set_cwd("..\\"))
        regress_error(RGE_SCWD);
    if (!pc_rmdir(test_dir))
        regress_error(RGE_RMDIR);
#endif
}

/* Delete a subdir at level */
void do_rm(char *buffer, int level)                              /*__fn__*/
{
int i;
    for (i = 0; i < level; i++)
#if (VFAT)
         tc_strcat(buffer,"\\Subdirectory");
#else
         tc_strcat(buffer,"\\SUBDIR");
#endif
    DIAG_OUT("      Removing Directory", buffer)
    if (!pc_rmdir(buffer))
        regress_error(RGE_RMDIR);
}

void do_performance_test(int action)                                          /*__fn__*/
{
   PCFD fhd;
   unsigned long i;
   char home[32];

    if (!pc_set_default_drive(test_drive))
         regress_error(RGE_FLTDRIVE);

#if 0
     if (!pc_mkdir(test_dir))
             regress_error(RGE_MKDIR);
     if (!pc_set_cwd(test_dir))
          regress_error(RGE_SCWD);
#endif

  /* Make the top level subdirs and subdirs down to layer SUBDIRDEPTH */
    home[0] = '\0';
    tc_strcat(home, test_drive);
    tc_strcat(home, "\\");
    tc_strcat(home, test_dir);

   if (!pc_set_cwd(home))
        regress_error(RGE_SCWD);

   /* Write Test */
   if ( action == 2 )
   {
      fhd = po_open("mhc.txt", PO_RDWR|PO_CREAT|PO_APPEND, PS_IWRITE|PS_IREAD);
      if (fhd < 0)
          regress_error(RGE_OPEN);

      CoreDebug( " Start Writing 512 MB" );

      for ( i =0; i < (512 * 32); ++i  )
      {
         if (po_lseek(fhd, ( i *  32 * 1024 ), PSEEK_END) ==  ~0L)
                     regress_error(RGE_SEEK);

         if( po_write(fhd, (byte *) test_buf, 32 * 1024 ) != (32 * 1024))
            regress_error(RGE_WRITE);
      }
      CoreDebug( "Write Completed 512 MB");

      if (po_close(fhd))
         regress_error(RGE_CLOSE);
   }

   /* Read Test */
   if ( action == 1 )
   {
      fhd = po_open("MHC.TXT", PO_RDWR, PS_IWRITE|PS_IREAD);
      if (fhd < 0)
          regress_error(RGE_OPEN);

      CoreDebug( " Start Reading 512 MB" );

      for ( i =0; i < (32 * 32); ++i  )
      {
         if (po_lseek(fhd, ( i *  32 * 1024 ), PSEEK_SET) != ( i *  32 * 1024 ))
             regress_error(RGE_SEEK);

         if (po_read(fhd, (byte *) test_buf, 32 * 1024 ) != (32 * 1024))
                 regress_error(RGE_READ);

      }
      CoreDebug( "Read Completed 512 MB");

      if (po_close(fhd))
            regress_error(RGE_CLOSE);
   }
}

/* Test file manipulation routines */
void do_file_test()                                          /*__fn__*/
{
PCFD fdarray[NTESTFILES];
int i;
int j;
dword index;

#if USEPRINTF
#if (!VERBOSE)
    tm_printf("-");
#endif
#endif
    DIAG_OUT("      Performing File io test", " ")

#if (VFAT)
    fdarray[0] = po_open("Long File Name", PO_RDWR|PO_CREAT|PO_EXCL, PS_IWRITE|PS_IREAD);
#else
    fdarray[0] = po_open("FILE", PO_RDWR|PO_CREAT|PO_EXCL, PS_IWRITE|PS_IREAD);
#endif
    if (fdarray[0] < 0)
        regress_error(RGE_OPEN);
    for (i = 1; i < NTESTFILES;i++)
    {
        /* This should fail */
#if (VFAT)
        fdarray[i] = po_open("Long File Name", PO_RDWR|PO_CREAT|PO_EXCL, PS_IWRITE|PS_IREAD);
#else
        fdarray[i] = po_open("FILE", PO_RDWR|PO_CREAT|PO_EXCL, PS_IWRITE|PS_IREAD);
#endif
        if (fdarray[i] >= 0)
            regress_error(RGE_OPEN);

        /* This should work */
#if (VFAT)
        fdarray[i] = po_open("Long File Name", PO_RDWR, PS_IWRITE|PS_IREAD);
#else
        fdarray[i] = po_open("FILE", PO_RDWR, PS_IWRITE|PS_IREAD);
#endif
        if (fdarray[i] < 0)
            regress_error(RGE_OPEN);
    }
    /* Write into the file using all file descriptors */
    index = 0;
    for (i = 0; i < NTESTFILES;i++)
    {
        if (po_lseek(fdarray[i], 0L, PSEEK_END) == ~0L)
            regress_error(RGE_SEEK);
        for (j = 0; j < NLONGS; j++)
            test_rtfs_buf[j] = index++;
        if (po_write(fdarray[i], (byte *) test_rtfs_buf, (NLONGS*4)) != (NLONGS*4))
            regress_error(RGE_WRITE);
    }

    /* Read file using all fds */
    index = 0;
    for (i = 0; i < NTESTFILES;i++)
    {
        if (po_lseek(fdarray[i], (dword) (index*4), PSEEK_SET) != (long) (index*4))
            regress_error(RGE_SEEK);
        if (po_read(fdarray[i], (byte *) test_rtfs_buf, (NLONGS*4)) != (NLONGS*4))
            regress_error(RGE_READ);
        for (j = 0; j < NLONGS; j++)
        {
            if (test_rtfs_buf[j] != index++)
                regress_error(RGE_READ);
        }
    }

    /* This should fail */
    if (po_truncate(fdarray[0], 256))
        regress_error(RGE_TRUNC);

    if (!po_flush(fdarray[0]))
        regress_error(RGE_FLUSH);

    /* Close all secondary files */
    for (i = 1; i < NTESTFILES;i++)
    {
        if (po_close(fdarray[i]) != 0)
            regress_error(RGE_CLOSE);
    }
    /* This should work */
    if (!po_truncate(fdarray[0], 256))
        regress_error(RGE_TRUNC);
#if 0
    /* This should fail */
    if (pc_unlink("FILE"))
        regress_error(RGE_UNLINK);
#endif

    if (po_close(fdarray[0]) != 0)
        regress_error(RGE_CLOSE);

#if 0
#if (VFAT)
    if (!pc_mv("Long File Name", "New Long File Name"))
#else
    if (!pc_mv("FILE", "NEWFILE"))
#endif
        regress_error(RGE_MV);

    /* This should work */
#if (VFAT)
    if (!pc_unlink("New Long File Name"))
#else
    if (!pc_unlink("NEWFILE"))
#endif
        regress_error(RGE_UNLINK);
#endif

}


void regress_error(int error)                                   /*__fn__*/
{
#if USEPRINTF
    tm_printf_2("Error number : %d\n", error);
#endif
    /*aos_exit();*/
}
#endif /* #if (INCLUDE_REGRESS) */

// ********************************************************************
// APPLICATION INITIALIZATION
// ********************************************************************
#if (!defined(ERTFS_SA))
void  application_init()                             /* __fn__ */
{
    which_demo_running = RTFS_DEMO;
}
#endif

// ********************************************************************
// tcd_error() - process a fatal error
//
//   This routine is called to exit the program when a fatal error has
//   been detected.
//
//   This routine never returns.
//

void tcd_error(int tasknumber, char *p)
{
char buf[10];
    ARGSUSED_INT(tasknumber);

#if (EBSENV)
    aos_stop_console_tasks();
#endif
    tm_printf_2("%s\n", p);
    tm_printf("Press any key to exit program");
    tm_gets(buf);
    aos_exit();
}

#if (EBSENV)
// ********************************************************************
// process_key() - process an input character
//
//    This routine is called to process input characters by the console
//    task.
//    NOTE: for POLLOS this is called from the RTIP state machine stepping
//          routine
//
//    Returns nothing.
//

void process_key(unsigned int key)                             /* __fn__ */
{
#if (TEST_MODE)
PIFACE pi;
#endif

    if (key == 27 /* KEY_ESC */)
    {
        aos_exit();
    }
}
#endif

#if (RTXCNET)
// ********************************************************************
/* Resolves the dummy task we put in ctask.c */
void dummy (void)
{
}
#endif

#else
static unsigned char dummy = 0;
#endif /*FAT_SUPPORT*/
