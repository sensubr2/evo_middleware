/*
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#define _GNU_SOURCE /* for RTLD_NEXT symbol */
#include <unistd.h>
#include <string.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/select.h>
#include <dirent.h>
#include <sys/statvfs.h>

#include <semaphore.h>
#include <pthread.h>
#include <time.h>
#include <poll.h>

#include <dlfcn.h>

#define GET_REALFUNC(func) real_ ##func = dlsym(RTLD_NEXT, #func)

#define USE_REALPATH(type, path, func_call) \
    type result; \
    char *realpath; \
    realpath = toRealPath(path); \
    result = func_call; \
    free(realpath); \
    return result

char f_rootpath[PATH_MAX] = {0};

int (*real_open)(const char *path, int flags, mode_t mode);
int (*real_creat)(const char *pathname, mode_t mode);
int (*real___xstat)(int ver, const char *path, struct stat *buf);
int (*real___lxstat)(int ver, const char *path, struct stat *buf);
DIR *(*real_opendir)(const char *path);
int (*real_mkfifo)(const char *path, mode_t mode);
int (*real_mkdir)(const char *pathname, mode_t mode);
int (*real_unlink)(const char *path);
int (*real_rmdir)(const char *path);
int (*real_remove)(const char *path);
int (*real_rename)(const char *oldname, const char *newname);
FILE* (*real_fopen)(const char *filename, const char *mode);
FILE* (*real_freopen)(const char *filename, const char *mode, FILE *stream);

char *toRealPath(const char *path)
{
    char *realpath;

    if (path[0] == '/')
    {
        int l = strlen(path);
        /* Allow gcov .gcda files to be placed directly into the filesystem
           rather than into our fake root.
         */
        bool gcda = false;
        if (l > 5)
        {
            if (strcmp(path + l - 5, ".gcda") == 0)
            {
                gcda = true;
            }
        }
        if (gcda)
        {
            realpath = strdup(path);
        }
        else
        {
            asprintf(&realpath, "%s%s", f_rootpath, path);
        }
    }
    else
    {
        realpath = strdup(path);
    }
    return realpath;
}

/* stat is actually defined as an inline function that calls __xstat */
int __xstat(int ver, const char *path, struct stat *buf)
{
    USE_REALPATH(int, path, real___xstat(ver, realpath, buf));
}

/* lstat is actually defined as an inline function that calls __lxstat */
int __lxstat(int ver,const char *path, struct stat *buf)
{
    USE_REALPATH(int, path, real___lxstat(ver, realpath, buf));
}

int open(const char *path, int flags, mode_t mode)
{
    USE_REALPATH(int, path, real_open(realpath, flags, mode));
}

int creat(const char *path, mode_t mode)
{
    USE_REALPATH(int, path, real_creat(path, mode));
}

DIR *opendir(const char *path)
{
    USE_REALPATH(DIR *, path, real_opendir(realpath));
}

int mkfifo(const char *path, mode_t mode)
{
    USE_REALPATH(int, path, real_mkfifo(realpath, mode));
}

int mkdir(const char *path, mode_t mode)
{
    USE_REALPATH(int, path, real_mkdir(realpath, mode));
}

int unlink(const char *path)
{
    USE_REALPATH(int, path, real_unlink(realpath));
}

int rmdir(const char *path)
{
    USE_REALPATH(int, path, real_rmdir(realpath));
}

int remove(const char *path)
{
    USE_REALPATH(int, path, real_remove(realpath));
}

int rename(const char *oldname, const char *newname)
{
    int result;
    char *realoldpath;
    char *realnewpath;
    realoldpath = toRealPath(oldname);
    realnewpath = toRealPath(newname);

    result = real_rename(realoldpath, realnewpath);

    free(realoldpath);
    free(realnewpath);

    return result;
}

FILE *fopen (const char *path, const char *mode)
{
    USE_REALPATH(FILE *, path, real_fopen(realpath, mode));
}

FILE *freopen (const char *path, const char *mode, FILE *stream)
{
    USE_REALPATH(FILE *, path, real_freopen(realpath, mode, stream));
}

int pthread_attr_setinheritsched(pthread_attr_t *attr, int inheritsched)
{
    /* not available unless running as root */
    return 0;
}

int pthread_attr_setschedparam(pthread_attr_t *attr, const struct sched_param *param)
{
    /* not available unless running as root */
    return 0;
}

int pthread_attr_setscope(pthread_attr_t *attr, int contentionscope)
{
    /* not available unless running as root */
    return 0;
}

/** This function is used as the initial breakpoint when starting in a debugger.
 */
void fliploader_run_main(int (*mainFunc)(int, char**), int argc, char **argv)
{
    mainFunc(argc, argv);
}


int main(int argc, char* argv[])
{
    int len;
    int i;
    void *dlHandle = NULL;
    int (*mainFunc)(int, char**);
    int mainArgc;
    char **mainArgv;

    if (argc < 3)
    {
        fprintf(stderr, "Usage: %s <rootfs> <flipbinary> [<args...>]\n"
                        " <rootfs>     - Path to the root file system directory\n"
                        " <flipbinary> - Path to the FLIP .so file to run\n",
                        argv[0]);
        exit(1);
    }
    else
    {


        /* Check for a relative root fs path */
        if (*(argv[1]) != '/')
        {
            getcwd(f_rootpath, sizeof(f_rootpath));
        }
        strcat(f_rootpath, argv[1]);

        len = strlen(f_rootpath);

        if (f_rootpath[len-1] == '/')
        {
            f_rootpath[len-1] = 0;
        }

        /* Make the root fs path the current directory so relative path names
           work in the flip binary */
        if (chdir(f_rootpath) == -1)
        {
            perror("Failed to change to root fs directory!\n");
            exit(2);
        }

        GET_REALFUNC(__xstat);
        GET_REALFUNC(__lxstat);
        GET_REALFUNC(open);
        GET_REALFUNC(creat);
        GET_REALFUNC(opendir);
        GET_REALFUNC(mkfifo);
        GET_REALFUNC(mkdir);
        GET_REALFUNC(unlink);
        GET_REALFUNC(rmdir);
        GET_REALFUNC(remove);
        GET_REALFUNC(rename);
        GET_REALFUNC(fopen);
        GET_REALFUNC(freopen);

        dlHandle = dlopen(argv[2], RTLD_NOW|RTLD_GLOBAL);
        if (dlHandle == NULL)
        {
            fprintf(stderr, "Failed to load the flip binary (%s): %s\n", argv[2], dlerror());
            exit(3);
        }
        mainFunc = dlsym(dlHandle, "main");

        if (mainFunc == NULL)
        {
            fprintf(stderr, "Failed to find the 'main' symbol in the flip binary (%s): %s\n", argv[2], dlerror());
            exit(4);
        }
        else
        {
            fliploader_run_main(mainFunc, argc - 2, &argv[2]);
        }

        dlclose(dlHandle);

    }
    return 0;
}
