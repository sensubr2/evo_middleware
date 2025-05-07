/**************************************************************************
    TSTSH.C   - Command driven test shell for embedded file manager.

Summary
    TSTSH

 Description
    Interactive shell program designed to allow testing of the file manager.
    Commands are:

    BRA V1 < = ! < > > V2 LABEL
    CAT PATH
    CD PATH or CD to display PWD
    CHSIZE FILENAME newsize
    CLOSE FDNO
    COPY PATH PATH
    DELETE PATH
    DELTREE PATH
    DIFF PATH PATH
    DIR PATH
    DSKOPEN:  D:
    DSKSEL    D:
    ECHO: [args]
    FILLFILE PATH PATTERN NTIMES
    FORMAT D:
    HELP:
    LOAD [FILENAME]
    LSTOPEN (lists all open file decscriptors)
    MKDIR PATH
    MKFS E:
    OP V1 <+,*,-,/,%> V2 DEST <A-Z>
    QUIET ON,OFF
    QUIT
    READ FDNO
    RENAME PATH NEWNAME
    STAT   PATH
    FSTAT  PATH
    RMDIR PATH
    RNDOP PATH RECLEN
    RUN
    SEEK FDNO RECORD
    SET <A-Z> VALUE
    SETATTR D:PATH RDONLY|HIDDEN|SYSTEM|ARCHIVE|NORMAL
    WRITE FDNO QUOTED DATA

Returns

Example:
*****************************************************************************
*/

#ifdef FAT_SUPPORT

#include <mwpcdisk.h>

// Set to one to compile in check disk.
#define INCLUDE_CHKDSK 0

#if (!ERTFS_SA)
#include "demo.h"
#define tm_printf_2(X,Y) tm_printf(X,Y)
#define tm_printf_3(X,Y,Z) tm_printf(X,Y,Z)
#endif

unsigned char shell_buf[1024];
char working_buf[100];      // used by lex: must be global

typedef struct prg_line
{
    struct prg_line *pnext_line;
    int  label;
    char command[1];
} PRGLINE;


typedef struct dispatcher {
    char *cmd;
    int  (*proc)( int argc, char **argv);
    char *helpstr;
} DISPATCHER;

typedef struct rndfile {
    PCFD fd;
    int reclen;
    char name[45];
    char buff[512];
} RNDFILE;

#define MAXRND 10

RNDFILE rnds[MAXRND];

DISPATCHER *lex(int *agc, char **agv, char *input);
char *gnext(char *p);
int echo( int agc, char **agv);
int doquit(int agc, char **agv);
RNDFILE *fndrnd( PCFD fd);
int doeject(int agc, char **agv);
int dohelp(int agc, char **agv);
int dodskop(int agc, char **agv);
int dodskcl(int agc, char **agv);
int doselect(int agc, char **agv);
int rndop(int agc, char **agv);
int doclose(int agc, char **agv);
int doseek(int agc, char **agv);
int doread(int agc, char **agv);
int dowrite(int agc, char **agv);
int dolstop(int agc, char **agv);
int domkdir(int agc, char **agv);
int dormdir(int agc, char **agv);
int dorm(int agc, char **agv);
int dodeltree(int agc, char **agv);
int domv(int agc, char **agv);
int docwd(int agc, char **agv);
int dols(int agc, char **agv);
int pc_seedir(char *path);
int docat(int agc, char **agv);
int dochsize(int agc, char **agv);
#if (INCLUDE_CHKDSK)
#error
int dochkdsk(int agc, char **agv);
#endif
int docopy(int agc, char **agv);
int dodiff(int agc, char **agv);
int domkfs(int agc, char **agv);
int dofillfile(int agc, char **agv);
int dostat(int agc, char **agv);
int dogetattr(int agc, char **agv);
int dosetattr(int agc, char **agv);
int doformat(int agc, char **agv);
#if (FAT32)
int domkfat32(int agc, char **agv);
#endif
BOOLEAN pc_gets(int fd, char *buf);
int compare(char *constant, char *buffer);
void int_tostring(long num, char *dest);


#if (USE_CDFS)
#include <cdfs.h>
int cddodskop(int agc, char **agv);
int cddodskcl(int agc, char **agv);
int cddoselect(int agc, char **agv);
int cddocwd(int agc, char **agv);
int cddols(int agc, char **agv);
int cddocat(int agc, char **agv);
//int cddocopy(int agc, char **agv);
//int cddoread(int agc, char **agv);
#endif

DISPATCHER cmds[] =
    {
    { "", dohelp, ""},
    { "CAT", docat,"CAT PATH" },
    { "CHSIZE", dochsize, "CHSIZE FILENAME NEWSIZE"},
    { "CD", docwd, "CD PATH or CD to display PWD " },
#if (USE_CDFS)
    { "CDCAT", cddocat,"CDCAT PATH" },
//    { "CDCOPY", cddocopy,"CDCOPY PATH PATH" },
//    { "CDREAD", cddoread,"CDREAD PATH" },
    { "CDCD", cddocwd, "CDCD PATH " },
    { "CDDIR", cddols, "CDDIR PATH" },
    { "CDDSKCLOSE", cddodskcl, "CDDSKCLOSE: D:" },
    { "CDDSKOPEN", cddodskop, "CDDSKOPEN: D:" },
    { "CDDSKSEL", cddoselect, "CDDSKSEL D:" },
#endif
#if (INCLUDE_CHKDSK)
    { "CHKDSK", dochkdsk, "CHKDSK D: <0,1> 1 is write lost chains"},
#endif
    { "CLOSE", doclose, "CLOSE FDNO" },
    { "COPY", docopy,"COPY PATH PATH" },
    { "DELETE",dorm, "DELETE PATH" },
    { "DELTREE", dodeltree, "DELTREE PATH"},
    { "DIFF", dodiff,"DIFF PATH PATH" },
    { "DIR", dols, "DIR PATH" },
    { "DSKSEL", doselect, "DSKSEL D:" },
    { "ECHO", echo, "ECHO: [args]" },
    { "EJECT", doeject, "EJECT (ejects LS-120)" },
    { "FILLFILE", dofillfile,"FILLFILE PATH PATTERN NTIMES"},
    { "FORMAT", doformat,"FORMAT D:"},
    { "GETATTR", dogetattr,"GETATTR FILE"},
    { "HELP", dohelp, "HELP:" },
    { "LSTOPEN", dolstop, "LSTOPEN (lists all open file decscriptors) "  },
    { "MKDIR", domkdir, "MKDIR PATH" },
    { "QUIT", doquit, "QUIT" },
    { "READ",  doread, "READ FDNO" },
    { "RENAME",domv, "RENAME PATH NEWNAME" },
    { "RMDIR", dormdir, "RMDIR PATH" },
    { "RNDOP", rndop, "RNDOP PATH RECLEN" },
    { "SEEK",  doseek, "SEEK FDNO RECORD" },
    { "SETATTR", dosetattr, "SETATTR D:PATH RDONLY|HIDDEN|SYSTEM|ARCHIVE|NORMAL"},
    { "STAT", dostat, "STAT PATH" },
    { "WRITE", dowrite, "WRITE FDNO QUOTED DATA" },
    { 0 }
    };


char *gnext(char *p);
void exit(int);
void tst_shell(void);
void do_prompt(char *workingBuf);

// ********************************************************************
// THIS IS THE MAIN PROGRAM FOR THE TEST SHELL
// ********************************************************************
void  tst_shell(void)                             /* __fn__ */
{
    DISPATCHER *pcmd;
    int  agc = 0;
    char *agv[20];
    int i;
    char buffer[32];

    tc_memset((PFBYTE)rnds, 0, sizeof(RNDFILE)*MAXRND);

    for (i = 0 ; i < MAXRND; i++)
        rnds[i].fd = -1;
#if (USE_CDFS)
    if (!cd_memory_init())
    {
        tm_printf("CD Memory init failed\n");
    }
#endif
    dohelp(agc, agv);

    pcmd = lex( &agc, &agv[0], 0);
    while (pcmd)
    {
        i = pcmd->proc(agc, &agv[0]);
        int_tostring((long) i, buffer);
        pcmd = lex( &agc, &agv[0], 0);
   }
}

// ********************************************************************
// get next command; process history log
void do_prompt(char *workingBuf)
{
#if (EBSENV)
#if (!RTFS_SA)
    aos_stop_console_tasks();
#endif
#endif

    workingBuf[0] = 0;
    tm_printf(">: ");
    tm_gets(workingBuf);
    tm_printf("\n");
#if (EBSENV)
#if (!RTFS_SA)
    aos_resume_console_tasks();
#endif
#endif


}

DISPATCHER *lex(int *agc, char **agv, char *input)      /*__fn__*/
{
    char *cmd,*p;
    DISPATCHER *pcmds = &cmds[0];

    *agc = 0;
    if (input)
    {
        tc_strcpy(working_buf, input);
    }
    else
    {
        do_prompt(working_buf);
    }
//  pc_str2upper(working_buf, working_buf);
    p = cmd = &working_buf[0];

    p = gnext(p);

    while (p)
    {
       if (*p == '"')
           *agv++ = (p+1);
       else
           *agv++ = p;
       *agc += 1;
        p = gnext(p);
    }
    pc_str2upper(cmd, cmd);

    while (pcmds->cmd)
    {
        if (tc_strcmp(pcmds->cmd,cmd) == 0)
            return (pcmds);
        pcmds++;
    }

    /* No match return ??? */
    return (&cmds[0]);
 }

/* Null term the current token and return a pointer to the next */
char *gnext(char *p)                                            /*__fn__*/
{
    char termat;

    /* Look for space or the end of a quoted string */
    if (*p == '"')
        termat = '"';
    else
        termat = ' ';

    p++;
    while (*p)
    {
        if (*p == termat)
        {
            *p++ = '\0';    /* Null it and look at next */
            break;
        }
        p++;
    }

    if (!*p)                /* All done */
        p = 0;

    return (p);
}

int echo( int agc, char **agv)                                  /*__fn__*/
{
    int i;
    for (i = 0; i < agc; i++)
        tm_printf_2(":%s:\n",*agv++);
    return (1);
}

int doquit( int agc, char **agv)                                /*__fn__*/
{
    ARGSUSED_INT(agc);
    ARGSUSED_PVOID((PFVOID)agv);
    /* Release all resources used by the disk the disk */
#if (USE_PCMCIA)
    ide_close(FIRST_PCMCIA_ATA_UNIT);                                   /*__fn__*/
#endif
#if (USE_TRUE_IDE)
    ide_close(FIRST_TRUE_IDE_ATA_UNIT);                                 /*__fn__*/
#endif
    aos_exit();
    return (1);
}

/* Given a fd. return a RNDFILE record with matching fd */
RNDFILE *fndrnd( PCFD fd)                                       /*__fn__*/
{
int i;

    for (i = 0 ; i < MAXRND; i++)
    {
        if (fd == rnds[i].fd)
            return (&rnds[i]);
    }
    return (0);
}

int dohelp(int agc, char **agv)                             /*__fn__*/
{
DISPATCHER *pcmds = &cmds[0];
char buf[10];
int nprinted = 0;

    ARGSUSED_INT(agc);
    ARGSUSED_PVOID((PFVOID)agv);

    while (pcmds->cmd)
    {
        tm_printf_2("%s\n", pcmds->helpstr);
        if (nprinted++ > 20)
        {
            tm_printf("Press any key");
            tm_gets(buf);
            tm_printf("\n");
            nprinted = 0;
        }
        pcmds++;
    }
    return (1);
}

/* EJECT D: */
BOOLEAN ide_eject_media(int driveno);

int doeject(int agc, char **agv)                                   /*__fn__*/
{
    ARGSUSED_INT(agc);
#if (USE_PCMCIA_ATA || USE_TRUE_IDE)
    if (!ide_eject_media((int)(**agv-'A')))
        tm_printf("?\n");
#endif
    return(0);
}



/* DSKSEL PATH */
int doselect(int agc, char **agv)                                   /*__fn__*/
{
    if (agc == 1)
    {
        if (!pc_setdfltdrvno((int)(**agv-'A')))
        {
            tm_printf("?\n");
            return(0);
        }
        return(1);
    }
    else
    {
         tm_printf("Usage: DSKSELECT D: \n");
         return(0);
    }
}


/* RNDOP PATH RECLEN */
int rndop(int agc, char **agv)                                  /*__fn__*/
{
    RNDFILE *rndf;

    if (agc == 2)
    {
        rndf = fndrnd( -1);
        if (!rndf)
            tm_printf("No more random file slots \n");
        else
        {
            tc_strcpy(rndf->name, *agv);
            agv++;
            rndf->reclen  = (int)tc_atoi(*agv);
            if ((rndf->fd = po_open(rndf->name, (PO_BINARY|PO_RDWR|PO_CREAT),
                           (PS_IWRITE | PS_IREAD) ) ) < 0)
            {
                 tm_printf_2("Cant open %s\n",rndf->name);
                 /* Note: rndf->fd is still -1 on error */
            }
            else
                return (1);
       }
  }
  tm_printf("Usage: RNDOP D:PATH RECLEN \n");
  return (0);
}


/* CLOSE fd */
int doclose(int agc, char **agv)                                /*__fn__*/
{
    PCFD fd;
    RNDFILE *rndf;

    if (agc == 1)
    {
        fd = tc_atoi(*agv);
        rndf = fndrnd( fd );
        if (!rndf)
            tm_printf("Cant find file\n");
        else
        {
            if (po_close(fd) < 0)
                 tm_printf("Close failed\n");
             else
             {
                rndf->fd = -1;
                return (1);
             }
        }
    }
    tm_printf("Usage: CLOSE fd\n");
    return (0);
}

/* SEEK fd recordno */
int doseek(int agc, char **agv)                                 /*__fn__*/
{
    PCFD fd;
    RNDFILE *rndf;
    int recno;
    long foff;
    long seekret;

    if (agc == 2)
    {
        fd = tc_atoi(*agv);
        rndf = fndrnd(fd);
        if (!rndf)
            tm_printf("Cant find file\n");
        else
        {
            agv++;
            recno = tc_atoi(*agv);
            foff = (long) recno * rndf->reclen;

            if (foff !=(seekret = po_lseek(fd, foff, PSEEK_SET ) ))
            {
                 tm_printf_3("Seek failed got/should'a = %li %li\n", seekret, foff);
            }
            else
                return (1);
        }
    }
    tm_printf("Usage: SEEK fd recordno\n");
    return (0);
}

/* READ fd */
int doread(int agc, char **agv)                                     /*__fn__*/
{
    PCFD fd;
    RNDFILE *rndf;
    int res;

    if (agc == 1)
    {
        fd = (PCFD) tc_atoi(*agv);
        rndf = fndrnd(  fd );
        if (!rndf)
            tm_printf("Cant find file\n");
        else
        {
            if ( (res = po_read(fd,(byte*)rndf->buff,(word)rndf->reclen)) != rndf->reclen)
            {
                tm_printf_3("Cant read %x %x \n",res,rndf->reclen);
            }
            else
            {
                tm_printf_2(":%s:\n", rndf->buff);
                return (1);
            }
        }
    }
    tm_printf("Usage: READ fd\n");
    return (0);
}

/* WRITE fd "data" */
int dowrite(int agc, char **agv)                                /*__fn__*/
{
    PCFD fd;
    RNDFILE *rndf;
    int res;

    if (agc == 2)
    {
        fd = tc_atoi(*agv);
        rndf = fndrnd(  fd );
        if (!rndf)
            tm_printf("Cant find file\n");
        else
        {
            pc_cppad((byte*)rndf->buff,(byte*) *agv,(int) rndf->reclen);
            rndf->buff[rndf->reclen] = '\0';
            if ( (res = po_write(fd,(byte*)rndf->buff,(word)rndf->reclen)) != rndf->reclen)
            {
                tm_printf_3("Cant write %x %x \n",res,rndf->reclen);
            }
            else
            {
                return (1);
            }
        }
    }
    tm_printf("Usage: WRITE fd data \n");
    return (0);
}

/* LSTOPEN */
int dolstop(int agc, char **agv)                                /*__fn__*/
{
    int i;
    ARGSUSED_INT(agc);
    ARGSUSED_PVOID((PFVOID)agv);

    for (i = 0 ; i < MAXRND; i++)
    {
        if (rnds[i].fd != -1)
            tm_printf_3("%i: %s\n",rnds[i].fd,rnds[i].name);
    }
    return (1);
}

/* MKDIR PATH */
int domkdir(int agc, char **agv)                                /*__fn__*/
{
    if (agc == 1)
    {
        if (pc_mkdir(*agv))
             return (1);
        else
            return(0);
    }
    tm_printf("Usage: MKDIR D:PATH\n");
    return (0);
}

/* RMDIR PATH */
int dormdir(int agc, char **agv)                                    /*__fn__*/
{

    if (agc == 1)
    {
        if (pc_rmdir(*agv))
             return (1);
        else
            return(0);
    }
    tm_printf("Usage: RMDIR D:PATH\n");
    return (0);
}

/* DELTREE PATH */
int dodeltree(int agc, char **agv)                                    /*__fn__*/
{

    if (agc == 1)
    {
        if (pc_deltree(*agv))
             return (1);
        else
            return(0);
    }
    tm_printf("Usage: DELTREE D:PATH\n");
    return (0);
}

/* DELETE PATH */
char rmfil[EMAXPATH];
char rmpath[EMAXPATH];
char tfile[EMAXPATH];
int dorm(int agc, char **agv)                                       /*__fn__*/
{
    DSTAT statobj;

    if (agc == 1)
    {
        /* Get the path */
        tc_strcpy(&rmfil[0],*agv);

        if (pc_gfirst(&statobj, &rmfil[0]))
        {
            do
            {
                /* Construct the path to the current entry */
                pc_mfile((byte*) &tfile[0],(byte*) &statobj.fname[0], (byte*) &statobj.fext[0]);
                pc_mpath((byte*)&rmpath[0],(byte*) &statobj.path[0],(byte*)&tfile[0] );

                if (!pc_isdir(rmpath) && !pc_isvol(rmpath))
                {
                    tm_printf_2("deleting  --> %s\n",rmpath);
                    if (!pc_unlink( rmpath ) )
                        tm_printf_2("Can not delete:%s\n",rmpath);
                }
            }  while(pc_gnext(&statobj));
            pc_gdone(&statobj);
        }
        return(1);
    }
    tm_printf("Usage: DELETE D:PATH\n");
    return(0);
}

/* RENAME PATH NEWNAME */
int domv(int agc, char **agv)                                      /*__fn__*/
{
    if (agc == 2)
    {
        if (pc_mv(*agv , *(agv+1) ))
             return (1);
        else
            return(0);
    }

    tm_printf("Usage:  RENAME PATH NEWNAME \n");
    return (0);
}


/* CD PATH */
int docwd(int agc, char **agv)                                      /*__fn__*/
{
    char lbuff[100];

    if (agc == 1)
    {
        if (pc_set_cwd(*agv))
            return(1);
        else
        {
            tm_printf("?\n");
            return(0);
        }
    }
    else
    {
        if (pc_pwd(*agv,lbuff))
        {
            tm_printf_2("%s\n", lbuff);
            return(1);
        }
        else
        {
            tm_printf("?\n");
            return(0);
        }
    }
}


/* DIR PATH */
int dols(int agc, char **agv)                                      /*__fn__*/
{
    int fcount;
    char *ppath;
    dword blocks_total, blocks_free;
    dword nfree;

    ppath = 0;

    if (agc == 1)
        ppath = *agv;
    else
    {
        /* get the working dir of the default dir */
        if (pc_pwd("",(char *)shell_buf))
        {
            ppath = (char *)shell_buf;
            /* If not the root add a \\ */
            if (!(ppath[1] == '\\' && ppath[2] == '\0'))
                tc_strcat(ppath, "\\");
#if (VFAT)
            tc_strcat(ppath, "*");
#else
            tc_strcat(ppath, "*.*");
#endif
        }
    }
    /* These two lines added to make DIR A: display DIR A:*.* */
    if (ppath[1] == ':' && ppath[2] == '\0')
        tc_strcat(ppath,"*.*");


    if (ppath)
    {
        /* ======================================== */
        /* These two lines added to make DIR A: display DIR A:*.* */
        if (ppath[1] == ':' && ppath[2] == '\0')
            tc_strcat(ppath,"*.*");
        /* End.. of change */
        /* ======================================== */
        /* Now do the dir */
        fcount = pc_seedir(ppath);

        /* And print the bytes remaining */
        nfree = pc_free(ppath, &blocks_total, &blocks_free);
        tm_printf_3("       %-6d File(s)   %-8ld Bytes free\n", fcount,\
                nfree );
    }
    else
        tm_printf("Usage: DIR PATH\n");

    return(1);
}


/* List directory, and return number of matching file */
/* List directory, and return number of matching file */
/* List directory, and return number of matching file */
int pc_seedir(char *path)                                          /*__fn__*/
{
    char *dirstr;
    int fcount = 0;
    DSTAT statobj;

    /* Get the first match */
    if (pc_gfirst(&statobj, path))
    {
        while (TRUE)
        {
            fcount++;
            if (statobj.fattribute & AVOLUME)
                 dirstr = "<VOL>";
            else if (statobj.fattribute & ADIRENT)
                 dirstr = "<DIR>";
            else
                 dirstr = "     ";

            tm_printf_3("%-8s.%-3s", &(statobj.fname[0]), &(statobj.fext[0]));
            tm_printf_3(" %7ld %5s", statobj.fsize, dirstr);
            tm_printf_2(" %02d",(statobj.fdate >> 5 ) & 0xf); /* Month */
            tm_printf_2("-%02d",(statobj.fdate & 0x1f));      /* Day */
            tm_printf_2("-%02d",80 +((statobj.fdate >> 9) & 0xff)); /* Year */
            tm_printf_2(" %02d",(statobj.ftime >> 11) & 0x1f);    /* Hour */
            tm_printf_2(":%02d",(statobj.ftime >> 5) & 0x3f);    /* Minute */
#if (VFAT)
            tm_printf_2(" - %s\n", statobj.lfname);
#else
            tm_printf("  \n");
#endif

             /* Get the next */
             if (!pc_gnext(&statobj))
                 break;
        }
        /* Call gdone to free up internal resources used by statobj */
        pc_gdone(&statobj);
    }
    return(fcount);
}

/* CAT PATH */
int docat(int agc, char **agv)                                  /*__fn__*/
{
    PCFD fd;
    int nread;

    if (agc == 1)
    {
        if ((fd = po_open(*agv, (word)(PO_BINARY|PO_RDONLY),(word) (PS_IWRITE | PS_IREAD) ) ) < 0)
        {
            tm_printf_2("Cant open %s\n", *agv);
            return(0);
        }
        else
        {
            do
            {
                nread = po_read(fd,(byte*)shell_buf,512);
                    shell_buf[nread] = '\0';
                tm_printf((char *)shell_buf);
            }while(nread > 0);

            po_close(fd);
            return(1);
        }
    }
    else
    {
        tm_printf("Usage: CAT PATH\n");
        return(0);
    }
}


#if (INCLUDE_CHKDSK)
void check_disk(char *drive_id, int write_chains);

/*  */
int dochkdsk(int agc, char **agv)                                  /*__fn__*/
{
int write_chains;

    if (agc != 2)
    {
        tm_printf("Usage: CHKDSK DRIVE: WRITECHAINS\n");
        tm_printf("Example:CHKDSK A: 1\n");
        tm_printf("Runs chkdsk on A: writes lost chains\n");
        tm_printf("Example:CHKDSK A: 0\n");
        tm_printf("Runs chkdsk on A: does not write lost chains\n");
        return(0);
    }
    write_chains = (int) tc_atoi( *(agv+1) );
    check_disk(*agv, write_chains);
    return(0);
}
#endif


/* CAT PATH */
int dochsize(int agc, char **agv)                                  /*__fn__*/
{
    PCFD fd;
    long newsize;

    if (agc == 2)
    {
        if ((fd = po_open(*agv, (word)(PO_BINARY|PO_WRONLY),(word) (PS_IWRITE | PS_IREAD) ) ) < 0)
        {
            tm_printf_2("Cant open %s\n", *agv);
            return(0);
        }
        newsize = tc_atol( *(agv+1) );
        if (po_chsize(fd, newsize) != 0)
            tm_printf("Change size function failed\n");
        po_close(fd);
        return(1);
    }
    else
    {
        tm_printf("Usage: CHSIZE PATH NEWSIZE\n");
        return(0);
    }
}


/* COPY PATH PATH */
int docopy(int agc, char **agv)                                 /*__fn__*/
{
    PCFD in_fd;
    PCFD out_fd;
    word nread;
    BOOLEAN forever = TRUE;         /* use this for while(forever) to quiet anal compilers */

    if (agc == 2)
    {
        if ((in_fd = po_open(*agv,(word) (PO_BINARY|PO_RDONLY),(word) (PS_IWRITE | PS_IREAD) ) ) < 0)
        {
            tm_printf_2("Cant open %s\n", *agv);
            return(0);
        }
        if ((out_fd = po_open(*(agv+1),(word) (PO_BINARY|PO_WRONLY|PO_CREAT),(word) (PS_IWRITE | PS_IREAD) ) ) < 0)
        {
            tm_printf_2("Cant open %s\n", *(agv+1));
            return(0);
        }
        while (forever)
        {
            nread = (word)po_read(in_fd,(byte*)shell_buf,1024);
            if (nread > 0 && nread != (word)~0)
            {
                if (po_write(out_fd,(byte*)shell_buf,nread) != nread)
                {
                    tm_printf("Write failure\n");
                    break;
                }
            }
            else
                break;
        }
        po_close(in_fd);
        po_close(out_fd);
        return(1);
    }
    else
    {
        tm_printf("Usage: COPY FROMPATH TOPATH\n");
        return(0);
    }
}

/* DIFF PATH PATH */
int dodiff(int agc, char **agv)                                  /*__fn__*/
{
    PCFD in_fd;
    PCFD in_fd1;
    int nread;
    int nread1;
    int i;
    char buff[256];
    char buff1[256];
    BOOLEAN forever = TRUE;         /* use this for while(forever) to quiet anal compilers */

    if (agc == 2)
    {
        if ((in_fd = po_open(*agv, (PO_BINARY|PO_RDONLY), (PS_IWRITE | PS_IREAD) ) ) < 0)
        {
            tm_printf_2("Cant open %s\n", *agv);
            return(0);
        }
        if ((in_fd1 = po_open(*(agv+1), (PO_BINARY|PO_RDONLY), (PS_IWRITE | PS_IREAD) ) ) < 0)
        {
            tm_printf_2("Cant open %s\n", *(agv+1));
            return(0);
        }
        while (forever)
        {
            nread = po_read(in_fd,(byte*)buff,(word)255);
            if (nread > 0)
            {
                nread1 = po_read(in_fd1,(byte*)buff1,(word)nread);
                if (nread1 != nread)
                {
difffail:
                    tm_printf("Files are different\n");
                    po_close (in_fd);
                    po_close (in_fd);
                    return(0);
                }
                for(i = 0; i < nread; i++)
                {
                    if (buff[i] != buff1[i])
                        goto difffail;
                }
            }
            else
                break;
        }
        nread1 = po_read(in_fd1,(byte*)buff1,(word)nread);
        if (nread1 <= 0)
            tm_printf_3("(%s) (%s) Files are the same\n", *agv, *(agv+1));
        else
        {
            tm_printf_3("%s is larger than %s\n", *(agv+1), *agv);
            goto difffail;
        }
        po_close(in_fd);
        po_close(in_fd1);
        return(1);
   }
   else
   {
       tm_printf("Usage: DIFF PATH PATH\n");
   }
    return (0);
}


/* FILLFILE PATH PATTERN NTIMES */
int dofillfile(int agc, char **agv)                                 /*__fn__*/
{
    PCFD out_fd;
    char  workbuf[255];
    word bufflen;
    int ncopies;

    if (agc == 3)
    {
        ncopies = (int) tc_atoi( *(agv+2) );
        if (!ncopies)
        {
             tm_printf("NTIMES is Invalid., Check your pattern (try quotes)\n");
             return(0);
        }

        if ((out_fd = po_open(*agv,(word) (PO_BINARY|PO_WRONLY|PO_CREAT),(word) (PS_IWRITE | PS_IREAD) ) ) < 0)
        {
            tm_printf_2("Cant open %s\n", *agv);
            return(0);
        }
        tc_strcpy(workbuf, *(agv+1));
        tc_strcat(workbuf, "\r\n");
        bufflen = (word) tc_strlen(workbuf);

        while (ncopies--)
        {
            if (po_write(out_fd,(byte*)workbuf,bufflen) != bufflen)
            {
                tm_printf("Write failure\n");
                po_close(out_fd);
                return(0);
            }
        }
        po_close(out_fd);
        return(1);
    }
    else
    {
        tm_printf("Usage: FILLFILE PATH PATTERN int\n");
        return(0);
    }
}

/* STAT PATH */
int dostat(int agc, char **agv)                                    /*__fn__*/
{
struct stat st;
    if (agc == 1)
    {
        if (pc_stat(*agv, &st)==0)
        {
            tm_printf_3("DRIVENO: %02d SIZE: %7ld", st.st_dev, st.st_size);
            tm_printf_3(" DATE:%02d-%02d",(st.st_atime.date >> 5 ) & 0xf,/* Month */(st.st_atime.date & 0x1f)/* Day */);
            tm_printf_2("-%02d",80 +((st.st_atime.date >> 9) & 0xff)); /* Year */
            tm_printf_3("  TIME:%02d:%02d\n",(st.st_atime.time >> 11) & 0x1f,/* Hour */(st.st_atime.time >> 5) & 0x3f); /* Minute */
            tm_printf_3("OPTIMAL BLOCK SIZE: %7ld FILE size (BLOCKS): %7ld\n",st.st_blksize,st.st_blocks);
            tm_printf("MODE BITS :");
            if (st.st_mode&S_IFDIR)
                tm_printf("S_IFDIR|");
            if (st.st_mode&S_IFREG)
                tm_printf("S_IFREG|");
            if (st.st_mode&S_IWRITE)
                tm_printf("S_IWRITE|");
            if (st.st_mode&S_IREAD)
                tm_printf("S_IREAD\n");
            tm_printf("\n");

             return (1);
        }
        else
        {
            tm_printf("FSTAT failed\n");
            return(0);
        }
    }
    tm_printf("Usage: FSTAT D:PATH\n");
    return (0);
}

/* FORMAT D:*/
int doformat(int agc, char **agv)                                    /*__fn__*/
{
char buf[10];
#if (ERTFS_SA)
    if (agc == 1)
    {
        tm_printf_2("Are you sure you want to format %s [Y/N] >: ", *agv);
        tm_gets(buf);
        if ((buf[0] != 'Y' && buf[0] != 'y') )
           return (0);
#else
 char working_buffer[100];

    if (agc == 1)
    {
        tc_sprintf(working_buffer,
                   "Are you sure you want to format %s [Y/N] >: ", *agv);
        tm_cputs(working_buffer);
        tm_gets(buf);
        if ((buf[0] != 'Y' && buf[0] != 'y') )
           return (0);
#endif
        if (pc_format(*agv))
        {
            tm_printf("Format Succeeded\n");
            return(0);
        }
        else
        {
            tm_printf("Format Failed\n");
            return(0);
        }
    }
    tm_printf("Usage: FORMAT D:\n");
    return (0);
}


/* GETATTR PATH*/
int dogetattr(int agc, char **agv)                                    /*__fn__*/
{
byte attr;

    if (agc == 1)
    {
        if (pc_get_attributes(*agv, &attr))
        {
            tm_printf("Attributes: ");
            if (attr & ARDONLY)
                tm_printf("ARDONLY|");
            if (attr & AHIDDEN)
                tm_printf("AHIDDEN|");
            if (attr & ASYSTEM)
                tm_printf("ASYSTEM|");
            if (attr & AVOLUME)
                tm_printf("AVOLUME|");
            if (attr & ADIRENT)
                tm_printf("ADIRENT|");
            if (attr & ARCHIVE)
                tm_printf("ARCHIVE|");
            if (attr == ANORMAL)
                tm_printf("NORMAL FILE (No bits set)");
            tm_printf("\n");
            return(0);
        }
        else
        {
            tm_printf("get attributes failed\n");
            return(0);
        }
    }
    tm_printf("Usage: GETATTR D:PATH\n");
    return (0);
}

/* GETATTR PATH*/
int dosetattr(int agc, char **agv)                                    /*__fn__*/
{
byte attr;

    attr = 0;
    if (agc == 2)
    {
        if (!pc_get_attributes(*agv, &attr))
        {
            tm_printf("Can't get attributes\n");
            return(0);
        }

        if (tc_strcmp(*(agv+1),"RDONLY")==0)
            attr |= ARDONLY;
        else if (tc_strcmp(*(agv+1),"HIDDEN")==0)
            attr |= AHIDDEN;
        else if (tc_strcmp(*(agv+1),"SYSTEM")==0)
            attr |= ASYSTEM;
        else if (tc_strcmp(*(agv+1),"ARCHIVE")==0)
            attr |= ARCHIVE;
        else if (tc_strcmp(*(agv+1),"NORMAL")==0)
            attr =  ANORMAL;
        else
            goto usage;

        if (pc_set_attributes(*agv, attr))
            return(0);
        else
        {
            tm_printf("Set attributes failed\n");
            return(0);
        }
    }
usage:
    tm_printf("Usage: SETATTR D:PATH RDONLY|HIDDEN|SYSTEM|ARCHIVE|NORMAL\n");

    return (0);
}

BOOLEAN pc_gets(int fd, char *buf)                                     /*__fn__*/
{
int i;
char c;
int ncopied = 0;

    /* We use ncopied to throw away any leading/ trailing newlines */
    *buf = '\0';

    for (i = 0; i < 80; i++)
    {
        if (po_read(fd, (byte*) &c, 1) != 1)
            return(FALSE);
        if (c == '\n' || c == '\r')
        {
            if (ncopied)
                return(TRUE);
        }
        else
        {
            *buf++ = c;
            *buf = '\0';
            ncopied += 1;
        }
    }
    return(FALSE);
}

/* Return 1 if buffer starts with the string in buffer */
int compare(char *constant, char *buffer)                           /*__fn__*/
{
    if (!*constant)
        return(0);

    while (*constant && *buffer == *constant)
    {
        buffer++;
        constant++;
    }
    if (!*constant)      /* If at \0 we found a match */
        return(1);
    else
        return(0);
}

/* Long to Decimal converter */
/* Note dest buffer must hold at least 15 bytes */
void int_tostring(long num, char *dest)                              /*__fn__*/
{
    long digit;
    char *olddest;
    char *p;
    int base;

    olddest = dest;

    base = 10;

    dest += 15;
    *dest = '\0';

    /* Convert num to a string going from dest[15] backwards */
    /* Nasty little ItoA algorith */
    do
    {
        digit = num % base;
        *(--dest) =
          (char)(digit<10 ? (char)(digit + '0') : (char)((digit-10) + 'A'));
        num = num / base;
    }
    while (num);

    /* Now put the converted string at the beginning of the buffer */
    for (p = olddest; *dest;)
        *p++ = *dest++;
    *p = '\0';
}



#if (USE_CDFS)

/* DSKOPEN PATH */
int cddodskop(int agc, char **agv)                                    /*__fn__*/
{
    if (agc == 1)
    {
        if (cd_dskopen(*agv))
        {
            cddoselect(agc, agv);
            return(1);
        }
        else
        {
            tm_printf_2("Can't open disk %s\n",*agv);
            return(0);
        }
    }
    tm_printf("Usage: DSKOPEN D:\n");
    return(0);
}


/* DSKCLOSE PATH */
int cddodskcl(int agc, char **agv)                                /*__fn__*/
{
    if (agc == 1)
    {
        cd_dskclose(*agv);
    }
    else
        tm_printf("Usage: DSKCLOSE D: \n");
    return(1);
 }

/* DSKSEL PATH */
int cddoselect(int agc, char **agv)                                   /*__fn__*/
{

    if (agc == 1)
    {
        if (cd_set_default_drive(*agv))
            return(1);
        else
        {
            tm_printf("?\n");
            return(0);
        }
    }
    else
    {
         tm_printf("Usage: DSKSELECT D: \n");
         return(0);
    }
}

/* CD PATH */
int cddocwd(int agc, char **agv)                                      /*__fn__*/
{
char lbuf[255];
    if (agc == 1)
    {
        if (cd_scwd(*agv))
            return(1);
        else
            return(0);
    }
    else
    {
        lbuf[0] = '\0';
        if (cd_gcwd(lbuf))
        {
            tm_printf_2("%s\n",lbuf);
            return (1);
        }
        else
        {
            tm_printf("path error\n");
            return(0);
        }
    }
}


/* DIR PATH */
int cddols(int agc, char **agv)                                      /*__fn__*/
{
    char *dirstr;
    CD_DSTAT dirent;
    char lbuf[255];

    if (agc==1)
        strcpy(lbuf, *agv);
    else
        strcpy(lbuf, "*.*");

    if (!cd_gfirst(&dirent,lbuf))
        return(0);
    do
    {
        if (dirent.dir.file_flags & FF_DIRECTORY)
            dirstr = "<DIR>";
        else
            dirstr = "     ";

        if ((dirent.dir.len_fi == 1) && (dirent.dir.file_id[0] == 0))
        {
            dirent.dir.file_id[0] = '.';
            dirent.dir.file_id[1] = 0;
        }
        if ((dirent.dir.len_fi == 1) && (dirent.dir.file_id[0] == 1))
        {
            dirent.dir.file_id[0] = '.';
            dirent.dir.file_id[1] = '.';
            dirent.dir.file_id[2] = 0;
        }

        tm_printf_2("%-15.15s ",dirent.dir.file_id);
        tm_printf_2("%-5.5s ",  dirstr);
        tm_printf_2("%7ld ",    dirent.dir.data_len);
        tm_printf_2("%02d-",    dirent.dir.record_time.month);
        tm_printf_2("%02d-",    dirent.dir.record_time.day);
        tm_printf_2("%02d ",    dirent.dir.record_time.year);
        tm_printf_2("%02d:",    dirent.dir.record_time.hour);
        tm_printf_2("%02d:",    dirent.dir.record_time.min);
        tm_printf_2("%02d\n",   dirent.dir.record_time.sec);

    } while (cd_gnext(&dirent,lbuf));

    cd_gdone(&dirent);
    return(1);
}

/* CAT PATH */
int cddocat(int agc, char **agv)                                  /*__fn__*/
{
    CDFD fd;
    int n_read;
    char buff[42];
    unsigned char forever = TRUE;         /* use this for while(forever) to quiet anal compilers */


    if (agc == 1)
    {
        fd=cd_open(*agv);

        if (fd < 0)
        {
            tm_printf_2("Cant open %s\n", *agv);
            return(0);
        }
        else
        {
            while (forever)
            {
                n_read = cd_read(fd, (byte *)buff, 40);
                if (n_read > 0)
                {
                    buff[n_read] = '\0';
                    tm_printf_2("%s",buff);
                }
                else
                    break;
            }
            cd_close(fd);
            return(1);
        }
    }
    else
    {
        tm_printf("Usage: CAT PATH\n");
        return(0);
    }
}

#define ZERO 0
#if (ZERO)
/* READ PATH */
int cddoread(int agc, char **agv)                                  /*__fn__*/
{
    CDFD fd;
    word n_read;
    BOOLEAN forever = TRUE;         /* use this for while(forever) to quiet anal compilers */


    if (agc == 1)
    {
        fd=cd_open(*agv);

        if (fd < 0)
        {
            tm_printf_2("Cant open %s\n", *agv);
            return(0);
        }
        else
        {
            while (forever)
            {
                n_read = cd_read(fd, (byte *)read_buf, (word) 16384);
                if ( (n_read != 0) && (n_read <= 16384)  )
                {
                    tm_printf(".");
                }
                else
                {
                    tm_printf("\n");
                    break;
                }
            }
            cd_close(fd);
            return(1);
        }
    }
    else
    {
        tm_printf("Usage: READ PATH\n");
        return(0);
    }
}



/* COPY CDFILE DOSFILE */
int cddocopy(int agc, char **agv)                                  /*__fn__*/
{
    BOOLEAN is_wild = FALSE;
    CD_DSTAT dirent;
    char *p;
    char *p2;
    char *last_s;
    char tofile[255];
    char from_dir[255];
    char from_file[255];

    from_dir[0] = '\0';

    if (agc == 2)
    {

        /* See if we have a wild card */
        p = *agv;
        while (*p)
            {if (*p == '*' || *p == '?'){is_wild = TRUE; break;} p++;}
        if (is_wild)
        {
            /* Copy the source path into from dir. Remember the location just
               past the lat \ character. Later on we cat the file to it to
               create the source file name. If there is no '\' this will all
               be harmless */
            p = *agv;
            p2 = &from_dir[0];
            last_s = &from_dir[0];
            while (*p)
            {
                *p2++ = *p;
                if ((*p == BACKSLASH) || (*p == ':'))
                    last_s = p2;
                p++;
            }
            *last_s = '\0';

            if (!cd_gfirst(&dirent,*agv))
                return(FALSE);
            do
            {
                if (!(dirent.dir.file_flags & FF_DIRECTORY))
                {
                    strcpy(tofile, *(agv+1));
                    strcat(tofile, "\\");
                    strcat(tofile, dirent.dir.file_id);
                    strcpy(from_file, from_dir);
                    strcat(from_file, dirent.dir.file_id);
                    if (!copy_one_file(tofile,from_file))
                    {
                        cd_gdone(&dirent);
                        return(FALSE);
                    }
                }
            } while (cd_gnext(&dirent,*agv));
            cd_gdone(&dirent);
        }
        else
        {
            if (!copy_one_file(*(agv+1), *agv))
                return(0);
        }
    }
    else
    {
        tm_printf("Usage: COPY CDPATH OSPATH\n");
        return(0);
    }
    return(1);
}

/* READ PATH */
BOOLEAN copy_one_file(char *to, char *from)                             /*__fn__*/
{
    CDFD fd;
    int fi;
    word n_read;
    BOOLEAN forever = TRUE;         /* use this for while(forever) to quiet anal compilers */
    int do_dot;

    fd=cd_open(from);
    if (fd < 0)
    {
        tm_printf_2("Cant open %s\n", from);
        return(FALSE);
    }
    if ( (fi = open(to,O_WRONLY|O_BINARY|O_CREAT|O_TRUNC, S_IREAD | S_IWRITE)) < 0)        /* msc open */
    {
        tm_printf_2("Cant creat %s\n",to);
        cd_close(fd);
        return(FALSE);
    }
    tm_printf_2("%s\n", from);
    do_dot = 2;
    while (forever)
    {

        cd_read(fd, (byte *)read_buf, (word)32768L);
        if((n_read != 0xffff) && (n_read > 0))
        {
            if (!--do_dot)
            {
                tm_printf(".");
                do_dot = 2;
            }
            if ( (unsigned)write (fi,read_buf,n_read) != n_read)
            {
                tm_printf("\nWrite error\n");
                close(fi);
                cd_close(fd);
                return (FALSE);
            }
        }
        else
        {
            close(fi);
            cd_close(fd);
            tm_printf("\n");
            break;
        }
    }
    return(TRUE);
}

#endif // ZERO
#endif // CDFS

#else
static unsigned char dummy = 0;
#endif /*FAT_SUPPORT*/
