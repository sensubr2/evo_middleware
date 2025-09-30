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
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#include "ixml.h"
#include "ustring.h"
#include "ums_common.h"
#include "ums_test.h"
#include "xml_parse_utils.h"

bool XML_parseBool(const DOMString value)
{
    bool result = false;

    if (value != NULL)
    {
        int v_on;
        int v_true;

        v_on = ustrcasecmp(U("on"), value);
        v_true = ustrcasecmp(U("true"), value);

        if ((v_on == 0) || (v_true == 0))
        {
            result = true;
        }
        else
        {
            long n = 0;

            /* Try read as a number */
            n = ustrtol(value, NULL, 10);

            if (n != 0)
            {
                result = true;
            }
        }
    }

    return result;
}

uint32_t XML_parseUint32(const DOMString value)
{
    unsigned long result = 0u;


    if (value != NULL)
    {
        /* Check for negative sign. For now we are not concerned about any other
         * formatting issues in the DOMString passed for conversion.
         */
        if (*value != (char)'-')
        {
            result = strtoul((char *)value, NULL, 10);

            if (result >= UINT32_MAX)
            {
                result = UINT32_MAX;
            }
        }
    }
    return (uint32_t)result;
}

void XML_parseXuint64(const DOMString value, xuint64_t *out)
{
    xuint64_t max_div_10;
    xuint64_t max;
    xuint64_t ten;
    xuint64_t add_limit;
    xuint64_t result;
    xuint64_t units_digit;
    uint32_t digit;

    if (out == NULL)
    {
        DBG(("Invalid arguments received, ignoring conversion to "
             "64-bit value"));
    }
    else if (value == NULL)
    {
        *out = u32_to_xuint64_t(0u, 0u);
    }
    else
    {
        /* Get the MAX 64-bit value. */
        max = u32_to_xuint64_t(UINT32_MAX, UINT32_MAX);
        ten = u32_to_xuint64_t(0u, 10u);
        max_div_10 = xuint64_t_div(&max, &ten);
        result = u32_to_xuint64_t(0u, 0u);

        while (isdigit((int)*value))
        {
            digit = *value - (uint32_t)'0';

            /* See if we can satisfy the multiplication part of the
             * operation. */
            if (xuint64_t_cmp(&result, &max_div_10) < 1)
            {
                result = xuint64_t_mult(&result, &ten);

                /* See if we can update units place as well. */
                units_digit = u32_to_xuint64_t(0u, digit);
                add_limit = xuint64_t_sub(&max, &units_digit);

                if (xuint64_t_cmp(&result, &add_limit) < 0)
                {
                    result = xuint64_t_add(&result, &units_digit);
                }
                else
                {
                    result = max;
                }

            }
            else
            {
                result = max;
            }

            if (xuint64_t_cmp(&result,&max) == 0)
            {
                break;
            }

            value++;
        }
        *out = result;
    }
}

