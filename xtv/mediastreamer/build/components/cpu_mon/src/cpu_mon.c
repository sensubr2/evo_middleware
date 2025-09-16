/* vi: set sw=4 ts=4: */
/*
 * A tiny 'top' utility.
 *
 * This is written specifically for the linux /proc/<ProcessPID>/stat/<ThreadPID> 
 * files format.
 *
 * This reads the PIDs of all processes and their status and shows
 * the status of processes (first ones that fit to screen) at given
 * intervals.
 *
 * NOTES:
 *
 * (C) Eero Tamminen <oak at welho dot com>
 *
 * Rewritten by Vladimir Oleynik (C) 2002 <dzo@simtreas.ru>
 *
 * Sept 2008: Vineet Gupta <vineet.gupta@arc.com>
 * Added Support for reporting SMP Information
 * - CPU where Process was last seen running
 *   (to see effect of sched_setaffinity() etc)
 * - CPU Time Split (idle/IO/wait etc) PER CPU
 *
 * Copyright (c) 1992 Branko Lankester
 * Copyright (c) 1992 Roger Binns
 * Copyright (C) 1994-1996 Charles L. Blake.
 * Copyright (C) 1992-1998 Michael K. Johnson
 *
 * Licensed under GPLv2, see file LICENSE in this tarball for details.
 */

#include <dirent.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/time.h>

/*
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <netdb.h>
#include <setjmp.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <stddef.h>
#include <string.h>
#include <sys/poll.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
*/

#include "systemutil_thread.h"
#include "diag_log.h"
#include "diag_cmn_su.h"
#include <errno.h>
#include "sysinit_common.h"
#include "cpu_mon.h"
#include "sysinit_api.h"
#include "memman_api.h"

#if (defined(DIAG_RELEASE) || defined(DIAG_RELEASE_DBG))
//#define PRINTER(fmt, args...) printf("<%s:%d %s> "fmt"\n",__FILE__,__LINE__,__func__, ##args)
#define FATAL_PRINTER(fmt, args...) printf("\033[31m<%s:%d %s> "fmt"\033[0m\n",__FILE__,__LINE__,__func__, ##args)
#define WARN_PRINTER(fmt, args...) printf("\033[33m<%s:%d %s> "fmt"\033[0m\n",__FILE__,__LINE__,__func__, ##args)
//#define DIAG_LOG_INFO(x, args...)  PRINTER args
#define DIAG_LOG_ERROR(x, args...)  FATAL_PRINTER args
#define DIAG_LOG_FATAL(x, args...)  FATAL_PRINTER args
#define DIAG_LOG_WARN(x, args...)  WARN_PRINTER args
#define DIAG_DECLARE_FUNCTION(x)	/*PRINTER("%s Entered", x) */
//end if
#endif

//SYSTEMUTIL_CTX_Context g_CPU_Context;
//static MEMMAN_API_MemoryPoolHandle  *gCPU_MemoryPool; /**< memory pool for the whole CPUMON services */

enum
{ COMM_LEN = 16,
	LINE_BUF_SIZE = 80,
	// PROCPS_BUFSIZE -  max line needed imperically on generic linux server was 97 characters, and 89 characters on an STB.  Needs to be enlarged if not enough info read 
	PROCPS_BUFSIZE = 128,
	MAX_NUM_THREADS = 400,
	MAX_DIR_NUM = 250,
};

typedef struct proc_dirs
{
	signed          pid;
	DIR            *task_dir;
	char            seen;
} proc_dirs;

typedef struct top_status_t
{
	unsigned long   ticks;
	unsigned        pcpu;	/* delta of ticks */
	unsigned        pid,
	                ppid,
	                process_pid;
	char            state;
	char            comm[COMM_LEN];
	signed          priority;
	signed          nice;
	char            seen;
	char            new;
	int             fd;
} top_status_t;

typedef struct jiffy_counts_t
{
	/* Linux 2.4.x has only first four */
	unsigned long long usr,
	                nic,
	                sys,
	                idle;
	unsigned long long iowait,
	                irq,
	                softirq,
	                steal;
	unsigned long long total;
	unsigned long long busy;
} jiffy_counts_t;

struct globals
{
	top_status_t   *top;
	top_status_t   *top_prev;
	top_status_t    top1[MAX_NUM_THREADS];
	top_status_t    top2[MAX_NUM_THREADS];
	int             ntop;
	int             ntop_prev;
	int             next_to_check;
	jiffy_counts_t  cur_jif;
	jiffy_counts_t  prev_jif;
	unsigned        total_pcpu;
	char            line_buf[LINE_BUF_SIZE];
	FILE           *load_fd;
	FILE           *stat_fd;
	FILE           *uptime_fd;
	DIR            *proc_dir_fd;
	proc_dirs       dirs[MAX_DIR_NUM];

};				//FIX_ALIASING; - large code growth

struct globals  G;

#define INIT_G() do { } while (0)
#define top              (G.top               )
#define top_prev              (G.top_prev               )
#define top1              (G.top1               )
#define top2              (G.top2               )
#define ntop             (G.ntop              )
#define ntop_prev             (G.ntop_prev              )
#define next_to_check             (G.next_to_check              )
#define cur_jif          (G.cur_jif           )
#define prev_jif         (G.prev_jif          )
#define total_pcpu       (G.total_pcpu        )
#define line_buf         (G.line_buf          )
#define load_fd         (G.load_fd          )
#define stat_fd         (G.stat_fd          )
#define uptime_fd         (G.uptime_fd          )
#define proc_dir_fd         (G.proc_dir_fd          )
#define dirs         (G.dirs          )

static SYSTEMUTIL_THR_Thread_t cpuUsageThread = SYSTEMUTIL_THR_INITIALIZER;
uint32_t        cpuMonSegmentId;
uint32_t        flag = 0;

#define CPU_MON_SEGMENT_NAME "CPU_MON"
#define CPU_MON_COMP_ID		(555)
#define CPU_MON_IF_COMMON	(1)
#define CPU_MON_STATUS_OK	  (SYSTEM_MAKE_COMPONENT_STATUS(CPU_MON_COMP_ID, CPU_MON_IF_COMMON, SEVERITY_NONE, 0))	/*!< @brief Success */
#define CPU_MON_STATUS_NOT_OK (SYSTEM_MAKE_COMPONENT_STATUS(CPU_MON_COMP_ID, CPU_MON_IF_COMMON, SEVERITY_SEVERE, 1))	/*!< @brief fail */
//static bool   CpuMonSysinitInitialized = false;
//SYSINIT_ComponentHandle CpuMonSysinitComponentHandle = SYSINIT_INVALID_COMPONENT_HANDLE;

typedef struct cb_params
{
	SYSINIT_API_RunLevelNotification new_run_level;
	SYSINIT_ComponentHandle handle;
} CB_PARAMS;

static CB_PARAMS f_params;

void           *top_main (void *pvArgs);
int             CPU_Usage_Monitoring_Init (void);

SYSINIT_STATUS  CPU_MON_NotifyNewState (SYSINIT_API_RunLevelNotification state, SYSINIT_ComponentHandle handle);

//void CPU_MON_SYSINIT_SetComponentHandle(SYSINIT_ComponentHandle handle);
//static void* SysinitCBThread(void* params);

static void build_dir_cache (void)
{
	int             i;

	for (i = 0; i < MAX_DIR_NUM; i++)
		dirs[i].pid = -1;

}

static DIR     *find_dir (int pid)
{
	int             i;

	for (i = 0; i < MAX_DIR_NUM; i++)
	{
		if (dirs[i].pid == pid)
		{
			dirs[i].seen = 1;
			return dirs[i].task_dir;
		}
	}

	return NULL;
}

static void add_dir (int pid, DIR * dir)
{
	int             i;

	DIAG_DECLARE_FUNCTION ("add_dir");

	for (i = 0; i < MAX_DIR_NUM; i++)
	{
		if (dirs[i].pid == -1)
		{
			dirs[i].pid = pid;
			dirs[i].task_dir = dir;
			dirs[i].seen = 1;

			return;
		}
	}
	DIAG_LOG_ERROR (cpuMonSegmentId, ("CPUMON: ERROR: not enough room for directory caching!\n"));
}

static void prepare_dir_cache (void)
{
	int             i;

	for (i = 0; i < MAX_DIR_NUM; i++)
		dirs[i].seen = 0;
}

static void clean_dir_cache (void)
{
	int             i;

	for (i = 0; i < MAX_DIR_NUM; i++)
	{
		if (dirs[i].seen == 0)
			dirs[i].pid = -1;
	}
}

static void prepare_stat_files_cache (void)
{
	int             i;

	for (i = 0; i < ntop_prev; i++)
		top_prev[i].seen = 0;
}

static void clean_stat_files_cache (void)
{
	int             i;

	for (i = 0; i < ntop_prev; i++)
	{
		if (top_prev[i].seen == 0)
			close (top_prev[i].fd);
	}
}

static int read_to_buf (int fd, void *buf)
{
	ssize_t         ret = -1;

	ret = read (fd, buf, PROCPS_BUFSIZE - 1);
	((char *) buf)[ret > 0 ? ret : 0] = '\0';

	return ret;
}

/* We cut a lot of corners here for speed */
static unsigned long fast_strtoul_10 (char **endptr)
{
	char            c;
	char           *str = *endptr;
	unsigned long   n = *str - '0';

	while ((c = *++str) != ' ')
		n = n * 10 + (c - '0');

	*endptr = str + 1;	/* We skip trailing space! */
	return n;
}

static long fast_strtol_10 (char **endptr)
{
	if (**endptr != '-')
		return fast_strtoul_10 (endptr);

	(*endptr)++;
	return -(long) fast_strtoul_10 (endptr);
}

static char    *skip_fields (char *str, int count)
{
	do
	{
		while (*str++ != ' ')
			continue;
		/* we found a space char, str points after it */
	} while (--count);

	return str;
}

static top_status_t *find_hist_status (int pid)
{
	int             i,
	                pos_started_looking;

	pos_started_looking = next_to_check;

	if (ntop_prev)
		do
		{
			i = next_to_check;
			next_to_check = (next_to_check + 1) % ntop_prev;
			if (top_prev[i].pid == pid)
				return &top_prev[i];

		} while (next_to_check != pos_started_looking);

	return NULL;
}

static int read_cpu_jiffy (FILE * fp, jiffy_counts_t * p_jif)
{
	static const char fmt[] = "cpu %llu %llu %llu %llu %llu %llu %llu %llu";

	int             ret;

	if (!fgets (line_buf, LINE_BUF_SIZE, fp) || line_buf[0] != 'c' /* not "cpu" */ )
		return 0;
	ret = sscanf (line_buf, fmt, &p_jif->usr, &p_jif->nic, &p_jif->sys, &p_jif->idle, &p_jif->iowait, &p_jif->irq, &p_jif->softirq, &p_jif->steal);
	if (ret >= 4)
	{
		p_jif->total = p_jif->usr + p_jif->nic + p_jif->sys + p_jif->idle + p_jif->iowait + p_jif->irq + p_jif->softirq + p_jif->steal;
		/* procps 2.x does not count iowait as busy time */
		p_jif->busy = p_jif->total - p_jif->idle - p_jif->iowait;
	}

	return ret;
}

static int get_jiffy_counts (void)
{
	DIAG_DECLARE_FUNCTION ("get_jiffy_counts");
	/* removing seek and close and reopen the file since Groveland kernel is not refreshing the file after seek */
	//fseek(stat_fd,0,SEEK_SET);
	/* change to this in UPC in cpu_mon makefile */
#ifdef  ENABLE_FSEEK
	fseek (stat_fd, 0, SEEK_SET);
#else
	fclose (stat_fd);
	stat_fd = fopen ("/proc/stat", "r");
#endif

	prev_jif = cur_jif;

	if (read_cpu_jiffy (stat_fd, &cur_jif) < 4)
	{
		DIAG_LOG_ERROR (cpuMonSegmentId, ("CPUMON: can't read /proc/stat\n"));
		return -1;
	}

	return 0;
}

static void procps_scan (void)
{
	struct dirent  *entry;
	char            buf[PROCPS_BUFSIZE];
	char            filename[sizeof ("/proc//cmdline") + sizeof (int) * 3];
	unsigned        pid,
	                process_pid;
	int             n;
	char           *cp,
	               *comm1;
	DIR            *task_dir;
	struct top_status_t *hist_status;

	errno = 0;
	rewinddir (proc_dir_fd);

	task_dir = NULL;

	ntop = 0;
	next_to_check = 0;

	total_pcpu = 0;

	if (get_jiffy_counts () < 0)
		return;

	for (;;)
	{
		if (task_dir)
		{
			entry = readdir (task_dir);

			top[ntop].process_pid = process_pid;

			if (entry)
				goto got_entry;

			task_dir = NULL;
		}
		entry = readdir (proc_dir_fd);
		if (entry == NULL)
			return;
	      got_entry:
		errno = 0;
		pid = atoi (entry->d_name);

		if (errno || (pid == 0))
			continue;
		if (!task_dir)
		{
			/* We found another /proc/PID. Do not use it,
			 * there will be /proc/PID/task/PID (same PID!),
			 * so just go ahead and dive into /proc/PID/task. */
			task_dir = find_dir (pid);

			process_pid = pid;

			if (task_dir != NULL)
			{
				rewinddir (task_dir);
			}
			else
			{
				char            task_dir_name[sizeof ("/proc/%u/task") + sizeof (int) * 3];

				sprintf (task_dir_name, "/proc/%u/task", pid);
				task_dir = opendir (task_dir_name);

				if (task_dir != NULL)
					add_dir (pid, task_dir);
			}

			continue;
		}

		top[ntop].pid = pid;

		hist_status = find_hist_status (pid);

		if (hist_status)
		{
			hist_status->seen = 1;
			top[ntop].new = 0;

			top[ntop].fd = hist_status->fd;

			lseek (top[ntop].fd, 0, SEEK_SET);
		}
		else
		{
			sprintf (filename, "/proc/%u/task/%u/stat", top[ntop].process_pid, pid);
			top[ntop].fd = open (filename, O_RDONLY);
			if (top[ntop].fd < 0)
				continue;

			top[ntop].new = 1;
		}
		n = read_to_buf (top[ntop].fd, buf);

		if (n < 0)
		{
			close (top[ntop].fd);
			continue;	/* process probably exited */
		}

		cp = strrchr (buf, ')');	/* split into "PID (cmd" and "<rest>" */

		if (top[ntop].new)
		{
			cp[0] = '\0';
			comm1 = strchr (buf, '(');
			strncpy (top[ntop].comm, comm1 + 1, sizeof (top[ntop].comm));

			top[ntop].state = cp[2];
			cp += 4;
			top[ntop].ppid = fast_strtoul_10 (&cp);
			cp = skip_fields (cp, 9);	/* pgid, sid, tty, tpgid, flags, min_flt, cmin_flt, maj_flt, cmaj_flt */
			top[ntop].ticks = fast_strtoul_10 (&cp);
			top[ntop].ticks += fast_strtoul_10 (&cp);
			cp = skip_fields (cp, 2);	/* cputime_to_clock_t(cutime),  cputime_to_clock_t(cstime), */
			top[ntop].priority = fast_strtol_10 (&cp);
			top[ntop].nice = fast_strtol_10 (&cp);
		}
		else
		{
			top[ntop].state = cp[2];
			cp += 4;
			cp = skip_fields (cp, 10);	/* ppid, pgid, sid, tty, tpgid, flags, min_flt, cmin_flt, maj_flt, cmaj_flt */
			top[ntop].ticks = fast_strtoul_10 (&cp);
			top[ntop].ticks += fast_strtoul_10 (&cp);

			//copy old values - at some point can decide that if not needed in print - no point to copy
			top[ntop].ppid = hist_status->ppid;
			top[ntop].process_pid = hist_status->process_pid;
			strncpy (top[ntop].comm, hist_status->comm, sizeof (hist_status->comm));
			top[ntop].priority = hist_status->priority;
			top[ntop].nice = hist_status->nice;
		}

		top[ntop].pcpu = top[ntop].ticks - (hist_status ? hist_status->ticks : 0);
		total_pcpu += top[ntop].pcpu;

		ntop++;
	}			/* for (;;) */

	return;
}

/* from kernel:
	//             pid comm S ppid pgid sid tty_nr tty_pgrp flg
	sprintf(buffer,"%d (%s) %c %d  %d   %d  %d     %d       %lu %lu \
%lu %lu %lu %lu %lu %ld %ld %ld %ld %d 0 %llu %lu %ld %lu %lu %lu %lu %lu \
%lu %lu %lu %lu %lu %lu %lu %lu %d %d %lu %lu %llu\n",
		task->pid,
		tcomm,
		state,
		ppid,
		pgid,
		sid,
		tty_nr,
		tty_pgrp,
		task->flags,
		min_flt,
		cmin_flt,
		maj_flt,
		cmaj_flt,
		cputime_to_clock_t(utime),
		cputime_to_clock_t(stime),
		cputime_to_clock_t(cutime),
		cputime_to_clock_t(cstime),
		priority,
		nice,
		num_threads,
		// 0,
		start_time,
		vsize,
		mm ? get_mm_rss(mm) : 0,
		rsslim,
		mm ? mm->start_code : 0,
		mm ? mm->end_code : 0,
		mm ? mm->start_stack : 0,
		esp,
		eip,
the rest is some obsolete cruft
*/

static int pcpu_sort (top_status_t * P, top_status_t * Q)
{
	/* Buggy wrt ticks with high bit set */
	/* Affects only processes for which ticks overflow */
	return (int) Q->pcpu - (int) P->pcpu;
}

/* formats 6 char string (7 with terminating NUL) */
static char    *fmt_100percent_7 (char pbuf[7], unsigned value, unsigned total)
{
	unsigned        t;

	if (value >= total)
	{			/* 100% ? */
		strcpy (pbuf, "  100% ");
		return pbuf;
	}
	/* else generate " [N/space]N.N% " string */
	value = 1000 * value / total;
	t = value / 100;
	value = value % 100;
	pbuf[0] = ' ';
	pbuf[1] = t ? t + '0' : ' ';
	pbuf[2] = '0' + (value / 10);
	pbuf[3] = '.';
	pbuf[4] = '0' + (value % 10);
	pbuf[5] = '%';
	pbuf[6] = '\0';
	return pbuf;
}

static void display_cpus (void)
{
	/*
	 * xxx% = (cur_jif.xxx - prev_jif.xxx) / (cur_jif.total - prev_jif.total) * 100%
	 */
	unsigned        total_diff;
	jiffy_counts_t *p_jif,
	               *p_prev_jif;
	int             i;

	DIAG_DECLARE_FUNCTION ("display_cpus");

	/* using (unsigned) casts to make operations cheaper */
# define  CALC_TOTAL_DIFF do { \
	total_diff = (unsigned)(p_jif->total - p_prev_jif->total); \
	if (total_diff == 0) total_diff = 1; \
} while (0)

#  define CALC_STAT(xxx) char xxx[7]
#  define SHOW_STAT(xxx) fmt_100percent_7(xxx, (unsigned)(p_jif->xxx - p_prev_jif->xxx), total_diff)
#  define FMT "%s"

	{
		i = 1;
		p_jif = &cur_jif;
		p_prev_jif = &prev_jif;

		CALC_TOTAL_DIFF;

		{		/* Need a block: CALC_STAT are declarations */
			CALC_STAT (usr);
			CALC_STAT (sys);
			CALC_STAT (nic);
			CALC_STAT (idle);
			CALC_STAT (iowait);
			CALC_STAT (irq);
			CALC_STAT (softirq);

			DIAG_LOG_WARN (cpuMonSegmentId, ("CPUMON: CPU usr:" FMT ", sys:" FMT ", nic:" FMT ", idle:" FMT ", io:" FMT ", irq:" FMT ", sirq:" FMT "\n", SHOW_STAT (usr), SHOW_STAT (sys), SHOW_STAT (nic), SHOW_STAT (idle), SHOW_STAT (iowait), SHOW_STAT (irq), SHOW_STAT (softirq)));
		}
	}
# undef SHOW_STAT
# undef CALC_STAT
# undef FMT
}

static void display_header (void)
{
	char            buf[80];
	ssize_t         total = 0;
	int             total_sec,
	                idle_sec,
	                temp;
	int             ret;
	div_t           div_total_min;

	DIAG_DECLARE_FUNCTION ("display_header");

	/* Display CPU time split as percentage of total time
	 * This displays either a cumulative line or one line per CPU
	 */
	display_cpus ();

//TBD - take care of errors
	fseek (load_fd, 0, SEEK_SET);
	total = fread (buf, sizeof (buf[0]), sizeof (buf) - 1, load_fd);
	buf[sizeof (buf) - 1] = '\n';
	*strchr (buf, '\n') = '\0';

// TBD - take care of error, total = 0, total < 0, errno
//      if (total < 0 && errno == EINTR)

	DIAG_LOG_INFO (cpuMonSegmentId, ("CPUMON:  Load average (1, 5, 15 min, runnable/total threads, last ran): %s\n", buf));

	fseek (uptime_fd, 0, SEEK_SET);
	total = fread (buf, sizeof (buf[0]), sizeof (buf) - 1, uptime_fd);
	buf[sizeof (buf) - 1] = '\n';
	*strchr (buf, '\n') = '\0';

	ret = sscanf (buf, "%u.%u %u.%u", &total_sec, &temp, &idle_sec, &temp);
	if (ret >= 4)
	{
		div_total_min = div (total_sec, 60);

		DIAG_LOG_INFO (cpuMonSegmentId, ("CPUMON: Since boot Min:sec %5u:%02u, %%idle: %3u%%, active threads:\n", div_total_min.quot, div_total_min.rem, 100 * idle_sec / total_sec));
	}
}

static void display_process_list ()
{
	int             n;
	div_t           div_min,
	                div_sec;

	DIAG_DECLARE_FUNCTION ("display_process_list");

	enum
	{
		BITS_PER_INT = sizeof (int) * 8
	};

	display_header ();

	/* xxx_shift and xxx_scale variables allow us to replace
	 * expensive divides with multiply and shift */
	unsigned        tmp_unsigned;
	unsigned        pcpu_shift,
	                pcpu_scale,
	                pcpu_half;
	unsigned        busy_jifs;

	/* what info of the processes is shown */
	DIAG_LOG_INFO (cpuMonSegmentId, ("CPUMON:   PID  %%CPU      TIME+          COMMAND STAT  PPID PRIO NICE N(New),M(main thread)\n"));

# define UPSCALE 1000
# define CALC_STAT(name, val) div_t name = div((val), 10)
# define SHOW_STAT(name) name.quot, '0'+name.rem

	busy_jifs = cur_jif.busy - prev_jif.busy;
	/* This happens if there were lots of short-lived processes
	 * between two top updates (e.g. compilation) */
	if (total_pcpu < busy_jifs)
		total_pcpu = busy_jifs;

	/*
	 * CPU% = s->pcpu/sum(s->pcpu) * busy_cpu_ticks/total_cpu_ticks
	 * (pcpu is delta of sys+user time between samples)
	 */
	/* (cur_jif.xxx - prev_jif.xxx) and s->pcpu are
	 * in 0..~64000 range (HZ*update_interval).
	 * we assume that unsigned is at least 32-bit.
	 */
	pcpu_shift = 6;
	pcpu_scale = UPSCALE * 64 * (uint16_t) busy_jifs;
	if (pcpu_scale == 0)
		pcpu_scale = 1;
	while (pcpu_scale < (1U << (BITS_PER_INT - 2)))
	{
		pcpu_scale *= 4;
		pcpu_shift += 2;
	}
	tmp_unsigned = (uint16_t) (cur_jif.total - prev_jif.total) * total_pcpu;
	if (tmp_unsigned != 0)
		pcpu_scale /= tmp_unsigned;
	/* we want (s->pcpu * pcpu_scale) to never overflow */
	while (pcpu_scale >= 1024)
	{
		pcpu_scale /= 4;
		pcpu_shift -= 2;
	}
	pcpu_half = (1U << pcpu_shift) / 20;
	/* Ok, all preliminary data is ready, go through the list */

	for (n = 0; n < ntop; n++)
	{
		CALC_STAT (pcpu, (top[n].pcpu * pcpu_scale + pcpu_half) >> pcpu_shift);

		div_sec = div (top[n].ticks, 100);
		div_min = div (div_sec.quot, 60);

		//TBD - check if removing state changes performance

		if (top[n].new)
		{
			//display all the info

			if (top[n].pid == top[n].process_pid)
			{
				DIAG_LOG_INFO (cpuMonSegmentId, ("CPUMON: %5u %3u.%c %4u:%02u.%02u %16s    %c %5u %4d %4d NM\n", top[n].pid, SHOW_STAT (pcpu), div_min.quot, div_sec.quot, div_sec.rem, top[n].comm, top[n].state, top[n].ppid, top[n].priority, top[n].nice));
			}
			else
			{
				DIAG_LOG_INFO (cpuMonSegmentId, ("CPUMON: %5u %3u.%c %4u:%02u.%02u %16s    %c %5u %4d %4d NM\n", top[n].pid, SHOW_STAT (pcpu), div_min.quot, div_sec.quot, div_sec.rem, top[n].comm, top[n].state, top[n].process_pid, top[n].priority, top[n].nice));
			}
		}
		else if (top[n].pcpu > 0)
		{
			//display only changing info

			//TBD - check the difference if 0 ticks (top[n].pcpu) or 0 displayed: pcpu
			//pcpu.quot > 0 || pcpu.rem > 0

			//TBD- check if removing command changes performance

			DIAG_LOG_INFO (cpuMonSegmentId, ("CPUMON: %5u %3u.%c %4u:%02u.%02u %16s    %c\n", top[n].pid, SHOW_STAT (pcpu), div_min.quot, div_sec.quot, div_sec.rem, top[n].comm, top[n].state));
		}
	}

#undef UPSCALE
#undef SHOW_STAT
#undef CALC_STAT

	for (n = 0; n < ntop_prev; n++)
	{
		if (top_prev[n].seen == 0)
		{
			DIAG_LOG_INFO (cpuMonSegmentId, ("CPUMON: Disappeared: pid %5u, command: %s\n", top[n].pid, top[n].comm));
		}
	}

}

//void *CPU_Malloc(uint32_t size)
//{
//       return MEMMAN_API_AllocStaticP(gCPU_MemoryPool, size);
//}
//
//SYSTEM_STATUS CPU_Free(void *ptr)
//{
//       return MEMMAN_API_FreeStaticP(gCPU_MemoryPool, ptr);
//}
//
//int CPU_PrintMsg(char *msg)
//{
//      DIAG_DECLARE_FUNCTION("CPU_PrintMsg");
//      DIAG_LOG_INFO(cpuMonSegmentId, ("%s", msg));
//
//      return 0;
//}
//
//int CPU_PrintError(char *msg)
//{
//       DIAG_DECLARE_FUNCTION("CPU_PrintError");
//       DIAG_LOG_ERROR(cpuMonSegmentId, ("%s", msg));
//
//       return 0;
//}

void           *top_main (void *pvArgs)
{
	unsigned        interval;
	top_status_t   *temp_top;

	DIAG_DECLARE_FUNCTION ("top_main");
	INIT_G ();

	interval = 1;

	top = top1;
	top_prev = top2;
	ntop_prev = 0;

//TBD -read from interval in seconds
//      interval = 

	/* change to /proc */
	//TBD - add what if fails
	//chdir("/proc");

	load_fd = fopen ("/proc/loadavg", "r");
	//TBD - do something if fails
	stat_fd = fopen ("/proc/stat", "r");
	//TBD - do something if fails
	uptime_fd = fopen ("/proc/uptime", "r");
	//TBD - do something if fails
	proc_dir_fd = opendir ("/proc");
	if (proc_dir_fd == NULL)
	{
		DIAG_LOG_ERROR (cpuMonSegmentId, ("CPUMON: failed to open /proc\n"));
		return 0;
	}
	//TBD - do something if fails

	build_dir_cache ();

	while (1)
	{

		prepare_dir_cache ();
		prepare_stat_files_cache ();

		procps_scan ();

		if (ntop == 0)
		{
			DIAG_LOG_ERROR (cpuMonSegmentId, ("CPUMON: no process info in /proc\n"));
			break;
		}

		clean_dir_cache ();
		clean_stat_files_cache ();

		display_process_list ();

		temp_top = top_prev;
		top_prev = top;
		top = temp_top;
		ntop_prev = ntop;

		sleep (interval);
	}			/* end of "while (1)" */

	return 0;
}

static void    *SysinitCBThread (void *params)
{
	CB_PARAMS      *cb_params = (CB_PARAMS *) params;

	if (cb_params != NULL)
	{
		(void) SYSINIT_API_NotifyRunLevelChanged (cb_params->handle, cb_params->new_run_level);
	}

	return (NULL);
}

//void CPU_MON_SYSINIT_SetComponentHandle(SYSINIT_ComponentHandle handle)
//{
//      CpuMonSysinitComponentHandle = handle;
//
//}
SYSINIT_STATUS CPU_MON_NotifyNewState (SYSINIT_API_RunLevelNotification state, SYSINIT_ComponentHandle handle)
{
	pthread_t       sysinit_cb_thread;
	SYSINIT_STATUS  status = SYSINIT_STATUS_NOT_OK;
	int32_t         rv;

	DIAG_DECLARE_FUNCTION ("CPU_MON_NotifyNewState");

	f_params.new_run_level = state;
	f_params.handle = handle;

	DIAG_LOG_INFO (cpuMonSegmentId, ("handle=%d, state=%d", handle, state));

	/* Start a thread */
	rv = pthread_create (&sysinit_cb_thread, NULL, SysinitCBThread, &f_params);

	if (rv == 0)
	{
		rv = pthread_detach (sysinit_cb_thread);
		/* STBS return an error from this so ignore return value for now */
		status = SYSINIT_STATUS_OK;
	}
	return (status);
}

SYSTEM_STATUS CPU_MON_RunLevelRequest (SYSINIT_RunLevelRequest newstate, SYSINIT_ComponentHandle handle)
{

	SYSTEM_STATUS   status = CPU_MON_STATUS_OK;

	DIAG_DECLARE_FUNCTION ("CPU_MON_RunLevelRequest");

	/*if ( flag == 0 )
	   {
	   flag = 1;
	   status = DIAG_LOG_Init();
	   if(status != DIAG_LOG_STATUS_SUCCESS){
	   printf("CPUMON: Failed upon calling: DIAG_LOG_Init\n");      
	   return status;
	   }
	   status = DIAG_LOG_RegisterTraceSegment(CPU_MON_SEGMENT_NAME,(uint32_t)strlen(CPU_MON_SEGMENT_NAME), NULL, &cpuMonSegmentId);
	   if( status != DIAG_LOG_STATUS_SUCCESS){
	   printf("CPUMON: Failed upon calling: DIAG_LOG_Init\n");      
	   return status;
	   }
	   } */

//      status = MEMMAN_Init();
//      if (!(SYSTEM_STATUS_IS_OK(status)))
//      {
//               DIAG_LOG_ERROR(cpuMonSegmentId, ("MEMMAN_Init Status[0x%X]", status));
//              return status = CPU_MON_STATUS_NOT_OK;
//      }
//              status = SYSTEMITC_API_Init();
//      if (!(SYSTEM_STATUS_IS_OK(status)))
//      {
//                      DIAG_LOG_ERROR(cpuMonSegmentId, ("SYSTEMITC_API_Init Status[0x%X]", status));
//              return status = CPU_MON_STATUS_NOT_OK;
//      }
//      status = SYSTEMUTIL_THR_Init();
//      if (!(SYSTEM_STATUS_IS_OK(status)))
//      {
//              DIAG_LOG_ERROR(cpuMonSegmentId, ("SYSTEMUTIL_THR_Init Status[0x%X]", status));
//              return status = CPU_MON_STATUS_NOT_OK;
//      }
//      status = MEMMAN_API_MemoryPoolCreateP(&gCPU_MemoryPool, /* Mem pool handle */
//                                      "CPU_MEMPOOL", /* pool name from cfg file */
//                                      0U,             /* flags */
//                                      NULL,           /* Let MemMan decide address */
//                                      16436U /*MIN_STACK_SIZE */ * 6U, /* CPU Threads TODO: take size from cfg file */
//                                      MEMMAN_API_MEMORY_POOL_NO_CHUNK, /* Pool is not growable */
//                                      0U);
//                                                              
//    SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextCreate(&g_CPU_Context,
//                                                                      CPU_Malloc,
//                                                                      CPU_Free,
//                                                                      CPU_PrintMsg,
//                                                                      CPU_PrintError);
//

	switch (newstate)
	{
		case SYSINIT_RunLevelRequestInitialise:
			//save the sysinit handle 
			//CPU_MON_SYSINIT_SetComponentHandle(handle);

			status = CPU_Usage_Monitoring_Init ();
			if (status != CPU_MON_STATUS_OK)
			{
				DIAG_LOG_INFO (cpuMonSegmentId, ("SYSINIT_RunLevelRequestInitialise"));
			}
			DIAG_LOG_INFO (cpuMonSegmentId, ("SYSINIT_RunLevelRequestInitialise"));
			SYSINIT_API_NotifyRunLevelChanged (handle, SYSINIT_API_RunLevelNotificationInitialised);
			//CPU_MON_NotifyNewState(SYSINIT_API_RunLevelNotificationInitialised ,handle);          
			break;
		case SYSINIT_RunLevelRequestPrepare:
			DIAG_LOG_INFO (cpuMonSegmentId, ("CPUMON: got SYSINIT_RunLevelRequestPrepare state request. Nothing to do.\n"));
			SYSINIT_API_NotifyRunLevelChanged (handle, SYSINIT_API_RunLevelNotificationPrepared);
			//CPU_MON_NotifyNewState(SYSINIT_API_RunLevelNotificationPrepared ,handle);
			break;
		case SYSINIT_RunLevelRequestActive:
			DIAG_LOG_INFO (cpuMonSegmentId, ("CPUMON: got SYSINIT_RunLevelRequestActive state request. Nothing to do.\n"));
			SYSINIT_API_NotifyRunLevelChanged (handle, SYSINIT_API_RunLevelNotificationActive);
			//CPU_MON_NotifyNewState(SYSINIT_API_RunLevelNotificationActive ,handle);
			break;
		case SYSINIT_RunLevelRequestPVR:
			DIAG_LOG_INFO (cpuMonSegmentId, ("CPUMON: got SYSINIT_RunLevelRequestPVR state request. Nothing to do.\n"));
			SYSINIT_API_NotifyRunLevelChanged (handle, SYSINIT_API_RunLevelNotificationPVR);
			//CPU_MON_NotifyNewState(SYSINIT_API_RunLevelNotificationPVR ,handle);
			break;
		case SYSINIT_RunLevelRequestStandby:
			DIAG_LOG_INFO (cpuMonSegmentId, ("CPUMON: got SYSINIT_RunLevelRequestStandby state request. Nothing to do.\n"));
			SYSINIT_API_NotifyRunLevelChanged (handle, SYSINIT_API_RunLevelNotificationStandby);
			//CPU_MON_NotifyNewState(SYSINIT_API_RunLevelNotificationStandby ,handle);
			break;
		case SYSINIT_RunLevelRequestShutdown:
			DIAG_LOG_INFO (cpuMonSegmentId, ("CPUMON: got SYSINIT_RunLevelRequestShutdown state request. Nothing to do.\n"));
			SYSINIT_API_NotifyRunLevelChanged (handle, SYSINIT_API_RunLevelNotificationShutdown);
			//CPU_MON_NotifyNewState(SYSINIT_API_RunLevelNotificationShutdown ,handle);
			break;
		default:
			break;
	}
	return SYSINIT_STATUS_OK;
}

int CPU_Usage_Monitoring_Init (void)
{

	SYSTEM_STATUS   status = CPU_MON_STATUS_OK;

	DIAG_DECLARE_FUNCTION ("CPU_Usage_Monitoring_Init");
	SYSTEMUTIL_THR_InitThreadParam (&cpuUsageThread);

	/* Initialise DIAG and register segment */
	status = DIAG_LOG_Init ();
	if (status != DIAG_LOG_STATUS_SUCCESS)
	{
		printf ("CPUMON: Failed upon calling: DIAG_LOG_Init\n");
		return status;
	}
	status = DIAG_LOG_RegisterTraceSegment (CPU_MON_SEGMENT_NAME, (uint32_t) strlen (CPU_MON_SEGMENT_NAME), NULL, &cpuMonSegmentId);
	if (status != DIAG_LOG_STATUS_SUCCESS)
	{
		printf ("CPUMON: Failed upon calling: DIAG_LOG_Init\n");
		return status;
	}

	//status = DIAG_LOG_FormatTraceSegment(cpuMonSegmentId,"MW",CPU_MON_SEGMENT_NAME,"");
	//if( status != DIAG_LOG_STATUS_SUCCESS){
	//printf("CPUMON: Failed upon calling: DIAG_LOG_Init\n"); 
	//return status;
	//}

	if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_SetPriority (&cpuUsageThread, SYSTEMUTIL_THR_PRIORITY_MIN))
	{
		while (1)
		{
			DIAG_LOG_INFO (cpuMonSegmentId, ("CPUMON: failed to set the priority of thread\n"));
			sleep (1);
		}
	}
	else
	{
		if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Create (&cpuUsageThread, "CPU_MON_THREAD", top_main, (void *) NULL, /*g_MSL_Context */ gDiagSUCtx))
		{
			while (1)
			{
				DIAG_LOG_INFO (cpuMonSegmentId, ("CPUMON: failed to create the writer thread\n"));
				sleep (1);

			}
		}
		else
		{
			//should be info. it's warning to release_debug mode
			DIAG_LOG_WARN (cpuMonSegmentId, ("CPUMON: Created CPU Usage thread successfully!\n"));
		}
	}
	return;
}

//      status = SYSTEMUTIL_THR_InitThreadParam(&cpuUsageThread);
//      if (!SYSTEM_STATUS_IS_OK(status)) {
//              DIAG_LOG_ERROR(cpuMonSegmentId,("SYSTEMUTIL_THR_InitThreadParam status=%d", SYSTEM_STATUS_GET_STATUS(status)));
//              return status;
//      }
//
//      status = SYSTEMUTIL_THR_SetPriority(&cpuUsageThread, SYSTEMUTIL_THR_PRIORITY_MIN);
//      if (!SYSTEM_STATUS_IS_OK(status)) {
//              DIAG_LOG_ERROR(cpuMonSegmentId,("SYSTEMUTIL_THR_SetPriority status=%d", SYSTEM_STATUS_GET_STATUS(status)));
//              return status;
//      } 
//      
//      /* Create CPU thread */
//      status = SYSTEMUTIL_THR_Create(&cpuUsageThread, 
//                                                                      "CPU_MON_THREAD", 
//                                                                      top_main, 
//                                                                      NULL, 
//                                                                      g_CPU_Context);
//      if (!SYSTEM_STATUS_IS_OK(status)) {
//              DIAG_LOG_ERROR(cpuMonSegmentId,("SYSTEMUTIL_THR_Create status=%d", status));
//              while(1)
//                      {
//                              DIAG_LOG_ERROR(cpuMonSegmentId,("CPUMON: SYSTEMUTIL_THR_Create status=%d", SYSTEM_STATUS_GET_STATUS(status)));
//                              sleep(1);
//                      
//                      }
//              return status;
//      } 
//              
//      return 0;
//                      //should be info. it's warning to release_debug mode
//                      DIAG_LOG_WARN(cpuMonSegmentId,("CPUMON: Created CPU Usage thread successfully!\n"));
//}
