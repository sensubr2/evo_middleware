/*****************************************************************************
*  Copyright (c) 2021  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    dai-sdk
*  Task/Module Name    :    stb-tools
*  File Name           :    kthread-booster.c
*  Author              :    Suresh Kumar Thinakaran
*  Originated          :
*
*  Description         :    Implementation of boosting kernel thread 
*                           priority and policy to RR if its running in SCHED_OTHER
*
*
******************************************************************************/
#include<stdio.h>
#include<string.h>
#include<stdlib.h>
#include<unistd.h>
#include <dirent.h>
#include <sched.h>
#include <limits.h>

static DIR *g_proc_dir=NULL;


#define CONFIGURED_TIME (KERNEL_THREAD_BOOSTING_INTERVAL_IN_MS)*1000
#define PRIORITY_TO_SET KERNEL_THREAD_DEFAULT_MAX_PRIORITY
#define POLICY_RR_TO_SET SCHED_RR

#ifdef ENABLE_KTHREAD_BOOSTER_DEBUG
#define KTHREAD_BOOSTER_DEBUG(msg) printf msg
#else
#define KTHREAD_BOOSTER_DEBUG(msg)
#endif

#ifdef DAI_BOOST_THREAD_NAMES
#define KTHREAD_KWORKER_NAME "kworker"
#define KTHREAD_FLUSH_NAME "flush-"
#endif

#if defined (DAI_BOOST_THREAD_NAMES) || defined (ENABLE_KTHREAD_BOOSTER_DEBUG)
#define KTHREAD_BOOSTER_MAX_THREAD_NAME 50
static int get_process_name(const char *pid_proc_name, char *process_name);
#endif

#define KTHREAD_MAXIMUM_PID_TO_CHECK          32768
#define KTHREAD_PID_FREQUENCY_TO_ALLOW_SLEEP  255
#define KTHREAD_PID_FREQUENT_SLEEP_TIME       1 /*in micro second*/

static int SetPriorityForNewThread(void);
static int get_last_created_processid(void);
static void set_sched_and_priority(int process_id, int policy, unsigned int priority);
static void SetPriorityBasedOnPIDMethod(void);

int main(void)
{
    pid_t pid;
    int prev_last_created_pid = -1;

    pid = fork();

    /*In HD Zapper SAMV2 background running of process is not allowed in harden kernel
     * So running below functionality in child process to keep on
     * running in background and allowing parent process to exit
     **/

    if (pid == 0)
    {
        set_sched_and_priority(0, SCHED_RR, 90);

        g_proc_dir = opendir("/proc/");
        if (NULL == g_proc_dir)
        {
            KTHREAD_BOOSTER_DEBUG(("Couldn't open proc directory"));
            return -1;
        }
        while(1)
        {
#ifndef ENABLE_PID_BASED_KBOOSTER
            int curr_last_created_pid = get_last_created_processid();
            if (curr_last_created_pid != prev_last_created_pid)
            {
                prev_last_created_pid = curr_last_created_pid;
                SetPriorityForNewThread();
            }
#else
            SetPriorityBasedOnPIDMethod();
#endif
            usleep(CONFIGURED_TIME);
        }
        closedir(g_proc_dir);
    }

    return 0;
}

static int SetPriorityForNewThread(void)
{
    struct dirent *dp;
    struct sched_param sp;
#ifdef DAI_BOOST_THREAD_NAMES
    char copied_pname[KTHREAD_BOOSTER_MAX_THREAD_NAME]={0};
#endif
#if defined (DAI_BOOST_THREAD_NAMES) || defined (ENABLE_KTHREAD_BOOSTER_DEBUG)
    char process_name[KTHREAD_BOOSTER_MAX_THREAD_NAME]={0};
#endif
    int pid, policy;

    while ((dp = readdir(g_proc_dir)) != NULL)
    {
        /* Only interested in directories... */
        if (((dp->d_type & DT_DIR) == 0))
        {
            continue;
        }
        /* If it's not all numbers, it's not a PID */
        else if (check_numeric(dp->d_name))
        {
            continue;
        }
        else
        {
            pid = atoi(dp->d_name);
            policy = sched_getscheduler(pid);
            if(policy == SCHED_OTHER)
            {
#if defined (DAI_BOOST_THREAD_NAMES) || defined (ENABLE_KTHREAD_BOOSTER_DEBUG)
                if (get_process_name(dp->d_name, process_name))
                {
                    KTHREAD_BOOSTER_DEBUG(("Error getting process name from %s\n", dp->d_name));
                    continue;
                }
#endif
#ifdef DAI_BOOST_THREAD_NAMES
                strcpy(copied_pname,process_name);

                if( 0 == (strncmp(copied_pname,KTHREAD_KWORKER_NAME,strlen(KTHREAD_KWORKER_NAME))))
                {
                    strcpy(copied_pname,KTHREAD_KWORKER_NAME);
                }
                else if( 0 == (strncmp(copied_pname,KTHREAD_FLUSH_NAME,strlen(KTHREAD_FLUSH_NAME))))
                {
                    strcpy(copied_pname,KTHREAD_FLUSH_NAME);
                }

                /*DAI_BOOST_THREAD_NAMES can have a list of thread names for which priority need to be boosted.
                 *copied_pname will have shortest threadname form of kworker/flush- for easy comparison
                 **/
                if(strstr(DAI_BOOST_THREAD_NAMES,copied_pname) != NULL)
#endif 
                {
#if defined (DAI_BOOST_THREAD_NAMES) || defined (ENABLE_KTHREAD_BOOSTER_DEBUG)
                    KTHREAD_BOOSTER_DEBUG(("\nPriority and policy changed for %s :%u \n",process_name,pid));
#endif
                    sp.sched_priority = PRIORITY_TO_SET;
                    policy = POLICY_RR_TO_SET;
                    if (sched_setscheduler(pid, policy, &sp) < 0)
                    {
                        KTHREAD_BOOSTER_DEBUG(("\t Sched_setscheduler Failed"));
                    }
                }
            }
        }
    }
    rewinddir(g_proc_dir);
    return 0;
}

/* Returns 1 if non-numeric characters found */
int check_numeric(const char *string)
{
    int ret = 0;
    const char *c;

    for (c = string; *c != 0 && !ret; c++)
    {
        if (*c < '0' || *c > '9')
            ret = 1;
    }

    return ret;
}

#if defined (DAI_BOOST_THREAD_NAMES) || defined (ENABLE_KTHREAD_BOOSTER_DEBUG)

static int get_process_name(const char *pid_proc_name, char *process_name)
{
    FILE *fp;
    char filename[512], line[LINE_MAX];
    char *left, *right;
    int length;

    /* Could allocate filename dynamically, but this is easier... */
    snprintf(filename,sizeof(filename)-1, "/proc/%s/stat", pid_proc_name);

    fp = fopen(filename, "r");
    if (NULL == fp)
    {
        KTHREAD_BOOSTER_DEBUG(("Getting process name from %s\n", filename));
        KTHREAD_BOOSTER_DEBUG(("Couldn't open"));
        return -1;
    }

    if (fgets(line, LINE_MAX, fp) != line)
    {
        KTHREAD_BOOSTER_DEBUG(("Couldn't read line"));
        fclose(fp);
        return -1;
    }

    left = strchr(line, '(');
    right = strchr(line, ')');
    length = (int)((int)right - (int)left) - 1;

    process_name[length] = '\0';
    memcpy(process_name, left + 1, length);

    fclose(fp);

    return 0;
}

#endif

static int get_last_created_processid()
{
    float load_avg_1min;
    float load_avg_5min;
    float load_avg_15min;
    unsigned int num_runnable_entitles;
    unsigned int total_num_entities;
    int last_created_procid = -1;
    FILE *fp;

    fp = fopen("/proc/loadavg", "r");
    if (fp != NULL)
    {
        int ret = fscanf(fp, "%f %f %f %u/%u %d",
                             &load_avg_1min, &load_avg_5min, &load_avg_15min,
                             &num_runnable_entitles, &total_num_entities,
                             &last_created_procid);
        if (ret != 6)
        {
            KTHREAD_BOOSTER_DEBUG(("fscanf() FAILED for /proc/loadavg"));
        }

        if (0 != fclose(fp))
        {
            KTHREAD_BOOSTER_DEBUG(("fclose() FAILED for /proc/loadavg"));
        }
    }
    else
    {
        KTHREAD_BOOSTER_DEBUG(("fopen() FAILED for /proc/loadavg"));
    }

    return last_created_procid;
}

/*---------------------------------------------------------------------------*/
static void set_sched_and_priority(int process_id, int policy, unsigned int priority)
{
    struct sched_param sp;

    if (0 != sched_getparam(process_id, &sp))
    {
        KTHREAD_BOOSTER_DEBUG(("sched_getparam() FAILED for %d",process_id));
    }
    else
    {
        sp.sched_priority = priority;
        if (0 != sched_setscheduler(process_id, policy, &sp))
        {
            KTHREAD_BOOSTER_DEBUG(("sched_setscheduler() FAILED for %d",process_id));
        }
    }
}

/*This function checks policy from pid 0 to 32768 and changes priority
 * and policy if process running policy is SCHED_OTHER
 */
static void SetPriorityBasedOnPIDMethod(void)
{
    int policy;
    int pid=0;
    struct sched_param sp;

    for(pid=0;pid<KTHREAD_MAXIMUM_PID_TO_CHECK;++pid)
    {
        policy = sched_getscheduler(pid);

        if(policy == SCHED_OTHER)
        {
            sp.sched_priority = PRIORITY_TO_SET;

            policy = POLICY_RR_TO_SET;

            if (sched_setscheduler(pid, policy, &sp) < 0)
            {
                KTHREAD_BOOSTER_DEBUG(("sched_setscheduler() Failed for PID %d: %s", pid, strerror(errno)));
            }
            else
            {
                KTHREAD_BOOSTER_DEBUG(("Priority changed for pid:%u",pid));
            }
        }

        /*allow sleep for other processes to run*/
        if((pid%KTHREAD_PID_FREQUENCY_TO_ALLOW_SLEEP) == 0)
        {
            usleep(KTHREAD_PID_FREQUENT_SLEEP_TIME);
        }
    }
}

