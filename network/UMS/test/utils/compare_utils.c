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
 *
 * File :        compare_utils.c
 * Description :
 */

#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include <limits.h>
#include <sys/stat.h>

#include "ixml.h"
#include "xmldiff.h"

#include "ums_test.h"

#include "compare_utils.h"

/** Root location for XML files generated when actual and expected XML files do
 * not match.
 */
#define OUTPUT_ROOT    "/NDS/"


/** Print an XML node tree to a named file
 *
 * @param[in] filename - Name of output file
 *
 * @param[in] node - XML node tree
 */
static void fprintXML(const char *filename, IXML_Node *node)
{
    DOMString xml;
    FILE *file;

    xml = ixmlPrintNode(node);
    file = fopen(filename, "w");
    if (file != NULL)
    {
        fprintf(file, "%s", xml);
        fclose(file);
    }

    ixmlFreeDOMString(xml);
}

/** Normalizes file name by replacing slashes with underscores.
 *  Caller should ensure passing non-NULL input.
 *  Caller should ensure null-terminating the input.
 *
 * @param[in] fileName - File name.
 */
static void normalizeFileName(char *fileName)
{
    /* Replace all slashes with underscores in the file name. */
    while (*fileName != '\0')
    {
        if ((*fileName == '\\') || (*fileName == '/'))
        {
            *fileName = '_';
        }
        fileName++;
    }
}

int compareNodes_debug(const char *suite,
                       const char *comparison_name,
                       IXML_Node *actual,
                       IXML_Node *expected)
{
    int retval;
    char output_file[_POSIX_PATH_MAX];

    retval = compareNodes(expected, actual);

    if (retval != 0)
    {
        (void)snprintf(output_file, sizeof(output_file), OUTPUT_ROOT "fail_%s_%s_expected.xml",
                 suite, comparison_name);
        normalizeFileName(&output_file[sizeof(OUTPUT_ROOT) - 1u]);
        fprintXML(output_file, expected);

        (void)snprintf(output_file, sizeof(output_file), OUTPUT_ROOT "fail_%s_%s_actual.xml",
                 suite, comparison_name);
        normalizeFileName(&output_file[sizeof(OUTPUT_ROOT) - 1u]);
        fprintXML(output_file, actual);
    }

    return retval;
}

