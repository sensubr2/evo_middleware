/*
 * Copyright Synamedia, All rights reserved
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <ucontext.h>
#include <unistd.h>
#include <errno.h>
#include <time.h>
#include <fcntl.h>
#include <execinfo.h>
#include "crashlogger.h"
#include <syslog.h>
#ifdef ENABLE_CLOUD_LOGGING
#include "cloud_logger_common.h"
#endif

#define PROCESS_DBG_INFO(x)
#define PROCESS_DBG_ERROR(x)
//#define PROCESS_DBG_INFO(params)    printf("[CRASH REPORTING ] "); printf params; printf("\n");fflush(stdout);
//#define PROCESS_DBG_ERROR(params)   printf("[CRASH REPORTING ERROR] "); printf params; printf("\n");fflush(stdout);

#define BUFFER_SIZE             4096/*Buffer for crash logging */
#define MEMINFO_FILE_PATH_SIZE  64  /*size of buffer to hold path */
#define NUM_OF_TRACES_MEMINFO   5   /*No of lines of traces needed*/
#define PATHNAME_SIZE           256 /*pmap buffer*/
#define PERM_STRING_BUFFER      5   /*buffer to hold perm info*/

/* Accessing or modifying shared objects in signal handlers can result in race
 * conditions that can leave data in an inconsistent state. The two exceptions
 * (C Standard, 5.1.2.3, paragraph 5) to this rule are the ability to read from
 * and write to lock-free atomic objects and variables of type volatile
 * sig_atomic_t.
 * Accessing any other type of object from a signal handler is undefined behavior
 * The type sig_atomic_t is the integer type of an object that can be accessed as
 * an atomic entity even in the presence of asynchronous interrupts.
 * The type of sig_atomic_t is implementation-defined, though it provides some
 * guarantees. Integer values ranging from SIG_ATOMIC_MIN through SIG_ATOMIC_MAX,
 * inclusive, may be safely stored to a variable of the type. In addition,
 * when sig_atomic_t is a signed integer type, SIG_ATOMIC_MIN must be no greater
 * than -127 and SIG_ATOMIC_MAX no less than 127. Otherwise, SIG_ATOMIC_MIN must
 * be 0 and SIG_ATOMIC_MAX must be no less than 255. The macros SIG_ATOMIC_MIN and
 * SIG_ATOMIC_MAX are defined in the header <stdint.h>.
*/
volatile sig_atomic_t pseudo_pid = 0;
#ifdef ENABLE_CLOUD_LOGGING
static void getSystemAndProcessInfo(void);
#endif
void SignalHandler(int signal, siginfo_t * info, void * _ucontext);

/* SIGILL- Illegal instruction
   SIGABRT - Process abort signal
   SIGFPE - an erroneous arithmetic operation, such as division by zero
   SIGBUS - incorrect memory access alignment or non-existent physical address.
   SIGSEGV -Invalid memory reference
   SIGSYS -The SIGSYS signal is sent to a process when it passes a bad argument
           to a system call
   */
void InstallSignal(PSEUDO_PID pPID)
{
    /* Crash logging is enabled by default. If crash logs are not needed,
    Add run time flag DISABLE_CRASH_LOGGING=1 in system.env */
    const char *val = getenv("DISABLE_CRASH_LOGGING");
    if((NULL != val) && (0 == strncmp(val, "1", 1)))
    {
        PROCESS_DBG_ERROR(("DISABLE_CRASH_LOGGING is set, signal handler will not be registerd"));
        return;
    }
    else
    {
        struct sigaction sigact = {0};
        sigact.sa_sigaction = SignalHandler;
        /*If SA_SIGINFO is specified in sa_flags, then sa_sigaction
         * (instead of sa_handler) specifies the  signal-handling function for
         * signum. This function receives the signal number as its first argument,
         * a pointer to a siginfo_t as its second argument and a pointer to a
         * ucontext_t (cast to void *) as its third argument.
         *If SA_RESETHAND is specified then it restores the signal action to the
         * default upon entry to the signal handler.
         */
        sigact.sa_flags = SA_RESETHAND | SA_SIGINFO;
        pseudo_pid = pPID;

        PROCESS_DBG_INFO(("Installing signal hanler for pPid[%d]", pseudo_pid));
        if (sigaction(SIGILL, &sigact, (struct sigaction *)NULL) < 0)
        {
            PROCESS_DBG_ERROR(("error setting signal handler for SIGILL"));
        }
        if (sigaction(SIGABRT, &sigact, (struct sigaction *)NULL) < 0)
        {
            PROCESS_DBG_ERROR(("error setting signal handler for SIGABRT"));
        }
        if (sigaction(SIGFPE, &sigact, (struct sigaction *)NULL) < 0)
        {
            PROCESS_DBG_ERROR(("error setting signal handler for SIGFPE"));
        }
        if (sigaction(SIGBUS, &sigact, (struct sigaction *)NULL) < 0)
        {
            PROCESS_DBG_ERROR(("error setting signal handler for SIGBUS"));
        }
        if (sigaction(SIGSEGV, &sigact, (struct sigaction *)NULL) < 0)
        {
            PROCESS_DBG_ERROR(("error setting signal handler for SIGSEGV"));
        }
        if (sigaction(SIGSYS, &sigact, (struct sigaction *)NULL) < 0)
        {
            PROCESS_DBG_ERROR(("error setting signal handler for SIGSYS"));
        }
    }
}

#ifdef ENABLE_BACKTRACE
/* Obtain backtrace symbols as one string and write it to crashinfo.txt. */
void getBackTrace(crashInfo *data, void* callerAddress)
{
  void* addrList[BACKTRACE_FRAMES_MAX_STRING_SIZE] = {0};
  int backtraceFrameSize = 0, index = 0;
  char** symbolList = 0;

  backtraceFrameSize = backtrace(addrList, BACKTRACE_FRAMES_MAX_STRING_SIZE);

  /* overwrite sigaction with caller's address */
  addrList[1] = callerAddress;

  symbolList = backtrace_symbols(addrList, backtraceFrameSize);
  for (index = 0; index < backtraceFrameSize; ++index) {
     if ((getStringLength(data->stackFrames) +
          getStringLength(symbolList[index]) +
          sizeof(BACKTRACE_FRAME_STRING_START_DELIMITER)) >
          BACKTRACE_FRAMES_MAX_STRING_SIZE) {
        break;
     }
     stringConcat(data->stackFrames, BACKTRACE_FRAME_STRING_START_DELIMITER);
     stringConcat(data->stackFrames, symbolList[index]);
  }
#ifdef ENABLE_CLOUD_LOGGING
  syslog(LOG_ERR,"\n*** Crash log dump Start *** \n");
  syslog(LOG_ERR,"%s",data->stackFrames);
  syslog(LOG_ERR,"\n*** Crash log dump END *** \n");
  getSystemAndProcessInfo();
#endif

  free(symbolList);
}
#endif

#ifdef ENABLE_CLOUD_LOGGING
void getSystemAndProcessInfo(void)
{
    char filename[MEMINFO_FILE_PATH_SIZE] = "";
    FILE *fp = NULL;
    size_t bytes_read = 0;
    char buffer[BACKTRACE_FRAMES_MAX_STRING_SIZE] = "";
    double uptime_seconds = 0;
    double idle_seconds = 0;
    int days = 0;
    int hours = 0;
    int minutes = 0;
    int i =0;
    unsigned long start = 0;
    unsigned long end = 0;
    unsigned long offset = 0;
    unsigned long inode = 0;
    char permissions[PERM_STRING_BUFFER] = "";
    char pathname[PATHNAME_SIZE] = "";
    char *base = "";
    char permission_exec[6] = "r-xp";

    /* Initialize the buffer*/
    buffer[0] = '\0';
    filename[0]= '\0';

    /* Open the /proc/uptime file for reading*/
    fp = fopen("/proc/uptime", "r");
    if (fp == NULL)
    {
        perror("fopen");
        exit(EXIT_FAILURE);
    }
    /* Read the uptime and idle time from the file*/
    fscanf(fp, "%lf %lf", &uptime_seconds, &idle_seconds);
    fclose(fp);

    /* Calculate the uptime in days, hours, and minutes*/
    days = (int) uptime_seconds / (SECONDS_IN_A_DAY);
    hours = ((int) uptime_seconds % (SECONDS_IN_A_DAY)) / (SECONDS_IN_AN_HOUR);
    minutes = ((int) uptime_seconds % (SECONDS_IN_AN_HOUR)) / SECONDS_IN_A_MIN;

    bytes_read += sprintf(buffer, "\nSystem has been up for %d day(s), %d hour(s), and %d minute(s)\n", days, hours, minutes);

    /* Fetching Meminfo */
    fp = fopen("/proc/meminfo", "r");
    if (fp == NULL)
    {
        PROCESS_DBG_ERROR(("Failed to open /proc/meminfo"));
    }

    /* Read the first 5 lines of /proc/meminfo into buf */
    for (i = 0; i < NUM_OF_TRACES_MEMINFO; i++)
    {
        if(fgets(filename, MEMINFO_FILE_PATH_SIZE, fp) != NULL)
        {
           bytes_read += sprintf(buffer + bytes_read, "%s", filename);
        }
     }
    filename[0]= '\0';
    fclose(fp);

    /* Open /proc/pid/maps for reading */
    sprintf(filename, "/proc/%d/maps", getpid());
    fp = fopen(filename, "r");
    if (fp == NULL)
    {
        PROCESS_DBG_ERROR(("Failed to open maps file %s",filename));
        perror("fopen");
        return bytes_read;
    }

    while (fgets(buffer + bytes_read, BUFFER_SIZE - bytes_read, fp) != NULL)
    {
        sscanf(buffer + bytes_read, "%lx-%lx %4s %lx %*s %lu %255[^\n]", &start, &end, permissions, &offset, &inode, pathname);
        base = basename(pathname);

        if (permissions[2] == 'x')
        {
            bytes_read += sprintf(buffer + bytes_read, "%lx-%lx %s \n", start, end, base);
        }
    }

    fclose(fp);
    buffer[bytes_read+1] = '\0';
    syslog(LOG_ERR,"\n*** MEM log dump Start *** \n");
    syslog(LOG_ERR,"%s",buffer);
    syslog(LOG_ERR,"\n*** MEM log dump END *** \n");
#ifdef ENABLE_CLOUD_LOGGING_PERSISTENCE
    CloudloggerClient_persist_logs();
#endif

}
#endif

/* Call only asynchronous-safe functions within signal handlers.
 * When a signal occurs, the normal flow of control of a program is interrupted.
 * If a signal occurs that is being trapped by a signal handler, that handler is
 * invoked. When it is finished, execution continues at the point at which the
 * signal occurred. This arrangement can cause problems if the signal handler
 * invokes a library function that was being executed at the time of the signal
 * In general, it is not safe to invoke I/O functions from within signal
 * handlers .It should be ensured that  a function is included in the list of an
 * implementation's asynchronous-safe functions for all implementations the code
 * will run on before using them in signal handlers.
 * For more deatils see man page
 * http://man7.org/linux/man-pages/man7/signal-safety.7.html
*/
void SignalHandler(int signal,
                   siginfo_t __attribute__((unused)) *info,
                   void* _ucontext)
{
#ifndef ENABLE_CLARISSA
    int filedes = -1;
    struct stat fileStat = {0};
    ssize_t bytes = 0;
#endif
    crashInfo data = {0};
    ucontext_t* uc = (ucontext_t*)_ucontext;
    struct sigaction act = {0};
    struct timespec now;
    void* callerAddress = 0;

    PROCESS_DBG_INFO(("Received signal: %d \n", signal));
    /* sigemptyset simply initializes the signalmask to empty, such that it is
     * guaranteed that no signal would be masked.ie all signals will be received)
     */
    sigemptyset(&act.sa_mask);
    /* The signal mask of a signal handler means that while the signal handler
     * is executing, the signals that are in the mask will be blocked - i.e.
     * those signals will not be handled as long as they are blocked. When the
     * signal handler are finished, the signals in will be unblocked. A signal
     * that is blocked isn't "lost", it will be handled when that particular
     * signal is unblocked again.
     */
    sigaddset(&act.sa_mask, SIGILL);
    sigaddset(&act.sa_mask, SIGABRT);
    sigaddset(&act.sa_mask, SIGFPE);
    sigaddset(&act.sa_mask, SIGBUS);
    sigaddset(&act.sa_mask, SIGSEGV);
    sigaddset(&act.sa_mask, SIGSYS);
    sigprocmask(SIG_SETMASK, &act.sa_mask, NULL);

#ifndef ENABLE_CLARISSA
    /* Get deviceContext info stored in PLATFORM_ANALYTICS_LOGGER_DEVICE_CONTEXT_PATH */
    /*The file is opened in readonly mode.*/
    filedes = open(PLATFORM_ANALYTICS_LOGGER_DEVICE_CONTEXT_PATH, O_RDONLY);
    if(filedes >= 0)
    {
        /* File should have size restriction */
        if((fstat(filedes, &fileStat) >= 0) &&
           (fileStat.st_size <= PLATFORM_ANALYTICS_LOGGER_DEVICE_CONTEXT_MAX_SIZE_IN_BYTES))
        {
            bytes = read(filedes, data.deviceContext,
                    PLATFORM_ANALYTICS_LOGGER_DEVICE_CONTEXT_MAX_SIZE_IN_BYTES);
            if(bytes == 0)
            {
                PROCESS_DBG_ERROR(("read[%s] failed",
                                 PLATFORM_ANALYTICS_LOGGER_DEVICE_CONTEXT_PATH));
            }
        }
        close(filedes);
    }

    /* Resetting filedes, bytes, fileStat */
    filedes = -1;
    bytes = 0;
    memset_s(&fileStat, sizeof(fileStat), 0x00, sizeof(fileStat));
#endif

    clock_gettime(CLOCK_REALTIME, &now);
    data.timeInSeconds = now.tv_sec;
    data.signal = signal;
    data.pPid = pseudo_pid;

/* Flags taken from
 * https://github.com/systemd/systemd/blob/master/src/basic/architecture.c
 */
#if defined(__ARM__)
    callerAddress = (void*)uc->uc_mcontext.arm_pc; // RIP: ARM specific
#elif defined(__aarch64__)
    callerAddress = (void*)uc->uc_mcontext.pc; // AARCH64 specific
#elif defined(__mips__)
    callerAddress = (void*)uc->uc_mcontext.pc; // MIPS specific
#elif defined(__x86_64__)
    callerAddress = (void*)uc->uc_mcontext.gregs[REG_RIP]; // x86_64 specific
#else
    #error Unsupported architecture. // TODO: Add support for other arch.
#endif

    convertHexadecimalAddressToString((size_t)callerAddress, data.stackFrames);

#ifdef ENABLE_BACKTRACE
    getBackTrace(&data, callerAddress);
#endif

#ifndef ENABLE_CLARISSA
    stringConcat(data.stackFrames, BACKTRACE_FRAME_STRING_END_DELIMITER);

    PROCESS_DBG_INFO(("writing %d %d %d %s %s \n", data.pPid, data.signal,
                       data.timeInSeconds, data.stackFrames, data.deviceContext));

    // For now Clarissa and IVPA mutually exclusive Logging_Service backends
    // crashinfo.txt file is required only for IVPA
    /*The file is opened in append mode.  Before each write(2), the file offset
     *is positioned at the end of the file, as if with lseek(2).
     *The modification of the file offset and the write operation are performed
     *as a single atomic step.
     */
    filedes = open(PLATFORM_ANALYTICS_LOGGER_CRASH_REPORT_STORAGE_PATH,
             O_RDWR | O_CREAT | O_APPEND, S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP);
    if(filedes < 0)
    {
        PROCESS_DBG_ERROR(("File open failed"));
        raise(signal);
        return;
    }
    /* File should have size restriction */
    if(fstat(filedes, &fileStat) < 0)
    {
        PROCESS_DBG_INFO(("fstat failed"));
        close(filedes);
        raise(signal);
        return;
    }
    if(fileStat.st_size > PLATFORM_ANALYTICS_LOGGER_CRASH_REPORT_MAX_SIZE_IN_BYTES)
    {
        PROCESS_DBG_INFO(("File Size: %d bytes\n", fileStat.st_size));
        close(filedes);
        raise(signal);
        return;
    }

    bytes = write(filedes, &data, sizeof(crashInfo));
    if (bytes != sizeof(crashInfo))
    {
        PROCESS_DBG_ERROR(("write failed"));
    }
    close(filedes);
#endif

    /*Call default handler*/
    raise(signal);
}
size_t getStringLength(char* string)
{
    size_t length = 0, index = 0;

    /* Iterate till end of dest string */
    for (index = 0; string[index] != '\0'; index++)
        length++;
    return length;
}

char* stringConcat(char* destPtr, const char* srcPtr)
{
     char* strRet = destPtr;
     if ((NULL != destPtr) && (NULL != srcPtr)) {

        /* Iterate till end of dest string */
        while ('\0' != *destPtr) {
           destPtr++;
        }

        /* Copy src string starting from the end NULL of dest */
        while ('\0' != *srcPtr) {
           *destPtr++ = *srcPtr++;
        }

         /* put NULL termination */
         *destPtr = '\0';
     }
     return strRet;
}
char* convertHexadecimalAddressToString(size_t hexValue, char *addressStr)
{
    /* Below code is standard itoa() implementation
       for index 16 without using sprintf */
    char           buf[ADDRESS_MAX_BUFF_SIZE] = {0};
    char*          dest = buf + sizeof(buf);
    unsigned char  sign = 0;

    /* if value is 0, that means address is NULL. return address string 0x0 */
    if (hexValue == 0) {
       memcpy(addressStr, "0x0", sizeof("0x0"));
       return addressStr;
    }

    /* Set the sign bit if the hexValue is negative */
    if ((size_t) hexValue < 0) {
       hexValue = -hexValue;
       sign = 1;
    }

    /* Init the string backwards */
    *--dest = '\0';

   /* Separate each hexadecimal digit and add to string backwards */
    while (hexValue) {
       * --dest = '0' + (hexValue & 0xf);
       if (*dest > '9') *dest += 'a' - '9' - 1;
       hexValue >>= 4;
    }

    /* Attach 0x before the string to specify hexadecimal value */
    *--dest = 'x';
    *--dest = '0';

    /* Attach sign if number is negative */
    if (sign) *--dest = '-';

    /* Copy dest to addressStr where getStringLength(dest) + 1 is
       destination string size which is equivalent to (buf + sizeof(buf) - dest) */
    memcpy(addressStr, dest, getStringLength(dest) + 1);
    return addressStr;
}
