/*
    Copyright (c) NDS Limited 2011

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.


*************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h> /* definition of uint8_t, uint16_t, uint32_t... */
#include <stdbool.h>
#include <pthread.h>

#include "TestRun.h"

#include "system_common.h"
#include "real_systemstring.h"
#include "memwatch_sysstring_fake.h"
#include "memwatch.h"

struct string_entry {
    SYSTEMSTRING_Handle handle;
    uint32_t size;
    const char *file;
    int line;
    uint8_t ident[11];
    struct string_entry *next;
};

/* Count the number of leaks detected so that we can output a message when the
   test harness exits.
 */
static int f_leak_count = 0;

static FILE *f_logfp;

/* Linked list of created system strings */
static struct string_entry *f_strings = NULL;

/* Counter holding the number of times init has been called, decremented when
 term is called. */
static volatile int f_fakeSYSTEMSTRINGInit = 0;

/* Used to protect access to the strings linked list and init count. */
static pthread_mutex_t f_mutex = PTHREAD_MUTEX_INITIALIZER;

/**
 * Add a SYSTEMSTRING handle to our linked list of created handles.
 *
 * @param handle The handle to add.
 *
 * @param size The size of the string created.
 *
 * @param file The file the call to create the handle came from.
 *
 * @param line The line in the file where the call to create the handle came from.
 */
static void add_string_entry(SYSTEMSTRING_Handle handle, uint32_t size,
                                const char *file, int line)
{

    struct string_entry *entry;
    uint32_t actualLength = 0;

    pthread_mutex_lock(&f_mutex);
    entry = calloc(1, sizeof(*entry));
    entry->handle = handle;
    entry->size = size;
    entry->file = file;
    entry->line = line;

    (void)SYSTEMSTRING_GetBytes(handle, SYSTEMSTRING_ENCODING_UNCHANGED,
                sizeof(entry->ident) - 1, &actualLength, entry->ident);
    entry->ident[actualLength] = 0u;


    entry->next = f_strings;
    f_strings = entry;
    pthread_mutex_unlock(&f_mutex);

}

/**
 * Remove a SYSTEMSTRING handle from our linked list of created handles.
 *
 * @param handle The handle to remove.
 */
static void remove_string_entry(SYSTEMSTRING_Handle handle)
{
    struct string_entry *entry, *prev = NULL;

    pthread_mutex_lock(&f_mutex);

    for (entry = f_strings; entry; entry = entry->next)
    {
        if (entry->handle == handle)
        {
            if (prev)
            {
                prev->next = entry->next;
            }
            else
            {
                f_strings = entry->next;
            }
            free(entry);
            break;
        }
        prev = entry;
    }

    if (entry == NULL)
    {
        fprintf(f_logfp, "!Destroy of unregistered SYSTEMSTRING detected!\n");
    }

    pthread_mutex_unlock(&f_mutex);

}

/**
 * Output and free the entries stored in the strings linked list.
 *
 * @param suite The test suite that this report is being generated for.
 *
 * @param test The test  that this report is being generated for.
 */
static void output_string_entries(char *suite, char *test)
{
    struct string_entry *entry, *next;

    fprintf(f_logfp, "*\n* SYSTEMSTRING Leaks for %s : %s\n*\n", suite, test);

    for (entry = f_strings; entry; entry = next)
    {
        fprintf(f_logfp,  "Unfreed SYSTEMSTRING: Created @ %s:%d size %d first 10 bytes (max) \"%s\"\n",
                    entry->file, entry->line, entry->size, (char*)entry->ident);
        next = entry->next;
        free(entry);
        f_leak_count ++;
    }
    fprintf(f_logfp, "\n");
}

void fakeSYSTEMSTRING_InitWrapper(void)
{
    f_logfp = fopen( "/NDS/systemstring.log",  "w");
    if (f_logfp == NULL)
    {
        fprintf(stderr, "Failed to create /NDS/systemstring.log will log to stderr\n");
        f_logfp = stderr;
    }

}

int fakeSYSTEMSTRING_TermWrapper(void)
{
    if (f_logfp != stderr)
    {
        fclose(f_logfp);
    }
    return f_leak_count;
}

SYSTEM_STATUS fakeSYSTEMSTRING_Init(void)
{
    SYSTEM_STATUS status;
    pthread_mutex_lock(&f_mutex);
    status = SYSTEMSTRING_Init();
    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (f_fakeSYSTEMSTRINGInit == 0)
        {
            f_strings = NULL;
        }
        f_fakeSYSTEMSTRINGInit ++;
    }
    pthread_mutex_unlock(&f_mutex);
    return status;
}

SYSTEM_STATUS fakeSYSTEMSTRING_Term(void)
{
    SYSTEM_STATUS status;
    pthread_mutex_lock(&f_mutex);
    status = SYSTEMSTRING_Term();
    if (SYSTEM_STATUS_IS_OK(status))
    {

        f_fakeSYSTEMSTRINGInit --;
        if (f_fakeSYSTEMSTRINGInit == 0)
        {
            if (f_strings)
            {
                CU_pSuite suite = CU_get_current_suite();
                CU_pTest test = CU_get_current_test();
                output_string_entries( suite->pName, test ? test->pName: "");
            }
        }
    }
    pthread_mutex_unlock(&f_mutex);
    return status;
}

SYSTEM_STATUS fakeSYSTEMSTRING_Create(const uint8_t *encodedString,
        uint8_t byteLength,
        SYSTEMSTRING_Encoding encoding,
        SYSTEMLANG_ISO639 language,
        bool clonable, SYSTEMSTRING_Handle *handle, const char* file, int line)
{
    SYSTEM_STATUS status = SYSTEMSTRING_Create(encodedString, byteLength, encoding,
                                                language, clonable, handle);
    if (SYSTEM_STATUS_IS_OK(status))
    {
        add_string_entry(*handle, byteLength, file, line);
    }
    return status;
}

SYSTEM_STATUS fakeSYSTEMSTRING_CreateLong(const uint8_t *encodedString,
        uint16_t byteLength,
        SYSTEMSTRING_Encoding encoding,
        SYSTEMLANG_ISO639 language,
        bool clonable, SYSTEMSTRING_Handle *handle, const char* file, int line)
{
    SYSTEM_STATUS status = SYSTEMSTRING_CreateLong(encodedString, byteLength, encoding,
                                                language, clonable, handle);
    if (SYSTEM_STATUS_IS_OK(status))
    {
        add_string_entry(*handle, byteLength, file, line);
    }
    return status;
}

SYSTEM_STATUS fakeSYSTEMSTRING_Clone(SYSTEMSTRING_Handle handle,
        SYSTEMSTRING_Handle *clonedString, const char* file, int line)
{
    SYSTEM_STATUS status = SYSTEMSTRING_Clone(handle, clonedString);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        uint32_t byteLength;
        SYSTEMSTRING_GetByteLength(handle, SYSTEMSTRING_ENCODING_UNCHANGED, &byteLength);
        add_string_entry(*clonedString, byteLength, file, line);
    }
    return status;
}

SYSTEM_STATUS fakeSYSTEMSTRING_Destroy(SYSTEMSTRING_Handle handle)
{
    SYSTEM_STATUS status = SYSTEMSTRING_Destroy(handle);
    if (SYSTEM_STATUS_IS_OK(status))
    {
        remove_string_entry(handle);
    }
    return status;
}

