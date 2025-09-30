/*
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <pthread.h>

#include "TestRun.h"

#include "system_common.h"
#include "real_systemlocator.h"
#include "memwatch_syslocator_fake.h"
#include "memwatch.h"

struct locator_entry {
    SYSTEMLOCATOR_Handle handle;
    uint8_t *value;
    const char *file;
    int line;
    struct locator_entry *next;
};

/* Count the number of leaks detected so that we can output a message when the
   test harness exits. */
static int f_leak_count = 0;

static FILE *f_logfp;

/* Linked list of created system locators */
static struct locator_entry *f_locators = NULL;

/* Counter holding the number of times init has been called, decremented when
 term is called. */
static volatile int f_fakeSYSTEMLOCATORInit = 0;

/* Used to protect access to the locators linked list and init count. */
static pthread_mutex_t f_mutex = PTHREAD_MUTEX_INITIALIZER;

/**
 * Add a SYSTEMLOCATOR handle to our linked list of created handles.
 *
 * @param handle The handle to add.
 *
 * @param file The file the call to create the handle came from.
 *
 * @param line The line in the file where the call to create the handle came from.
 */
static void add_locator_entry(SYSTEMLOCATOR_Handle handle,
                              const char *file, int line)
{
    struct locator_entry *entry;
    uint32_t size;

    pthread_mutex_lock(&f_mutex);

    entry = calloc(1, sizeof(*entry));

    entry->handle = handle;
    (void)SYSTEMLOCATOR_GetSize(handle, &size);
    entry->value = malloc((size_t)size);
    (void)SYSTEMLOCATOR_GetURI(handle, size, entry->value);
    entry->file = file;
    entry->line = line;
    entry->next = f_locators;

    f_locators = entry;

    pthread_mutex_unlock(&f_mutex);
}

/**
 * Remove a SYSTEMLOCATOR handle from our linked list of created handles.
 *
 * @param handle The handle to remove.
 */
static void remove_locator_entry(SYSTEMLOCATOR_Handle handle)
{
    struct locator_entry *entry, *prev = NULL;

    pthread_mutex_lock(&f_mutex);

    for (entry = f_locators; entry != NULL; entry = entry->next)
    {
        if (entry->handle == handle)
        {
            if (prev)
            {
                prev->next = entry->next;
            }
            else
            {
                f_locators = entry->next;
            }

            free(entry->value);
            free(entry);
            break;
        }

        prev = entry;
    }

    if (entry == NULL)
    {
        fprintf(f_logfp, "!Destroy of unregistered SYSTEMLOCATOR detected!\n");
    }

    pthread_mutex_unlock(&f_mutex);
}

/**
 * Output and free the entries stored in the locators linked list.
 *
 * @param suite The test suite that this report is being generated for.
 *
 * @param test The test that this report is being generated for.
 */
static void output_locator_entries(char *suite, char *test)
{
    struct locator_entry *entry, *next;

    fprintf(f_logfp, "*\n* SYSTEMLOCATOR Leaks for %s : %s\n*\n", suite, test);

    for (entry = f_locators; entry != NULL; entry = next)
    {

        fprintf(f_logfp, "Unfreed SYSTEMLOCATOR: Created @ %s:%d value: \"%s\"\n",
                entry->file, entry->line, (char *)entry->value);

        next = entry->next;

        free(entry->value);
        free(entry);

        f_leak_count++;
    }

    fprintf(f_logfp, "\n");
}

void fakeSYSTEMLOCATOR_InitWrapper(void)
{
    f_logfp = fopen("/NDS/systemlocator.log", "w");

    if (f_logfp == NULL)
    {
        fprintf(stderr, "Failed to create /NDS/systemlocator.log will log to stderr\n");
        f_logfp = stderr;
    }

}

int fakeSYSTEMLOCATOR_TermWrapper(void)
{
    if (f_logfp != stderr)
    {
        fclose(f_logfp);
    }

    return f_leak_count;
}

SYSTEM_STATUS fakeSYSTEMLOCATOR_Init(void)
{
    SYSTEM_STATUS status;

    pthread_mutex_lock(&f_mutex);

    status = SYSTEMLOCATOR_Init();

    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (f_fakeSYSTEMLOCATORInit == 0)
        {
            f_locators = NULL;
        }

        f_fakeSYSTEMLOCATORInit++;
    }

    pthread_mutex_unlock(&f_mutex);

    return status;
}

SYSTEM_STATUS fakeSYSTEMLOCATOR_Term(void)
{
    SYSTEM_STATUS status;

    pthread_mutex_lock(&f_mutex);

    status = SYSTEMLOCATOR_Term();

    if (SYSTEM_STATUS_IS_OK(status))
    {
        f_fakeSYSTEMLOCATORInit--;

        if (f_fakeSYSTEMLOCATORInit == 0)
        {
            if (f_locators)
            {
                CU_pSuite suite = CU_get_current_suite();
                CU_pTest test = CU_get_current_test();

                output_locator_entries(suite->pName, test ? test->pName : "");
            }
        }
    }

    pthread_mutex_unlock(&f_mutex);

    return status;
}

SYSTEM_STATUS fakeSYSTEMLOCATOR_Create(uint8_t *external_representationPtr,
                                       SYSTEMLOCATOR_Handle *handlePtr,
                                       const char* file, int line)
{
    SYSTEM_STATUS status = SYSTEMLOCATOR_Create(external_representationPtr,
                                                handlePtr);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        add_locator_entry(*handlePtr, file, line);
    }

    return status;
}

SYSTEM_STATUS fakeSYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_Protocol protocol,
                                            SYSTEMLOCATOR_Type type,
                                            SYSTEMLOCATOR_Handle *handle,
                                            const char* file, int line)
{
    SYSTEM_STATUS status = SYSTEMLOCATOR_CreateEmpty(protocol, type, handle);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        add_locator_entry(*handle, file, line);
    }

    return status;
}

SYSTEM_STATUS fakeSYSTEMLOCATOR_Clone(SYSTEMLOCATOR_Handle handle,
                                      SYSTEMLOCATOR_Handle *clone_handle,
                                      const char* file, int line)
{
    SYSTEM_STATUS status = SYSTEMLOCATOR_Clone(handle, clone_handle);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        add_locator_entry(*clone_handle, file, line);
    }

    return status;
}

SYSTEM_STATUS fakeSYSTEMLOCATOR_DeSerialize(const uint8_t *const serializedBuffer,
                                            SYSTEMLOCATOR_Handle *const handle,
                                            uint32_t *const bytesReadPtr,
                                            const char* file, int line)
{
    SYSTEM_STATUS status = SYSTEMLOCATOR_DeSerialize(serializedBuffer,
                                                     handle,
                                                     bytesReadPtr);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        add_locator_entry(*handle, file, line);
    }

    return status;
}

SYSTEM_STATUS fakeSYSTEMLOCATOR_Delete(SYSTEMLOCATOR_Handle handle)
{
    SYSTEM_STATUS status = SYSTEMLOCATOR_Delete(handle);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        remove_locator_entry(handle);
    }

    return status;
}
