/*
CQ=>ULive00795961-Support for SNAPSHOT profiling in ucos wrapper v1.47 
CQ=>ULive01296506 - Stack profiling and bootup profiling support in ucos v1.54_CI_006
*/

#include <stdio.h>

#if defined UCOS_WRAP_DBG_RESOURCE_SNAPSHOT

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <asm/param.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <stdarg.h>
#include <dirent.h>
#include <grp.h>
#include <pwd.h>

#include "ucos.h"
#include "ucos_dbg.h"


#define HASHSIZE        16	/* power of 2 */
#define HASH(x)         ((x) & (HASHSIZE - 1))

#define NAMESIZE        16
#define NAMELENGTH      "15"

typedef int (*cmp_t)(void*,void*);      /* for function pointer casts */


/*****************************/
/****** Show processes *******/
/*****************************/

#define SHIM_TOP_MAX_LINES 20
#define TOP_PROFILE_TIME   1000000 /*in microseconds*/
/*#define DEFINES_MAIN 1*/

/*
ld	cutime, cstime, priority, nice, timeout, it_real_value, rss,
c	state,
d	ppid, pgrp, session, tty, tpgid,
s	signal, blocked, sigignore, sigcatch,
lu	flags, min_flt, cmin_flt, maj_flt, cmaj_flt, utime, stime,
lu	rss_rlim, start_code, end_code, start_stack, kstk_esp, kstk_eip,
lu	start_time, vsize, wchan, nswap, cnswap,
*/

/* Basic data structure which holds all information we can get about a process.
 * (unless otherwise specified, fields are read from /proc/#/stat)
 *
 * Most of it comes from task_struct in linux/sched.h
 */
typedef struct proc_s
{
#ifdef SIGNAL_STRING
  char
    /* Linux 2.1.7x and up have more signals. This handles 88. */
    signal[24],			/* mask of pending signals */
    blocked[24],		/* mask of blocked signals */
    sigignore[24],		/* mask of ignored signals */
    sigcatch[24];		/* mask of caught  signals */
#else
  long long
    /* Linux 2.1.7x and up have more signals. This handles 64. */
    signal,			/* mask of pending signals */
    blocked,			/* mask of blocked signals */
    sigignore,			/* mask of ignored signals */
    sigcatch;			/* mask of caught  signals */
#endif
  long cutime,			/* cumulative utime of process and reaped children */
    cstime,			/* cumulative stime of process and reaped children */
    priority,			/* kernel scheduling priority */
    timeout,			/* ? */
    nice,			/* standard unix nice level of process */
    rss,			/* resident set size from /proc/#/stat */
    it_real_value,		/* ? */
    /* the next 7 members come from /proc/#/statm */
    size,			/* total # of pages of memory */
    resident,			/* number of resident set (non-swapped) pages (4k) */
    share,			/* number of pages of shared (mmap'd) memory */
    trs,			/* text resident set size */
    lrs,			/* shared-lib resident set size */
    drs,			/* data resident set size */
    dt;				/* dirty pages */
  unsigned long
    /* FIXME: are these longs? Maybe when the alpha does PCI bounce buffers */
    vm_size,			/* same as vsize in kb */
    vm_lock,			/* locked pages in kb */
    vm_rss,			/* same as rss in kb */
    vm_data,			/* data size */
    vm_stack,			/* stack size */
    vm_exe,			/* executable size */
    vm_lib,			/* library size (all pages, not just used ones) */
    vsize,			/* number of pages of virtual memory ... */
    rss_rlim,			/* resident set size ... ? */
    flags,			/* kernel flags for the process */
    min_flt,			/* number of minor page faults since process start */
    maj_flt,			/* number of major page faults since process start */
    cmin_flt,			/* cumulative min_flt of process and child processes */
    cmaj_flt,			/* cumulative maj_flt of process and child processes */
    nswap,			/* ? */
    cnswap,			/* cumulative nswap ? */
    utime,			/* user-mode CPU time accumulated by process */
    stime,			/* kernel-mode CPU time accumulated by process */
    start_code,			/* address of beginning of code segment */
    end_code,			/* address of end of code segment */
    start_stack,		/* address of the bottom of stack for the process */
    kstk_esp,			/* kernel stack pointer */
    kstk_eip,			/* kernel stack pointer */
    start_time,			/* start time of process -- seconds since 1-1-70 */
    wchan;			/* address of kernel wait channel proc is sleeping in */
  int lproc;			/* last processor */
  struct proc_s *l,		/* ptrs for building arbitrary linked structs */
   *r;				/* (i.e. singly/doubly-linked lists and trees */
  char **environ,		/* environment string vector (/proc/#/environ) */
  **cmdline;			/* command line string vector (/proc/#/cmdline) */
  char
    /* Be compatible: Digital allows 16 and NT allows 14 ??? */
    ruser[16],			/* real user name */
    euser[16],			/* effective user name */
    suser[16],			/* saved user name */
    fuser[16],			/* filesystem user name */
    rgroup[16],			/* real group name */
    egroup[16],			/* effective group name */
    sgroup[16],			/* saved group name */
    fgroup[16],			/* filesystem group name */
    cmd[16];			/* basename of executable file in call to exec(2) */
  int ruid, rgid,		/* real      */
    euid, egid,			/* effective */
    suid, sgid,			/* saved     */
    fuid, fgid,			/* fs (used for file access only) */
    pid,			/* process id */
    ppid,			/* pid of parent process */
    pgrp,			/* process group id */
    session,			/* session id */
    tty,			/* full device number of controlling terminal */
    tpgid;			/* terminal process group id */
  int rt_prio;
  int sched_policy;
  float pcpu;		/* %CPU usage (is not filled in by readproc!!!) */
  char state;			/* single-char code for process state (S=sleeping) */
} proc_t;

#define JT unsigned long

/* External functions */
void ShowProcesses (char *buf,unsigned int buffer_size, OS_DISPLAY_TYPE display_type, int file_handle);



#if 0
char *group_from_gid (gid_t gid);
void bad_user_access_length ();
void register_sort_function (int dir, cmp_t func);
int mult_lvl_cmp(void* a, void* b);
float get_elapsed_time (void);
char *scale_k (int k, int width, int unit);
char *scale_time (int time, int width);
char *status (proc_t * task);
int make_header (void);
int uptime (double *uptime_secs, double *idle_secs);
int four_cpu_numbers (JT * uret, JT * nret, JT * sret, JT * iret);
#endif

/* Internal variables */

static int ucos_file_handle = -1;
static OS_DISPLAY_TYPE ucos_display_type = 0x00;
static char* ucos_log_buffer = NULL;
static unsigned int ucos_log_buffer_size = 0;
static unsigned int ucos_log_len = 0;




#ifndef PAGE_SHIFT
#define PAGE_SHIFT 12
#endif
int CL_pg_shift = (PAGE_SHIFT - 10);
int CL_wchan_nout = -1;

#define BAD_OPEN_MESSAGE                                        \
"Error: /proc must be mounted\n"                                \
"  To mount /proc at boot you need an /etc/fstab line like:\n"  \
"      /proc   /proc   proc    defaults\n"                      \
"  In the meantime, mount /proc /proc -t proc\n"

/* openproc/readproctab:
 *   
 * Return PROCTAB* / *proc_t[] or NULL on error ((probably) "/proc" cannot be
 * opened.)  By default readproc will consider all processes as valid to parse
 * and return, but not actually fill in the cmdline, environ, and /proc/#/statm
 * derived memory fields.
 *
 * `flags' (a bitwise-or of PROC_* below) modifies the default behavior.  The
 * "fill" options will cause more of the proc_t to be filled in.  The "filter"
 * options all use the second argument as the pointer to a list of objects:
 * process status', process id's, user id's, and tty device numbers.  The third
 * argument is the length of the list (currently only used for lists of user
 * id's since unsigned short[] supports no convenient termination sentinel.)
 */
#define PROC_FILLANY 0		/* either stat or status will do */
#define PROC_FILLMEM 0x1	/* read statm into the appropriate proc_t entries */
#define PROC_FILLCMD 0x2	/* alloc and fill in `cmdline' part of proc_t */
#define PROC_FILLENV 0x4	/* alloc and fill in `environ' part of proc_t */
#define PROC_FILLUSR 0x8	/* resolve user id number -> user name via passwd */
#define PROC_FILLSTATUS 0x10
#define PROC_FILLSTAT 0x20
#define PROC_FILLBUG 0x3f	/* No idea what we need */


/* Obsolete, consider only processes with one of the passed: */
#define PROC_PID     0x100	/* process id numbers ( 0   terminated) */
#define PROC_TTY     0x200	/* ctty device nos.   ( 0   terminated) */
#define PROC_UID     0x400	/* user id numbers    ( length needed ) */
#define PROC_STAT    0x800	/* status fields      ('\0' terminated) */
#define PROC_ANYTTY  0x1000	/* proc must have a controlling terminal */


#define STAT_FILE    "/proc/stat"
static int stat_fd = -1;
#define UPTIME_FILE  "/proc/uptime"
static int uptime_fd = -1;
#define LOADAVG_FILE "/proc/loadavg"
static int loadavg_fd = -1;
#define MEMINFO_FILE "/proc/meminfo"
static int meminfo_fd = -1;
static char buf[1024];

/* This macro opens filename only if necessary and seeks to 0 so
 * that successive calls to the functions are more efficient.
 * It also reads the current contents of the file into the global buf.
 */
#define FILE_TO_BUF(filename, fd) do{                           \
    static int n1;                                               \
    if (fd == -1 && (fd = open(filename, O_RDONLY)) == -1) {    \
        fprintf(stderr, BAD_OPEN_MESSAGE);                      \
        close(fd);                                              \
        _exit(1);                                               \
    }                                                           \
    lseek(fd, 0L, SEEK_SET);                                    \
    if ((n1 = read(fd, buf, sizeof buf - 1)) < 0) {              \
        perror(filename);                                       \
        close(fd);                                              \
        fd = -1;                                                \
        return 0;                                               \
    }                                                           \
    buf[n1] = '\0';                                              \
}while(0)

#define SET_IF_DESIRED(x,y)  if(x) *(x) = (y)	/* evals 'x' twice */


#define DEFAULT_SHOW    "AbcDg[hIjklMnoTP|qrsuzyV{EFWX"
#define ABBREV_DEV  1		/* remove /dev/         */
#define MAXLINES 2048

/* flags for each possible field. At the moment up to 30 are supported */
enum
{
  P_PID, P_PPID, P_EUID, P_EUSER,
  P_PCPU, P_PMEM, P_TTY, P_PRI,
  P_NICE, P_PAGEIN, P_TSIZ, P_DSIZ,
  P_SIZE, P_TRS, P_SWAP, P_SHARE,
  P_A, P_WP, P_DT, P_RSS,
  P_WCHAN, P_STAT, P_TIME, P_COMMAND,
  P_LCPU, P_FLAGS, P_RTPRIO,
  P_SCHPOL, P_END
};

enum meminfo_row
{ meminfo_main = 0,
  meminfo_swap
};

enum meminfo_col
{ meminfo_total = 0, meminfo_used, meminfo_free,
  meminfo_shared, meminfo_buffers, meminfo_cached
};

/* PROCTAB: data structure holding the persistent information readproc needs
 * from openproc().  The setup is intentionally similar to the dirent interface
 * and other system table interfaces (utmp+wtmp come to mind).
 */
typedef struct
{
  DIR *procfs;
  int flags;
  pid_t *pids;			/* pids of the procs */
  dev_t *ttys;			/* devnos of the cttys */
  uid_t *uids;			/* uids of procs */
  int nuid;			/* cannot really sentinel-terminate unsigned short[] */
  char *stats;			/* status chars (actually output into /proc//stat) */
} PROCTAB;

/* This structure stores some critical information from one frame to
   the next. mostly used for sorting. Added cumulative and resident fields. */
struct save_hist
{
  int ticks;
  int pid;
  float pcpu;
  int utime;
  int stime;
};

/* corresponding headers */
char *headers[] = {
  "  PID ", " PPID ", " UID ",
  "USER     ", "%CPU ", "%MEM ",
  "TTY      ", "PRI ", " NI ",
  "PAGEIN ", "TSIZE ", "DSIZE ",
  " SIZE ", " TRS ", "SWAP ",
  "SHARE ", "  A ", " WP ",
  "  D ", " RSS ", "WCHAN     ",
  "STAT ", "  TIME ", "COMMAND",
  "LC ",
  "   FLAGS ", "RTPRI ", "SCH_POL "
};

/* corresponding field desciptions */
char *headers2[] = {
  "Process Id", "Parent Process Id", "User Id",
  "User Name", "CPU Usage", "Memory Usage",
  "Controlling tty", "Priority", "Nice Value",
  "Page Fault Count", "Code Size (kb)", "Data+Stack Size (kb)",
  "Virtual Image Size (kb)", "Resident Text Size (kb)", "Swapped kb",
  "Shared Pages (kb)", "Accessed Page count", "Write Protected Pages",
  "Dirty Pages", "Resident Set Size (kb)", "Sleeping in Function",
  "Process Status", "CPU Time", "Command",
  "Last used CPU (expect this to change regularly)",
  "Task Flags (see linux/sched.h)", "RT Priority",
  "Scheduling Policy"
};

char *sysmap;
int pflags[30];
int sflags[10];
char Fields[256] = "";
char Header[MAXLINES];
int Numfields;
/* Maximum length to display of the command line of a process. */
unsigned Maxcmd;

int Cumulative = 0;
int show_cmd = 1;		/* show command name instead of commandline */
int monpids_max = 20;
pid_t monpids[11] = { 0 };
int monpids_index = 0;
int show_memory = 1;		/* show memory summary */
static int *cpu_mapping;
static int nr_cpu = 1;

int sort_depth = 0;
int sort_direction[10];     /* storage for 10 levels, but 4 would be plenty!*/
int (*sort_function[10])(void* a, void* b);

unsigned long Hertz;
static int init_Hertz_value (void) __attribute__ ((constructor));
void show_task_info (proc_t * task, int pmem);
unsigned show_meminfo (void);
/* Internal functions */
char *getTaskName(unsigned char posix_priority);
void do_stats (proc_t ** p, float elapsed_time, int pass);
void show_task_info (proc_t * task, int pmem);
unsigned show_meminfo (void);
proc_t **readproctab2 (int flags, proc_t ** tab, ...);
proc_t *readproc (PROCTAB * PT, proc_t * rbuf);
char **file2strvec (char *directory, char *what);
void stat2proc (char *S, proc_t * P);
void status2proc (char *S, proc_t * P, int fill);
void freeproc (proc_t * p);
void closeproc (PROCTAB * PT);
PROCTAB *openproc (int flags, ...);
static int init_Hertz_value (void);
unsigned read_total_main (void);
unsigned long long **meminfo (void);
int loadavg (double *av1, double *av5, double *av15);
int four_cpu_numbers (JT * uret, JT * nret, JT * sret, JT * iret);
int uptime (double *uptime_secs, double *idle_secs);
int make_header (void);
char *status (proc_t * task);
char *scale_time (int time, int width);
char *scale_k (int k, int width, int unit);
float get_elapsed_time (void);
int mult_lvl_cmp(void* a, void* b);
void register_sort_function (int dir, cmp_t func);
void bad_user_access_length (void);
int time_sort (proc_t **P, proc_t **Q);
int mem_sort (proc_t **P, proc_t **Q);
int pcpu_sort (proc_t **P, proc_t **Q);
char *group_from_gid (gid_t gid);
char *user_from_uid (uid_t uid);
static void *ucos_realloc (void *oldp, unsigned int size);
static void *ucos_calloc (void *pointer, int size);
static void *ucos_malloc (unsigned int size);
void statm2proc (char *s, proc_t * P);
void nulls2sep (char *str, int len, char sep);
int file2str (char *directory, char *what, char *ret, int cap);
void showprocsbase (void);







#ifdef DEFINES_MAIN
int main (int argc, char **argv);
#endif


static void *ucos_malloc (unsigned int size)
{
  void *p;

  if (size == 0)
    ++size;
  p = malloc (size);
  if (!p)
    {
      fprintf (stderr, "ucos_malloc: malloc(%d) failed", size);
      perror (NULL);
      exit (1);
    }
  return (p);
}

static void *ucos_calloc (void *pointer, int size)
{
  void *ret;
  if (pointer)
    free (pointer);
  if (!(ret = calloc (1, size)))
    {
      fprintf (stderr, "ucos_calloc: allocation error, size = %d\n", size);
      exit (1);
    }
  else
    {
      return ret;
    }
}

static void *ucos_realloc (void *oldp, unsigned int size)
{
  void *p;

  if (size == 0)
    ++size;
  p = realloc (oldp, size);
  if (!p)
    {
      fprintf (stderr, "ucos_realloc: realloc(%d) failed", size);
      perror (NULL);
      exit (1);
    }
  return (p);
}


static struct pwbuf
{
  uid_t uid;
  char name[NAMESIZE];
  struct pwbuf *next;
} *pwhash[HASHSIZE];

char *user_from_uid (uid_t uid)
{
  struct pwbuf **p;
  struct passwd *pw;

  p = &pwhash[HASH (uid)];
  while (*p)
    {
      if ((*p)->uid == uid)
	return ((*p)->name);
      p = &(*p)->next;
    }
  *p = (struct pwbuf *) ucos_malloc (sizeof (struct pwbuf));
  (*p)->uid = uid;
  if ((pw = getpwuid (uid)) == NULL)
    sprintf ((*p)->name, "#%d", uid);
  else
    sprintf ((*p)->name, "%-." NAMELENGTH "s", pw->pw_name);
  (*p)->next = NULL;
  return ((*p)->name);
}

static struct grpbuf
{
  gid_t gid;
  char name[NAMESIZE];
  struct grpbuf *next;
} *grphash[HASHSIZE];

char *group_from_gid (gid_t gid)
{
  struct grpbuf **g;
  struct group *gr;

  g = &grphash[HASH (gid)];
  while (*g)
    {
      if ((*g)->gid == gid)
	return ((*g)->name);
      g = &(*g)->next;
    }
  *g = (struct grpbuf *) malloc (sizeof (struct grpbuf));
  (*g)->gid = gid;
  if ((gr = getgrgid (gid)) == NULL)
    sprintf ((*g)->name, "#%d", gid);
  else
    sprintf ((*g)->name, "%-." NAMELENGTH "s", gr->gr_name);
  (*g)->next = NULL;
  return ((*g)->name);
}

int pcpu_sort (proc_t **P, proc_t **Q)
{
    if( (*P)->pcpu < (*Q)->pcpu ) return -1;
    if( (*P)->pcpu > (*Q)->pcpu ) return 1;
    return 0;
}

int mem_sort (proc_t **P, proc_t **Q)
{
    if( (*P)->resident < (*Q)->resident )      return -1;
    if( (*P)->resident > (*Q)->resident )      return 1;
    return 0;
}

int time_sort (proc_t **P, proc_t **Q)
{
    if (Cumulative) {
        if( ((*P)->cutime + (*P)->cstime + (*P)->utime + (*P)->stime) <
            ((*Q)->cutime + (*Q)->cstime + (*Q)->utime + (*Q)->stime) )
            return -1;
        if( ((*P)->cutime + (*P)->cstime + (*P)->utime + (*P)->stime) >
            ((*Q)->cutime + (*Q)->cstime + (*Q)->utime + (*Q)->stime) )
            return 1;
    } else {
        if( ((*P)->utime + (*P)->stime) < ((*Q)->utime + (*Q)->stime))
            return -1;
        if( ((*P)->utime + (*P)->stime) > ((*Q)->utime + (*Q)->stime))
            return 1;
    }
    return 0;
}

void bad_user_access_length (void)
{
}



void register_sort_function (int dir, cmp_t func)
{
    sort_function[sort_depth] = func;
    sort_direction[sort_depth++] = dir;
}


int mult_lvl_cmp(void* a, void* b) {
    int i, cmp_val;
    for(i = 0; i < sort_depth; i++) {
        cmp_val = sort_direction[i] * (*sort_function[i])(a,b);
        if (cmp_val != 0) {
            return cmp_val;
        }
    }
    return 0;
}


/*
 * Finds the current time (in microseconds) and calculates the time
 * elapsed since the last update. This is essential for computing
 * percent CPU usage.
 */
float get_elapsed_time (void)
{
  struct timeval curr_time;
  static struct timeval oldtime;
  struct timezone timez;
  float elapsed_time;

  gettimeofday (&curr_time, &timez);
  elapsed_time = (float)(curr_time.tv_sec - oldtime.tv_sec)
    + (float) (curr_time.tv_usec - oldtime.tv_usec) / 1000000.0;
  oldtime.tv_sec = curr_time.tv_sec;
  oldtime.tv_usec = curr_time.tv_usec;
  return (elapsed_time);
}


/*   scale_k(k,width,unit)  - interprets k as a count, formats to fit width.
                            if unit is 0, k is a byte count; 1 is a kilobyte
			    count; 2 for megabytes; 3 for gigabytes.
*/
char *scale_k (int k, int width, int unit)
{
  /* kilobytes, megabytes, gigabytes, too-big-for-int-bytes */
  static double scale[] = { 1024, 1024 * 1024, 1024 * 1024 * 1024, 0 };
  /* kilo, mega, giga, tera */
  static char unitletters[] = { 'K', 'M', 'G', 'T', 0 };
  static char buffer[100];
  char *up;
  double *dp;

  /* Try successively higher units until it fits */

  sprintf (buffer, "%d", k);
  if (strlen (buffer) <= width)
    return buffer;
  for (up = unitletters + unit, dp = scale; *dp; ++dp, ++up)
    {
      sprintf (buffer, "%.1f%c", k / *dp, *up);
      if (strlen (buffer) <= width)
	return buffer;
      sprintf (buffer, "%d%c", (int) (k / *dp), *up);
      if (strlen (buffer) <= width)
	return buffer;
    }

  /* Give up; give them what we got on our shortest attempt */
  return buffer;
}

/* Do the scaling stuff
   scale_time(time,width) - interprets curr_time in seconds, formats it to fit width

   Both return pointer to static char*.
*/
char *scale_time (int curr_time, int width)
{
  static char buffer[100];

  /* Try successively higher units until it fits */

  sprintf (buffer, "%d:%02d", curr_time / 60, curr_time % 60);	/* minutes:seconds */
  if (strlen (buffer) <= width)
    return buffer;
  curr_time /= 60;			/* minutes */
  sprintf (buffer, "%dm", curr_time);
  if (strlen (buffer) <= width)
    return buffer;

  curr_time /= 60; /* hours */
  sprintf (buffer, "%dh", curr_time);
  if (strlen (buffer) <= width)
    return buffer;

  curr_time /= 24;			/* days */
  sprintf (buffer, "%dd", curr_time);
  if (strlen (buffer) <= width)
    return buffer;

  curr_time /= 7;			/* weeks */
  sprintf (buffer, "%dw", curr_time);
  return buffer;			/* this is our last try; 
				   if it still doesn't fit, too bad. */

  /* :-) I suppose if someone has a SMP version of Linux with a few
     thousand processors, they could accumulate 18 years of CPU time... */

}

char *status (proc_t * task)
{
  static char buffer[4] = "   ";

  buffer[0] = task->state;
  if (task->rss == 0 && task->state != 'Z')
    buffer[1] = 'W';
  else
    buffer[1] = ' ';
  if (task->nice < 0)
    buffer[2] = '<';
  else if (task->nice > 0)
    buffer[2] = 'N';
  else
    buffer[2] = ' ';

  return (buffer);
}


/*
       * this adjusts the lines needed for the header to the current value
       */
int make_header (void)
{
  int i, j;

  j = 0;
  for (i = 0; i < strlen (Fields); i++)
    {
      if (Fields[i] < 'a')
	{
	  pflags[j++] = Fields[i] - 'A';
	  if (Fields[i] == 'U' && CL_wchan_nout == -1)
	    {
	      CL_wchan_nout = 0;
	      /* for correct handling of WCHAN fields, we have to do distinguish 
	       * between kernel versions */
	      /* get kernel symbol table, if needed */
	    }
	}
    }
  strcpy (Header, "");
  for (i = 0; i < j; i++) {
    strcat (Header, headers[pflags[i]]);
  }
  /* readjust window size ... */
  Maxcmd = 80 - strlen (Header) + 7;
  return (j);
}


/***********************************************************************/
int uptime (double *uptime_secs, double *idle_secs)
{
  double up = 0, idle = 0;

  FILE_TO_BUF (UPTIME_FILE, uptime_fd);
  if (sscanf (buf, "%lf %lf", &up, &idle) < 2)
    {
      fprintf (stderr, "bad data in " UPTIME_FILE "\n");
      return 0;
    }
  SET_IF_DESIRED (uptime_secs, up);
  SET_IF_DESIRED (idle_secs, idle);
  return up;			/* assume never be zero seconds in practice */
}

/***********************************************************************/

int four_cpu_numbers (JT * uret, JT * nret, JT * sret, JT * iret)
{
  static JT u, n, s, i;
  JT user_j, nice_j, sys_j, idle_j;

  FILE_TO_BUF (STAT_FILE, stat_fd);
  sscanf (buf, "cpu %lu %lu %lu %lu", &user_j, &nice_j, &sys_j, &idle_j);
  SET_IF_DESIRED (uret, user_j - u);
  SET_IF_DESIRED (nret, nice_j - n);
  SET_IF_DESIRED (sret, sys_j - s);
  SET_IF_DESIRED (iret, idle_j - i);
  u = user_j;
  n = nice_j;
  s = sys_j;
  i = idle_j;
  return 0;
}

#undef JT

/***********************************************************************/
int loadavg (double *av1, double *av5, double *av15)
{
  double avg_1 = 0, avg_5 = 0, avg_15 = 0;

  FILE_TO_BUF (LOADAVG_FILE, loadavg_fd);
  if (sscanf (buf, "%lf %lf %lf", &avg_1, &avg_5, &avg_15) < 3)
    {
      fprintf (stderr, "bad data in " LOADAVG_FILE "\n");
      exit (1);
    }
  SET_IF_DESIRED (av1, avg_1);
  SET_IF_DESIRED (av5, avg_5);
  SET_IF_DESIRED (av15, avg_15);
  return 1;
}

/************************************************************************
 * The following /proc/meminfo parsing routine assumes the following format:
 * [ <label> ... ]                              # header lines
 * [ <label> ] <num> [ <num> ... ]              # table rows
 * [ repeats of above line ]
 * 
 * Any lines with fewer <num>s than <label>s get trailing <num>s set to zero.
 * The return value is a NULL terminated unsigned** which is the table of
 * numbers without labels.  Convenient enumeration constants for the major and
 * minor dimensions are available in the header file.  Note that this version
 * requires that labels do not contain digits.  It is readily extensible to
 * labels which do not *begin* with digits, though.
 */
#define MAX_ROW 3		/* these are a little liberal for flexibility */
#define MAX_COL 7
unsigned long long **meminfo (void)
{
  static unsigned long long *row[MAX_ROW + 1];	/* row pointers */
  static unsigned long long num[MAX_ROW * MAX_COL];	/* number storage */
  char *p;
  char fieldbuf[12];		/* bigger than any field name or size in kb */
  int i, j, k;

  FILE_TO_BUF (MEMINFO_FILE, meminfo_fd);
  if (!row[0])			/* init ptrs 1st time through */
    for (i = 0; i < MAX_ROW; i++)	/* std column major order: */
      row[i] = num + MAX_COL * i;	/* A[i][j] = A + COLS*i + j */
  p = buf;
  for (i = 0; i < MAX_ROW; i++)	/* zero unassigned fields */
    for (j = 0; j < MAX_COL; j++)
      row[i][j] = 0;

  while (*p)
    {
      sscanf (p, "%11s%n", fieldbuf, &k);
      if (!strcmp (fieldbuf, "MemTotal:"))
	{
	  p += k;
	  sscanf (p, " %Ld", &(row[meminfo_main][meminfo_total]));
	  row[meminfo_main][meminfo_total] <<= 10;
	  while (*p++ != '\n');
	}
      else if (!strcmp (fieldbuf, "MemFree:"))
	{
	  p += k;
	  sscanf (p, " %Ld", &(row[meminfo_main][meminfo_free]));
	  row[meminfo_main][meminfo_free] <<= 10;
	  while (*p++ != '\n');
	}
      else if (!strcmp (fieldbuf, "MemShared:"))
	{
	  p += k;
	  sscanf (p, " %Ld", &(row[meminfo_main][meminfo_shared]));
	  row[meminfo_main][meminfo_shared] <<= 10;
	  while (*p++ != '\n');
	}
      else if (!strcmp (fieldbuf, "Buffers:"))
	{
	  p += k;
	  sscanf (p, " %Ld", &(row[meminfo_main][meminfo_buffers]));
	  row[meminfo_main][meminfo_buffers] <<= 10;
	  while (*p++ != '\n');
	}
      else if (!strcmp (fieldbuf, "Cached:"))
	{
	  p += k;
	  sscanf (p, " %Ld", &(row[meminfo_main][meminfo_cached]));
	  row[meminfo_main][meminfo_cached] <<= 10;
	  while (*p++ != '\n');
	}
      else if (!strcmp (fieldbuf, "SwapTotal:"))
	{
	  p += k;
	  sscanf (p, " %Ld", &(row[meminfo_swap][meminfo_total]));
	  row[meminfo_swap][meminfo_total] <<= 10;
	  while (*p++ != '\n');
	}
      else if (!strcmp (fieldbuf, "SwapFree:"))
	{
	  p += k;
	  sscanf (p, " %Ld", &(row[meminfo_swap][meminfo_free]));
	  row[meminfo_swap][meminfo_free] <<= 10;
	  while (*p++ != '\n');
	}
      else
	while (*p++ != '\n');	/* ignore lines we don't understand */

      row[meminfo_swap][meminfo_used] =
	row[meminfo_swap][meminfo_total] - row[meminfo_swap][meminfo_free];
      row[meminfo_main][meminfo_used] =
	row[meminfo_main][meminfo_total] - row[meminfo_main][meminfo_free];
    }
  return row;			/* NULL return ==> error */
}

/**************************************************************************
 * shorthand for read_table("/proc/meminfo")[meminfo_main][meminfo_total] */
unsigned read_total_main (void)
{
  unsigned long long **mem;
  return (mem = meminfo ())? mem[meminfo_main][meminfo_total] : -1;
}

static int init_Hertz_value (void)
{
  unsigned long user_j, nice_j, sys_j, other_j;	/* jiffies (clock ticks) */
  double up_1, up_2, seconds;
  unsigned long jiffies, h;
  int i = 0;
  do
    {
      FILE_TO_BUF (UPTIME_FILE, uptime_fd);
      sscanf (buf, "%lf", &up_1);
      /* uptime(&up_1, NULL); */
      FILE_TO_BUF (STAT_FILE, stat_fd);
      /* If we are SMP, then the first line is the sum of jiffies by all CPUs */
      /* In that case, skip it and use the jiffies of the first CPU instead. */
      /* On a single-CPU machine, the 2nd sscanf should harmlessly fail. */
      sscanf (buf, "cpu %lu %lu %lu %lu\n%n",
	      &user_j, &nice_j, &sys_j, &other_j, &i);
      sscanf (buf + i, "cpu0 %lu %lu %lu %lu", &user_j, &nice_j, &sys_j,
	      &other_j);
      FILE_TO_BUF (UPTIME_FILE, uptime_fd);
      sscanf (buf, "%lf", &up_2);
      /* uptime(&up_2, NULL); */
    }
  while ((long) ((up_2 - up_1) * 1000.0 / up_1));	/* want under 0.1% error */
  jiffies = user_j + nice_j + sys_j + other_j;
  seconds = (up_1 + up_2) / 2;
  h = (unsigned long) ((double) jiffies / seconds);
  switch (h)
    {
    case 48 ... 52:
      Hertz = 50;
      break;
    case 58 ... 62:
      Hertz = 60;
      break;
    case 95 ... 105:
      Hertz = 100;
      break;			/* normal Linux */
    case 124 ... 132:
      Hertz = 128;
      break;
    case 195 ... 204:
      Hertz = 200;
      break;			/* normal << 1 */
    case 253 ... 260:
      Hertz = 256;
      break;
    case 393 ... 408:
      Hertz = 400;
      break;			/* normal << 2 */
    case 790 ... 808:
      Hertz = 800;
      break;			/* normal << 3 */
    case 990 ... 1010:
      Hertz = 1000;
      break;
    case 1015 ... 1035:
      Hertz = 1024;
      break;			/* Alpha */
    default:
#ifdef HZ
      Hertz = (unsigned long) HZ;	/* <asm/param.h> */
#else
      Hertz = (sizeof (long) == sizeof (int)) ? 100UL : 1024UL;
#endif
#if 0				/* This ends up causing more harm than good.  :-( */
      fprintf (stderr, "Unknown HZ value! (%ld) Assume %ld.\n", h, Hertz);
#endif
    }
  return 0;			/* useless, but FILE_TO_BUF has a return in it */
}

#define Do(x) (flags & PROC_ ## x)

/* initiate a process table scan
 */
PROCTAB *openproc (int flags, ...)
{
  va_list ap;
  PROCTAB *PT = ucos_malloc (sizeof (PROCTAB));

  if (Do (PID))
    PT->procfs = NULL;
  else if (!(PT->procfs = opendir ("/proc")))
    return NULL;
  PT->flags = flags;
  va_start (ap, flags);		/*  Init args list */
  if (Do (PID))
    PT->pids = va_arg (ap, pid_t *);
  else if (Do (TTY))
    PT->ttys = va_arg (ap, dev_t *);
  else if (Do (UID))
    {
      PT->uids = va_arg (ap, uid_t *);
      PT->nuid = va_arg (ap, int);
    }
  else if (Do (STAT))
    PT->stats = va_arg (ap, char *);
  va_end (ap);			/*  Clean up args list */
  if (Do (ANYTTY) && Do (TTY))
    PT->flags = PT->flags & ~PROC_TTY;	/* turn off TTY flag */
  return PT;
}

/* terminate a process table scan
 */
void closeproc (PROCTAB * PT)
{
  if (PT->procfs)
    closedir (PT->procfs);
  if (PT)
    free (PT);
}

/* deallocate the space allocated by readproc if the passed rbuf was NULL
 */
void freeproc (proc_t * p)
{
  if (!p)			/* in case p is NULL */
    return;
  /* ptrs are after strings to avoid copying memory when building them. */
  /* so free is called on the address of the address of strvec[0]. */
  if (p->cmdline)
    free ((void *) *p->cmdline);
  if (p->environ)
    free ((void *) *p->environ);
  free (p);
}

void status2proc (char *S, proc_t * P, int fill)
{
  char *tmp;
  if (fill == 1)
    {
      memset (P->cmd, 0, sizeof P->cmd);
      sscanf (S, "Name:\t%15c", P->cmd);
      tmp = strchr (P->cmd, '\n');
      *tmp = '\0';
      tmp = strstr (S, "State");
      sscanf (tmp, "State:\t%c", &P->state);
    }

  tmp = strstr (S, "Pid:");
  if (tmp)
    sscanf (tmp, "Pid:\t%d\n" "PPid:\t%d\n", &P->pid, &P->ppid);
  else
    fprintf (stderr, "Internal error!\n");

  tmp = strstr (S, "Uid:");
  if (tmp)
    sscanf (tmp,
	    "Uid:\t%d\t%d\t%d\t%d", &P->ruid, &P->euid, &P->suid, &P->fuid);
  else
    fprintf (stderr, "Internal error!\n");

  tmp = strstr (S, "Gid:");
  if (tmp)
    sscanf (tmp,
	    "Gid:\t%d\t%d\t%d\t%d", &P->rgid, &P->egid, &P->sgid, &P->fgid);
  else
    fprintf (stderr, "Internal error!\n");

  tmp = strstr (S, "VmSize:");
  if (tmp)
    sscanf (tmp,
	    "VmSize: %lu kB\n"
	    "VmLck: %lu kB\n"
	    "VmRSS: %lu kB\n"
	    "VmData: %lu kB\n"
	    "VmStk: %lu kB\n"
	    "VmExe: %lu kB\n"
	    "VmLib: %lu kB\n",
	    &P->vm_size, &P->vm_lock, &P->vm_rss, &P->vm_data,
	    &P->vm_stack, &P->vm_exe, &P->vm_lib);
  else				/* looks like an annoying kernel thread */
    {
      P->vm_size = 0;
      P->vm_lock = 0;
      P->vm_rss = 0;
      P->vm_data = 0;
      P->vm_stack = 0;
      P->vm_exe = 0;
      P->vm_lib = 0;
    }
  tmp = strstr (S, "SigPnd:");
  if (tmp)
    sscanf (tmp,
#ifdef SIGNAL_STRING
	    "SigPnd: %s SigBlk: %s SigIgn: %s %*s %s",
	    P->signal, P->blocked, P->sigignore, P->sigcatch
#else
	    "SigPnd: %Lx SigBlk: %Lx SigIgn: %Lx %*s %Lx",
	    &P->signal, &P->blocked, &P->sigignore, &P->sigcatch
#endif
      );
  else
    fprintf (stderr, "Internal error!\n");
}

/* stat2proc() makes sure it can handle arbitrary executable file basenames
   for `cmd', i.e. those with embedded whitespace or embedded ')'s.  Such names
   confuse %s (see scanf(3)), so the string is split and %39c is used instead.
   (except for embedded ')' "(%[^)]c)" would work.
*/
void stat2proc (char *S, proc_t * P)
{
  int num;
  char *tmp = strrchr (S, ')');	/* split into "PID (cmd" and "<rest>" */
  *tmp = '\0';			/* replace trailing ')' with NUL */
  /* parse these two strings separately, skipping the leading "(". */
  memset (P->cmd, 0, sizeof P->cmd);	/* clear even though *P ucos_calloc'd ?! */
  sscanf (S, "%d (%15c", &P->pid, P->cmd);	/* comm[16] in kernel */
  num = sscanf (tmp + 2,	/* skip space after ')' too */
		"%c " "%d %d %d %d %d " "%lu %lu %lu %lu %lu %lu %lu " "%ld %ld %ld %ld %ld %ld " "%lu %lu " "%ld " "%lu %lu %lu %lu %lu %lu " "%*s %*s %*s %*s "	/* discard, no RT signals & Linux 2.1 used hex */
		"%lu %lu %lu %*d %d %d %d",
		&P->state,
		&P->ppid, &P->pgrp, &P->session, &P->tty, &P->tpgid,
		&P->flags, &P->min_flt, &P->cmin_flt, &P->maj_flt,
		&P->cmaj_flt, &P->utime, &P->stime, &P->cutime, &P->cstime,
		&P->priority, &P->nice, &P->timeout, &P->it_real_value,
		&P->start_time, &P->vsize, &P->rss, &P->rss_rlim,
		&P->start_code, &P->end_code, &P->start_stack, &P->kstk_esp,
		&P->kstk_eip,
		/*     P->signal, P->blocked, P->sigignore, P->sigcatch,   *//* can't use */
		&P->wchan, &P->nswap, &P->cnswap /* , &P->exit_signal  */ ,
		&P->lproc, &P->rt_prio, &P->sched_policy);
/* TODO: add &P->exit_signal support here, perhaps to identify Linux threads */

/*    fprintf(stderr, "stat2proc converted %d fields.\n",num); */
}

void statm2proc (char *s, proc_t * P)
{
  int num;
  num = sscanf (s, "%ld %ld %ld %ld %ld %ld %ld",
		&P->size, &P->resident, &P->share,
		&P->trs, &P->lrs, &P->drs, &P->dt);
/*    fprintf(stderr, "statm2proc converted %d fields.\n",num); */
}

void nulls2sep (char *str, int len, char sep)
{
  int i;
  for (i = 0; i < len; i++)
    if (str[i] == 0)
      str[i] = sep;
}

int file2str (char *directory, char *what, char *ret, int cap)
{
  static char filename[80];
  int fd, num_read;

  sprintf (filename, "%s/%s", directory, what);
  if ((fd = open (filename, O_RDONLY, 0)) == -1)
    return -1;
  if ((num_read = read (fd, ret, cap - 1)) <= 0)
    num_read = -1;
  else
    ret[num_read] = 0;
  close (fd);
  return num_read;
}

char **file2strvec (char *directory, char *what)
{
  char buffer[2048];		/* read buf bytes at a time */
  char *p, *rbuf = 0, *endbuf, **q, **ret;
  int fd, tot = 0, n, c, end_of_file = 0;
  int align;

  sprintf (buffer, "%s/%s", directory, what);
  if ((fd = open (buffer, O_RDONLY, 0)) == -1)
    return NULL;

  /* read whole file into a memory buffer, allocating as we go */
  while ((n = read (fd, buffer, sizeof buffer - 1)) > 0)
    {
      if (n < sizeof buffer - 1)
	end_of_file = 1;
      if (n == 0 && rbuf == 0)
	return NULL;		/* process died between our open and read */
      if (n < 0)
	{
	  if (rbuf)
	    free (rbuf);
	  return NULL;		/* read error */
	}
      if (end_of_file && buffer[n - 1])	/* last read char not null */
	buffer[n++] = '\0';	/* so append null-terminator */
      rbuf = ucos_realloc (rbuf, tot + n);	/* allocate more memory */
      memcpy (rbuf + tot, buffer, n);	/* copy buffer into it */
      tot += n;			/* increment total byte ctr */
      if (end_of_file)
	break;
    }
  close (fd);
  if (n <= 0 && !end_of_file)
    {
      if (rbuf)
	free (rbuf);
      return NULL;		/* read error */
    }
  endbuf = rbuf + tot;		/* count space for pointers */
  align =
    (sizeof (char *) - 1) -
    ((tot + sizeof (char *) - 1) & (sizeof (char *) - 1));
  for (c = 0, p = rbuf; p < endbuf; p++)
    if (!*p)
      c += sizeof (char *);
  c += sizeof (char *);		/* one extra for NULL term */

  rbuf = ucos_realloc (rbuf, tot + c + align);	/* make room for ptrs AT END */
  endbuf = rbuf + tot;		/* addr just past data buf */
  q = ret = (char **) (endbuf + align);	/* ==> free(*ret) to dealloc */
  *q++ = p = rbuf;		/* point ptrs to the strings */
  endbuf--;			/* do not traverse final NUL */
  while (++p < endbuf)
    if (!*p)			/* NUL char implies that */
      *q++ = p + 1;		/* next string -> next char */

  *q = 0;			/* null ptr list terminator */
  return ret;
}



/* These are some nice GNU C expression subscope "inline" functions.
   The can be used with arbitrary types and evaluate their arguments
   exactly once.
*/

/* Test if item X of type T is present in the 0 terminated list L */
#   define XinL(T, X, L) ( {                    \
            T  x = (X), *l = (L);               \
            while (*l && *l != x) l++;          \
            *l == x;                            \
        } )

/* Test if item X of type T is present in the list L of length N */
#   define XinLN(T, X, L, N) ( {                \
            T x = (X), *l = (L);                \
            int i = 0, n = (N);                 \
            while (i < n && l[i] != x) i++;     \
            i < n && l[i] == x;                 \
        } )

/* readproc: return a pointer to a proc_t filled with requested info about the
 * next process available matching the restriction set.  If no more such
 * processes are available, return a null pointer (boolean false).  Use the
 * passed buffer instead of allocating space if it is non-NULL.  */

/* This is optimized so that if a PID list is given, only those files are
 * searched for in /proc.  If other lists are given in addition to the PID list,
 * the same logic can follow through as for the no-PID list case.  This is
 * fairly complex, but it does try to not to do any unnecessary work.
 * Unfortunately, the reverse filtering option in which any PID *except* the
 * ones listed is pursued.
 */
proc_t *readproc (PROCTAB * PT, proc_t * rbuf)
{
  static struct dirent *ent;	/* dirent handle */
  static struct stat sb;	/* stat buffer */
  static char path[32], sbuf[512];	/* bufs for stat,statm */
  int allocated = 0, matched = 0;	/* flags */
  proc_t *p = NULL;

  /* loop until a proc matching restrictions is found or no more processes */
  /* I know this could be a while loop -- this way is easier to indent ;-) */
next_proc:			/* get next PID for consideration */

/*printf("PT->flags is 0x%08x\n", PT->flags);*/
#define flags (PT->flags)
  if (Do (PID))
    {
      if (!*PT->pids)		/* set to next item in pids */
	return NULL;
      sprintf (path, "/proc/%d", *(PT->pids)++);
      matched = 1;
    }
  else
    {				/* get next numeric /proc ent */
      while ((ent = readdir (PT->procfs))
	     && (*ent->d_name < '0' || *ent->d_name > '9'));
      if (!ent || !ent->d_name)
	return NULL;
      sprintf (path, "/proc/%s", ent->d_name);
    }
  if (stat (path, &sb) == -1)	/* no such dirent (anymore) */
    goto next_proc;
  if (Do (UID) && !XinLN (uid_t, sb.st_uid, PT->uids, PT->nuid))
    goto next_proc;		/* not one of the requested uids */

  if (!allocated)
    {				/* assign mem for return buf */
      p = rbuf ? rbuf : ucos_calloc (p, sizeof *p);	/* passed buf or alloced mem */
      allocated = 1;		/* remember space is set up */
    }
  p->euid = sb.st_uid;		/* need a way to get real uid */

  if ((file2str (path, "stat", sbuf, sizeof sbuf)) == -1)
    goto next_proc;		/* error reading /proc/#/stat */
  stat2proc (sbuf, p);		/* parse /proc/#/stat */

  if (!matched && Do (TTY) && !XinL (dev_t, p->tty, PT->ttys))
    goto next_proc;		/* not one of the requested ttys */

  if (!matched && Do (ANYTTY) && p->tty == -1)
    goto next_proc;		/* no controlling terminal */

  if (!matched && Do (STAT) && !strchr (PT->stats, p->state))
    goto next_proc;		/* not one of the requested states */

  if (Do (FILLMEM))
    {				/* read, parse /proc/#/statm */
      if ((file2str (path, "statm", sbuf, sizeof sbuf)) != -1)
	statm2proc (sbuf, p);	/* ignore statm errors here */
    }				/* statm fields just zero */
  if (Do (FILLSTATUS))
    {				/* read, parse /proc/#/status */
      if ((file2str (path, "status", sbuf, sizeof sbuf)) != -1)
	{
	  status2proc (sbuf, p, 0 /*FIXME*/);
	}
    }

  /* some number->text resolving which is time consuming */
  if (Do (FILLUSR))
    {
      strncpy (p->euser, user_from_uid (p->euid), sizeof p->euser);
      strncpy (p->egroup, group_from_gid (p->egid), sizeof p->egroup);
      if (Do (FILLSTATUS))
	{
	  strncpy (p->ruser, user_from_uid (p->ruid), sizeof p->ruser);
	  strncpy (p->rgroup, group_from_gid (p->rgid), sizeof p->rgroup);
	  strncpy (p->suser, user_from_uid (p->suid), sizeof p->suser);
	  strncpy (p->sgroup, group_from_gid (p->sgid), sizeof p->sgroup);
	  strncpy (p->fuser, user_from_uid (p->fuid), sizeof p->fuser);
	  strncpy (p->fgroup, group_from_gid (p->fgid), sizeof p->fgroup);
	}
    }

  if (Do (FILLCMD))		/* read+parse /proc/#/cmdline */
    p->cmdline = file2strvec (path, "cmdline");
  if (Do (FILLENV))		/* read+parse /proc/#/environ */
    p->environ = file2strvec (path, "environ");

  if (p->state == 'Z')		/* fixup cmd for zombies */
    strncat (p->cmd, " <defunct>", sizeof p->cmd);

  return p;
}

#undef flags



/*#####################################################################
 *#######   A readproctable function that uses already allocated  #####
 *#######   table entries.                                        #####
 *#####################################################################
 */

proc_t **readproctab2 (int flags, proc_t ** tab, ...)
{
  PROCTAB *PT = NULL;
  static proc_t *buff;
  int n = 0;
  static int len = 0;
  va_list ap;
  va_start (ap, tab);		/* pass through args to openproc */
  if (Do (UID))
    {
      /* temporary variables to ensure that va_arg() instances
       * are called in the right order
       */
      uid_t *u;
      int i;

      u = va_arg (ap, uid_t *);
      i = va_arg (ap, int);
      PT = openproc (flags, u, i);
    }
  else if (Do (PID))
    {
      PT = openproc (flags, va_arg (ap, void *));	/* assume ptr sizes same */
      /* work around a bug in openproc() */
      PT->procfs = NULL;
      /* share some process time, since we skipped opendir("/proc") */
      usleep (50 * 1000);
    }
  else if (Do (TTY) || Do (STAT))
    PT = openproc (flags, va_arg (ap, void *));	/* assume ptr sizes same */
  else
    PT = openproc (flags);
  va_end (ap);
  buff = (proc_t *) 1;
  while (n < len && buff)
    {				/* read table: (i) already allocated chunks */
      if (tab[n]->cmdline)
	{
	  free ((void *) *tab[n]->cmdline);
	  tab[n]->cmdline = NULL;
	}
      buff = readproc (PT, tab[n]);
      if (buff)
	n++;
    }
  if (buff)
    {
      do
	{			/* (ii) not yet allocated chunks */
	  tab = ucos_realloc (tab, (n + 1) * sizeof (proc_t *));	/* realloc as we go, using */
	  buff = readproc (PT, NULL);	/* final null to terminate */
	  if (buff)
	    tab[n] = buff;
	  len++;
	  n++;
	}
      while (buff);		/* stop when NULL reached */
      tab[n - 1] = ucos_calloc (NULL, sizeof (proc_t));
      tab[n - 1]->pid = -1;	/* Mark end of Table */
    }
  else
    {
      if (n == len)
	{
	  tab = ucos_realloc (tab, (n + 1) * sizeof (proc_t *));
	  tab[n] = ucos_calloc (NULL, sizeof (proc_t));
	  len++;
	}
      tab[n]->pid = -1;		/* Use this instead of NULL when not at the end of */
    }				/* the allocated space */
  closeproc (PT);
  return tab;
}


/*
 * Reads the memory info and displays it.  Returns the total memory
 * available, for use in percent memory usage calculations.
 */
static unsigned long system_ticks = 0, user_ticks = 0, nice_ticks = 0, idle_ticks;
unsigned show_meminfo (void)
{
  unsigned long long **mem;

  if (!(mem = meminfo ()) ||	/* read+parse /proc/meminfo */
      mem[meminfo_main][meminfo_total] == 0)
    {				/* cannot normalize mem usage */
      fprintf (stderr, "Cannot get size of memory from /proc/meminfo\n");
      exit (1);
    }
  if (show_memory)
    {
      ucos_log_len += sprintf(ucos_log_buffer + ucos_log_len,
	"Mem:  %7LdK av, %7LdK used, %7LdK free, %7LdK shrd, %7LdK buff\n",
	 mem[meminfo_main][meminfo_total] >> 10,
	 mem[meminfo_main][meminfo_used] >> 10,
	 mem[meminfo_main][meminfo_free] >> 10,
	 mem[meminfo_main][meminfo_shared] >> 10,
	 mem[meminfo_main][meminfo_buffers] >> 10);
	
	DISPLAY_BUFFER (ucos_log_buffer,ucos_log_len,ucos_display_type,ucos_file_handle);
	 
      ucos_log_len += sprintf(ucos_log_buffer + ucos_log_len,
	"Swap: %7LdK av, %7LdK used, %7LdK free                 %7LdK cached\n",
	 mem[meminfo_swap][meminfo_total] >> 10,
	 mem[meminfo_swap][meminfo_used] >> 10,
	 mem[meminfo_swap][meminfo_free] >> 10,
	 mem[meminfo_total][meminfo_cached] >> 10);
    }
  ucos_log_len += sprintf(ucos_log_buffer + ucos_log_len,"\n");
  
  DISPLAY_BUFFER (ucos_log_buffer,ucos_log_len,ucos_display_type,ucos_file_handle);
  
  return mem[meminfo_main][meminfo_total] >> 10;
}

void show_task_info (proc_t * task, int pmem)
{
  int i, j;
  unsigned int t;
  char *cmdptr;
  char tmp[2048], tmp2[2048] = "", tmp3[2048] = "";
    
  for (i = 0; i < Numfields; i++)
    {
      tmp[0] = 0;
      switch (pflags[i])
	{
	case P_PID:
	  sprintf (tmp, "%5d ", task->pid);
	  break;
	case P_PPID:
	  sprintf (tmp, "%5d ", task->ppid);
	  break;
	case P_EUID:
	  sprintf (tmp, "%4d ", task->euid);
	  break;
	case P_EUSER:
	  sprintf (tmp, "%-8.8s ", task->euser);
	  break;
	case P_PCPU:
      sprintf (tmp, "%4.1f ", ((float) task->pcpu *((float)(user_ticks + system_ticks)/10))/ 1000);
	  /*sprintf (tmp, "%4.1f ", (float) task->pcpu / 10);*/
	  break;
	case P_LCPU:
	  sprintf (tmp, "%2d ", task->lproc);
	  break;
	case P_PMEM:
	  sprintf (tmp, "%4.1f ", (float) pmem / 10);
	  break;
	case P_TTY:
	  {
	    char outbuf[9];
	    sprintf (tmp, "%-8.8s ", outbuf);
	  }
	  break;
	case P_PRI:
	  sprintf (tmp, "%3.3s ", scale_k (task->priority, 3, 0));
	  break;
	case P_NICE:
	  sprintf (tmp, "%3.3s ", scale_k (task->nice, 3, 0));
	  break;
	case P_PAGEIN:
	  sprintf (tmp, "%6.6s ", scale_k (task->maj_flt, 6, 0));
	  break;
	case P_TSIZ:
	  sprintf (tmp, "%5.5s ",
		   scale_k (((task->end_code - task->start_code) / 1024), 5,
			    1));
	  break;
	case P_DSIZ:
	  sprintf (tmp, "%5.5s ",
		   scale_k (((task->vsize - task->end_code) / 1024), 5, 1));
	  break;
	case P_SIZE:
	  sprintf (tmp, "%5.5s ",
		   scale_k ((task->size << CL_pg_shift), 5, 1));
	  break;
	case P_TRS:
	  sprintf (tmp, "%4.4s ", scale_k ((task->trs << CL_pg_shift), 4, 1));
	  break;
	case P_SWAP:
	  sprintf (tmp, "%4.4s ",
		   scale_k (((task->size - task->resident) << CL_pg_shift), 4,
			    1));
	  break;
	case P_SHARE:
	  sprintf (tmp, "%5.5s ",
		   scale_k ((task->share << CL_pg_shift), 5, 1));
	  break;
	case P_A:
	  sprintf (tmp, "%3.3s ", "NYI");
	  break;
	case P_WP:
	  sprintf (tmp, "%3.3s ", "NYI");
	  break;
	case P_DT:
	  sprintf (tmp, "%3.3s ", scale_k (task->dt, 3, 0));
	  break;
	case P_RSS:		/* resident not rss, it seems to be more correct. */
	  sprintf (tmp, "%4.4s ",
		   scale_k ((task->resident << CL_pg_shift), 4, 1));
	  break;
	case P_WCHAN:
	  /*if (!CL_wchan_nout)
	     sprintf(tmp, "%-9.9s ", wchan(task->wchan));
	     else */
	  sprintf (tmp, "%-9lx", task->wchan);
	  break;
	case P_STAT:
	  sprintf (tmp, " %-4.4s ", status (task));
	  break;
	case P_TIME:
	  t = (task->utime + task->stime) / Hertz;
	  if (Cumulative)
	    t += (task->cutime + task->cstime) / Hertz;
	  sprintf (tmp, "%6.6s ", scale_time (t, 6));
	  break;
    case P_RTPRIO:
      sprintf(tmp, "%5d", task->rt_prio);
      break;
    case P_SCHPOL:
      sprintf(tmp, "%5d", task->sched_policy);
      break;
	case P_COMMAND:
	  if (!show_cmd && task->cmdline && *(task->cmdline))
	    {
	      j = 0;
	      while (((task->cmdline)[j] != NULL) && (strlen (tmp3) < 1020))
		{
		  /* #if 0 *//* This is useless? FIXME */
		  if (j > 0)
		    strcat (tmp3, " ");
/* #endif */
		  strncat (tmp3, (task->cmdline)[j], 1000);
		  j++;
		}
	      cmdptr = tmp3;
	    }
	  else
	    {
	      cmdptr = task->cmd;
	    }
	  if (strlen (cmdptr) > Maxcmd)
	    cmdptr[Maxcmd - 1] = 0;
      /*if (0 == strlen(MOR_PROCESSES[task->rt_prio])){
		printf("\n--- MOR_Process strlen = 0, rt_pr = %d, cmdptr = %s\n", task->rt_prio, cmdptr);
	    sprintf (tmp, "%s", cmdptr);
      }else{
		printf("\n--- MOR_Process strlen > 0, rt_pr = %d, cmdptr = %s\n", task->rt_prio, cmdptr);
		 sprintf(tmp, "%s", MOR_PROCESSES[task->rt_prio]);
	  }*/
	  sprintf(tmp, "%s", cmdptr);
	  tmp3[0] = 0;
	  break;
	case P_FLAGS:
	  sprintf (tmp, "%8lx ", task->flags);
	  break;
	}
      strcat (tmp2, tmp);
    }
  
  if (ucos_display_type == OS_PROC_HANDLER)
  {
	sprintf (ucos_log_buffer + ucos_log_len,"\n%s", tmp2);
  }
  else
  {
	unsigned int temp_len = 1;
	temp_len = 1;
	DISPLAY_BUFFER ("\n",temp_len,ucos_display_type,ucos_file_handle);
	temp_len = strlen(tmp2);
	DISPLAY_BUFFER (tmp2,temp_len,ucos_display_type,ucos_file_handle);
  }
}

/*
 * Calculates the number of tasks in each state (running, sleeping, etc.).
 * Calculates the CPU time in each state (system, user, nice, etc).
 * Calculates percent cpu usage for each task.
 */
void do_stats (proc_t ** p, float elapsed_time, int pass)
{
  proc_t *this;
  int idx, total_time, cpumap, i, n = 0;
  int sleeping = 0, stopped = 0, zombie = 0, running = 0;
  static int prev_count = 0;
  int i32stime, utime;

  /* start with one 4K page as a reasonable allocate size */
  static int save_history_size = sizeof (struct save_hist) * 204;
  static struct save_hist *save_history;
  struct save_hist *New_save_hist;
  static int *s_ticks_o = NULL, *u_ticks_o = NULL,
    *n_ticks_o = NULL, *i_ticks_o = NULL;
  int s_ticks, u_ticks, n_ticks, i_ticks, t_ticks;
  char str[128];
  FILE *file;
  if (!save_history)
    save_history = ucos_calloc (NULL, save_history_size);
  New_save_hist = ucos_calloc (NULL, save_history_size);

  if (s_ticks_o == NULL)
    {
      s_ticks_o = (int *) malloc (nr_cpu * sizeof (int));
      u_ticks_o = (int *) malloc (nr_cpu * sizeof (int));
      n_ticks_o = (int *) malloc (nr_cpu * sizeof (int));
      i_ticks_o = (int *) malloc (nr_cpu * sizeof (int));
    }
  idle_ticks = 1000 * nr_cpu;

  /*
   * Make a pass through the data to get stats.
   */
  idx = 0;
  while (p[n]->pid != -1)
    {
      this = p[n];
      switch (this->state)
	{
	case 'S':
	case 'D':
	  sleeping++;
	  break;
	case 'T':
	  stopped++;
	  break;
	case 'Z':
	  zombie++;
	  break;
	case 'R':
	  running++;
	  break;
	default:
	  /* Don't know how to handle this one. */
	  break;
	}
      /*
       * Calculate time in this process.  Time is sum of user time
       * (utime) plus system time (stime).
       */
      total_time = this->utime + this->stime;
     // printf("total_time = %d, pid = %d, elapsed_time = %f\n", total_time, this->pid, elapsed_time);
      if (idx * sizeof (struct save_hist) >= save_history_size)
	{
	  save_history_size *= 2;
	  save_history = ucos_realloc (save_history, save_history_size);
	  New_save_hist = ucos_realloc (New_save_hist, save_history_size);
	}
      New_save_hist[idx].ticks = total_time;
      New_save_hist[idx].pid = this->pid;
      i32stime = this->stime;
      utime = this->utime;
      New_save_hist[idx].stime = i32stime;
      New_save_hist[idx].utime = utime;
      /* find matching entry from previous pass */
      for (i = 0; i < prev_count; i++)
	{
	  if (save_history[i].pid == this->pid)
	    {
	      total_time -= save_history[i].ticks;
	      i32stime -= save_history[i].stime;
	      utime -= save_history[i].utime;

	      i = prev_count;
	    }
	}

      /*
       * Calculate percent cpu time for this task.
       */
      this->pcpu =  ((float)(total_time * 10 * 1000 / Hertz)) / (float)elapsed_time;
      if (this->pcpu > 999)
	    this->pcpu = 999;
    
      /*
       * Calculate time in idle, system, user and niced tasks.
       */
      idle_ticks -= this->pcpu;
      system_ticks += i32stime;
      user_ticks += utime;
      if (this->nice > 0)
	nice_ticks += this->pcpu;

    
      idx++;
      n++;
    }
  if (idle_ticks < 0)
    idle_ticks = 0;
  system_ticks = (system_ticks * 10 * 100 / Hertz) / elapsed_time;
  user_ticks = (user_ticks * 10 * 100 / Hertz) / elapsed_time;

  /*
   * Display stats.
   */
	  four_cpu_numbers (&user_ticks, &nice_ticks, &system_ticks,
			    &idle_ticks);
  if (pass > 0)
    {
    ucos_log_len += sprintf (ucos_log_buffer+ ucos_log_len,"%d processes: %d sleeping, %d running, %d zombie, "
	      "%d stopped\n", n, sleeping, running, zombie, stopped);
	DISPLAY_BUFFER (ucos_log_buffer,ucos_log_len,ucos_display_type,ucos_file_handle);
      if (nr_cpu == 1)
	{
	  /* BEGIN EXPERIMENTAL CODE */
	  /* Throw out the calculation above... TODO: remove calculation. */
	  do
	    {
	      unsigned long sum;
	      sum = user_ticks + nice_ticks + system_ticks + idle_ticks;
	      user_ticks = (user_ticks * 1000) / sum;
	      system_ticks = (system_ticks * 1000) / sum;
	      nice_ticks = (nice_ticks * 1000) / sum;
	      idle_ticks = (idle_ticks * 1000) / sum;
	    }
	  while (0);
	  
	  /* END EXPERIMENTAL CODE */
	  ucos_log_len += sprintf (ucos_log_buffer+ ucos_log_len,"CPU states:"
		  " %2ld.%ld%% user, %2ld.%ld%% system,"
		  " %2ld.%ld%% nice, %2ld.%ld%% idle\n",
		  user_ticks / 10UL, user_ticks % 10UL,
		  system_ticks / 10UL, system_ticks % 10UL,
		  nice_ticks / 10UL, nice_ticks % 10UL,
		  idle_ticks / 10UL, idle_ticks % 10UL); 
	  DISPLAY_BUFFER (ucos_log_buffer,ucos_log_len,ucos_display_type,ucos_file_handle);
	}
      /*
       * Calculate stats for all cpus
       */
      if (nr_cpu > 1)
	{
	  file = fopen ("/proc/stat", "r");
	  if (file == NULL)
	    {
	      fprintf (stderr, "fopen failed on /proc/stat\n");
	    }
	  else
	    {
	      /* Skip the total CPU states. */
	      if (fgets (str, 128, file) == NULL)
		{
		  fprintf (stderr, "fgets failed on /proc/stat\n");
		}
	      else
		{
		  for (i = 0; i < nr_cpu; i++)
		    {
		      if (fscanf (file, "cpu%*d %d %d %d %d\n",
				  &u_ticks, &n_ticks, &s_ticks,
				  &i_ticks) != 4)
			{
			  fprintf (stderr,
				   "fscanf failed on /proc/stat for cpu %d\n",
				   i);
			  break;
			}
		      else
			{
			  t_ticks = (u_ticks + s_ticks + i_ticks + n_ticks)
			    - (u_ticks_o[i] + s_ticks_o[i]
			       + i_ticks_o[i] + n_ticks_o[i]);
			  cpumap = cpu_mapping[i];
			  ucos_log_len += sprintf (ucos_log_buffer+ ucos_log_len,
			    "CPU%d states: %2d.%-d%%%% user, %2d.%-d%%%% system,"
			     " %2d.%-d%%%% nice, %2d.%-d%%%% idle\n", cpumap,
			     (u_ticks - u_ticks_o[i] + n_ticks -
			      n_ticks_o[i]) * 100 / t_ticks,
			     (u_ticks - u_ticks_o[i]) * 100 % t_ticks / 100,
			     (s_ticks - s_ticks_o[i]) * 100 / t_ticks,
			     (s_ticks - s_ticks_o[i]) * 100 % t_ticks / 100,
			     (n_ticks - n_ticks_o[i]) * 100 / t_ticks,
			     (n_ticks - n_ticks_o[i]) * 100 % t_ticks / 100,
			     (i_ticks - i_ticks_o[i]) * 100 / t_ticks,
			     (i_ticks - i_ticks_o[i]) * 100 % t_ticks / 100);
			  s_ticks_o[i] = s_ticks;
			  u_ticks_o[i] = u_ticks;
			  n_ticks_o[i] = n_ticks;
			  i_ticks_o[i] = i_ticks;
			  
			  DISPLAY_BUFFER (ucos_log_buffer,ucos_log_len,ucos_display_type,ucos_file_handle);
			}
		    }
		}
	      fclose (file);
	    }
	}
    }
  else
    {
      /*
       * During the first pass, get the information for the
       * different CPUs.
       */
      if (nr_cpu > 1)
	{
	  file = fopen ("/proc/stat", "r");
	  if (file == NULL)
	    {
	      puts ("open");
	    }
	  if (fgets (str, 128, file) == NULL)
	    {
	      fprintf (stderr, "fgets failed on /proc/stat\n");
	    }
	  for (i = 0; i < nr_cpu; i++)
	    {
	      if (fscanf (file, "cpu%*d %d %d %d %d\n",
			  &u_ticks_o[i], &n_ticks_o[i], &s_ticks_o[i],
			  &i_ticks_o[i]) != 4)
		{
		  fprintf (stderr, "fscanf failed on /proc/stat for cpu %d\n",
			   i);
		}
	    }
	  fclose (file);
	}
    }
  /*
   * Save this frame's information.
   */
  for (i = 0; i < n; i++)
    {
      /* copy the relevant info for the next pass */
      save_history[i].pid = New_save_hist[i].pid;
      save_history[i].ticks = New_save_hist[i].ticks;
      save_history[i].stime = New_save_hist[i].stime;
      save_history[i].utime = New_save_hist[i].utime;
    }
  free (New_save_hist);

  prev_count = n;
  qsort(p, n, sizeof(proc_t*), (void*)mult_lvl_cmp);
}

void showprocsbase ()
{
  static proc_t **p_table = NULL;
  static int proc_flags;
  int count;
  int ActualLines;
  float elapsed_time;
  unsigned int main_mem;
  int pmem;
  char state;
  
  proc_flags = PROC_FILLMEM | PROC_FILLCMD | PROC_FILLUSR;
  if (monpids_index)
    proc_flags |= PROC_PID;
  p_table = readproctab2 (proc_flags, p_table, monpids);
  elapsed_time = get_elapsed_time ();
  do_stats (p_table, elapsed_time, 0);

  usleep (TOP_PROFILE_TIME);

  p_table = readproctab2 (proc_flags, p_table, monpids);
  elapsed_time = get_elapsed_time ();
  
  
  ucos_log_len += sprintf(ucos_log_buffer + ucos_log_len, "\nElapsed time = %f\n", elapsed_time);
  DISPLAY_BUFFER (ucos_log_buffer,ucos_log_len,ucos_display_type,ucos_file_handle);
  
  
  do_stats (p_table, elapsed_time, 1);
  
 
  main_mem = show_meminfo ();
  
  ucos_log_len += sprintf(ucos_log_buffer + ucos_log_len,"%s",Header);

  
  DISPLAY_BUFFER (ucos_log_buffer,ucos_log_len,ucos_display_type,ucos_file_handle);

  count = 0;


  state = p_table[count]->state;

  /*
   * Finally!  Loop through to find the top task, and display it.
   * Lather, rinse, repeat.
   */
  count = 0;
  ActualLines = 0;
  while ((ActualLines < SHIM_TOP_MAX_LINES) && (p_table[count]->pid != -1))
    {

      state = p_table[count]->state;

      /*
       * Show task info.
       */
      pmem = p_table[count]->resident * 1000 / (main_mem / 4);
      show_task_info (p_table[count], pmem);
      ActualLines++;

      count++;
    }
  ucos_log_len += sprintf(ucos_log_buffer + ucos_log_len,"\n");
  DISPLAY_BUFFER (ucos_log_buffer,ucos_log_len,ucos_display_type,ucos_file_handle);
  fflush (stdout);

}

void ShowProcesses (char *buffer,unsigned int buffer_size, OS_DISPLAY_TYPE display_type, int file_handle)
{
  ucos_display_type = display_type;
  ucos_file_handle = file_handle;
  ucos_log_len = 0;
  ucos_log_buffer = buffer;
  ucos_log_buffer_size = buffer_size;

  ucos_log_len = sprintf (ucos_log_buffer,"\n****************************************************\n");
  ucos_log_len += sprintf (ucos_log_buffer + ucos_log_len,"Show processes.\n");
  ucos_log_len += sprintf (ucos_log_buffer + ucos_log_len, "****************************************************\n");
  
  DISPLAY_BUFFER (ucos_log_buffer,ucos_log_len,ucos_display_type,ucos_file_handle);
  
  strcpy (Fields, DEFAULT_SHOW);
  /* set to PCPU sorting */
  register_sort_function( -1, (cmp_t)pcpu_sort);
  Numfields = make_header ();
  showprocsbase ();
  
  ucos_display_type = 0x00;
  ucos_file_handle = -1;
  ucos_log_len = 0;
  ucos_log_buffer = NULL;
  ucos_log_buffer_size = 0;
}

#ifdef DEFINES_MAIN
int
main (int argc, char **argv)
{
  SHOW_PROCESSES ();
}
#endif

#endif

#if defined(UCOS_WRAP_DBG_RESOURCE_SNAPSHOT) || defined(ENABLE_STACK_PROFILING) || defined(BOOTUP_PROFILING_ENABLED)

static char *MOR_PROCESSES[] = {
    "*", "*", "Task254", "CMMTask", "HuffmanCompTask",          /*  0 -  4 */
    "*", "XDEBUG_FlushMemMain", "*", "DEVICEMANTASK_StartTask", /*  5 -  8 */
    "XPUSHSEQ_Main", "*", "FlushThread", "*", "VidoutTask", "*", /*  9 - 14 */
    "DownloadTask", "*", "EventCRInterfaceTask",               /* 15 - 17 */
    "EventCRSearchTask", "TaskApp", "*", "TaskXTVServices",    /* 18 - 21 */
    "*", "*", "EventTriggerCoreTask", "iEngineTask", "*",        /* 22 - 26 */
    "OfsTask", "*", "DsmccTask", "*", "TaskModem", "*", "*", "*",  /* 27 - 34 */
    "CDIProxyTask", "UserKeyTask", "DecoderTask", "*", "*", "*", /* 35 - 40 */
    "DatabaseManagerTask/MemFreeTask", "*", "*",                /* 41 - 43 */
    "RecordCoreTask/PlaybackCoreTask/SockCB_Task",            /* 44      */
    "ServiceMonitorTask", "*", "DbmWatchdogTask", "*",          /* 45 - 48 */
    "LowSpeedTask", "*", "*", "SubDataFilterTask",              /* 49 - 52 */
    "SubtitleTask/PesProcessTask", "*", "CasmTask", "*",        /* 53 - 56 */
    "FrontendTask", "*", "*", "XtvfsTaskMain", "*",              /* 57 - 61 */
    "OSDRefreshTask", "*", "*", "MsFrontendThread",             /* 62 - 65 */
    "DevResolverBackgroundThread", "*", "SectionTask",         /* 66 - 67 */
    "playDriverPositionTask", "*", "raspHighTask", "*",         /* 68 - 71 */
    "TaskDverBg", "*", "TaskDverCb", "TaskDverUtil",           /* 72 - 75 */
    "SCThread", "EmmThread", "*", "EcmThread", "*",             /* 76 - 80 */
    "xmdVerifierTask", "TaskDverPecm", "*", "TaskDverEmm", "*", /* 81 - 86 */
    "TaskDverEcm", "*", "MdiServerThread", "FsServerThread-2", /* 87 - 90 */
    "FsServerThread-1", "CdiServerThread", "*",                /* 91 - 93 */
    "UdpRecvServerThread", "EventManagerThread", "*", "*",      /* 94 - 98 */
    "RtcTask"                                                 /* 98      */
};

char *getTaskName(unsigned char posix_priority)
{
    return MOR_PROCESSES[posix_priority];
}

#endif
