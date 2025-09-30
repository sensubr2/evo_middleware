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
 */

#include <string.h>
#include <stdint.h>

#include "ustring.h"

#include "system_common.h"

#include "ums_common.h"
#include "ums_common_priv.h"

#include "ums_dxml.h"

#define LT_ESC              (uint8_t *)("&lt;")
#define GT_ESC              (uint8_t *)("&gt;")
#define AMP_ESC             (uint8_t *)("&amp;")
#define APOS_ESC            (uint8_t *)("&apos;")
#define QUOT_ESC            (uint8_t *)("&quot;")

#define LEN_LT_ESC          4u
#define LEN_GT_ESC          4u
#define LEN_AMP_ESC         5u
#define LEN_APOS_ESC        6u
#define LEN_QUOT_ESC        6u

#define TAG_OPEN            (uint8_t *)("<")
#define TAG_OPEN_TERM       (uint8_t *)("</")
#define TAG_CLOSE           (uint8_t *)(">")
#define TAG_CLOSE_STERM     (uint8_t *)("/>")

#define LEN_TAG_OPEN        1u
#define LEN_TAG_OPEN_TERM   2u
#define LEN_TAG_CLOSE       1u
#define LEN_TAG_CLOSE_STERM 2u

#define ATT_OPEN            (uint8_t *)("=\"")
#define ATT_CLOSE           (uint8_t *)("\"")

#define LEN_ATT_OPEN        2u
#define LEN_ATT_CLOSE       1u

#define NUM_CHARS(x)    LEN_##x

/** Append known length string to buffer with no escaping.
 *
 * @param[in,out] buff - input buffer
 * @param[in] text - text to add
 * @param[in] text_len - length of text
 *
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 */
static SYSTEM_STATUS appendStringKnownLen(struct dxml_buff *buff,
                                          const uint8_t *text,
                                          size_t text_len)
{
    SYSTEM_STATUS status = UMS_STATUS_DXML_BUFFER_FULL;

    size_t space = buff->size - buff->pos;

    /* Assuming pos is still inside the limit, we need text_len to fit with a
     * null terminator. */
    if ((text_len + 1u) <= space)
    {
        uint8_t *pos = (uint8_t *)buff->p + buff->pos;

        memcpy((char *)pos, (const char *)text, text_len);

        buff->pos += text_len;

        status = UMS_STATUS_DXML_OK;
    }

    return status;
}

/** Appends a single character to the output.
 *
 * Always reserves space for a NULL terminator.
 *
 * @param[in,out] buff - input buffer
 * @param[in] ch - character to add
 *
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 */
static SYSTEM_STATUS appendSingleCharacter(struct dxml_buff *buff,
                                           uint8_t ch)
{
    SYSTEM_STATUS status = UMS_STATUS_DXML_BUFFER_FULL;

    size_t space = buff->size - buff->pos;

    /* We need to fit the single character with a null terminator. */
    if (space >= 2u)
    {
        uint8_t *pos = (uint8_t *)buff->p + buff->pos;

        *pos = ch;

        buff->pos++;

        status = UMS_STATUS_DXML_OK;
    }

    return status;
}


/** Add arbitrary length text to buffer with no escaping.
 *
 * @param buff[in,out] - input buffer
 * @param text[in] - text to add (null terminated)
 *
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 */
static SYSTEM_STATUS appendString(struct dxml_buff *buff,
                                  const uint8_t *text)
{
    SYSTEM_STATUS status = UMS_STATUS_DXML_BUFFER_FULL;

    size_t space = buff->size - buff->pos;

    if (space > 0u)
    {
        uint8_t *pos = (uint8_t *)buff->p + buff->pos;

        /* TODO : this could be better optimised, however the use of snprintf
         * should negate the need for a costly strlen and allows overflows to be
         * detected. */
        int need = snprintf((char *)pos, space, "%s", (const char *)text);

        if (need < 0)
        {
            status = UMS_STATUS_DXML_INTERNAL_ERROR;
            *pos = (uint8_t)'\0';
        }
        else if (((size_t)need + 1u) <= space)
        {
            buff->pos += (size_t)need;
            status = UMS_STATUS_DXML_OK;
        }
        else
        {
            *pos = (uint8_t)'\0';
        }
    }

    return status;
}

/** Starts a new element tag, e.g. "<element".
 *
 * @param buff[in,out] - input buffer
 * @param elem_name[in] - element name
 * @param elem_name_len[out] - element name length
 *
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 */
static SYSTEM_STATUS addElementOpenTag(struct dxml_buff *buff,
                                       const uint8_t *elem_name,
                                       size_t *elem_name_len)
{
    SYSTEM_STATUS status = UMS_STATUS_DXML_BUFFER_FULL;

    size_t space = buff->size - buff->pos;

    if (space > 0u)
    {
        uint8_t *pos = (uint8_t *)buff->p + buff->pos;
        int need = snprintf((char *)pos, space, "%s%s", TAG_OPEN, elem_name);

        if (need < 0)
        {
            status = UMS_STATUS_DXML_INTERNAL_ERROR;
            *pos = (uint8_t)'\0';
        }
        else if (((size_t)need + 1u) <= space)
        {
            buff->pos += (size_t)need;
            *elem_name_len = ((size_t)need - NUM_CHARS(TAG_OPEN));
            status = UMS_STATUS_DXML_OK;
        }
        else
        {
            *pos = (uint8_t)'\0';
        }
    }

    return status;
}

/** Closes an existing element tag, e.g. "</element>"
 *
 * @param buff[in,out] - input buffer
 * @param elem_name[in] - element name
 * @param elem_name_len[in] - element name length
 *
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 */
static SYSTEM_STATUS addElementCloseTag(struct dxml_buff *buff,
                                        const uint8_t *elem_name,
                                        size_t elem_name_len)
{
    SYSTEM_STATUS status = UMS_STATUS_DXML_BUFFER_FULL;

    size_t space = buff->size - buff->pos;

    if (space > 0u)
    {
        uint8_t *pos = (uint8_t *)buff->p + buff->pos;
        size_t need = NUM_CHARS(TAG_OPEN_TERM) + NUM_CHARS(TAG_CLOSE) + elem_name_len;

        if ((need + 1u) <= space)
        {
            memcpy(pos, TAG_OPEN_TERM, NUM_CHARS(TAG_OPEN_TERM));
            pos += NUM_CHARS(TAG_OPEN_TERM);

            memcpy(pos, elem_name, elem_name_len);
            pos += elem_name_len;

            memcpy(pos, TAG_CLOSE, NUM_CHARS(TAG_CLOSE));
            pos += NUM_CHARS(TAG_CLOSE);

            buff->pos += need;

            status = UMS_STATUS_DXML_OK;
        }
        else
        {
            *pos = (uint8_t)'\0';
        }
    }

    return status;
}

/** Appends a string with escaping of XML sensitive tags.
 *
 * @param buff[in,out] - input buffer
 * @param text[in] - text to add (null terminated)
 *
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 */
static SYSTEM_STATUS appendStringWithEscaping(struct dxml_buff *buff,
                                              const uint8_t *text )
{
    SYSTEM_STATUS status = UMS_STATUS_DXML_OK;

    if((buff == NULL) ||
       (text == NULL))
    {
        status = UMS_STATUS_DXML_PARAM_ERROR;
    }
    else
    {
        uint32_t i;

        for(i = 0u;
            (text[i] != (uint8_t)'\0') && SYSTEM_STATUS_IS_OK(status);
            i++ )
        {
            switch (text[i])
            {
                case '<':
                    status = appendStringKnownLen(buff, LT_ESC, NUM_CHARS(LT_ESC));
                    break;

                case '>':
                    status = appendStringKnownLen(buff, GT_ESC, NUM_CHARS(GT_ESC));
                    break;

                case '&':
                    status = appendStringKnownLen(buff, AMP_ESC, NUM_CHARS(AMP_ESC));
                    break;

                case '\'':
                    status = appendStringKnownLen(buff, APOS_ESC, NUM_CHARS(APOS_ESC));
                    break;

                case '\"':
                    status = appendStringKnownLen(buff, QUOT_ESC, NUM_CHARS(QUOT_ESC));
                    break;

                default:
                    status = appendSingleCharacter(buff, text[i]);
                    break;
            }
        }
    }

    return status;
}

/** Adds an attribute to an open element, e.g. attr="val".
 *
 * @param buff[in,out] - input buffer
 * @param attr_name[in] - attribute name
 * @param attr_val[in] - attribute value
 *
 * @retval #UMS_STATUS_DXML_OK
 * @retval #UMS_STATUS_DXML_BUFFER_FULL
 * @retval #UMS_STATUS_DXML_INTERNAL_ERROR
 */
static SYSTEM_STATUS addAttribute(struct dxml_buff *buff,
                                  const uint8_t *attr_name,
                                  const uint8_t *attr_val)
{
    SYSTEM_STATUS status = UMS_STATUS_DXML_BUFFER_FULL;

    status = appendSingleCharacter(buff, (uint8_t)' ');

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = appendString(buff, attr_name);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = appendStringKnownLen(buff,  ATT_OPEN, NUM_CHARS(ATT_OPEN));
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = appendStringWithEscaping(buff, attr_val);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = appendStringKnownLen(buff,  ATT_CLOSE, NUM_CHARS(ATT_CLOSE));
    }

    return status;
}


SYSTEM_STATUS UMS_DXML_create_doc(struct dxml_doc *xdoc,
                                  void *buff,
                                  size_t buff_size)
{
    SYSTEM_STATUS status = UMS_STATUS_DXML_PARAM_ERROR;

    if ((xdoc != NULL) && (buff != NULL) && (buff_size != 0u))
    {
        status = UMS_STATUS_DXML_OK;

        xdoc->buff.p =  buff;
        xdoc->buff.pos = 0u;
        xdoc->buff.size = buff_size;

        xdoc->num_el = 0u;
        xdoc->state = XST_START;

        memset(xdoc->el, 0, sizeof(xdoc->el));
    }

    return status;
}

SYSTEM_STATUS UMS_DXML_open_element(struct dxml_doc *xdoc,
                                    const uint8_t *el_name)
{
    SYSTEM_STATUS status = UMS_STATUS_DXML_OK;

    if ((xdoc == NULL) || (el_name == NULL))
    {
        status = UMS_STATUS_DXML_PARAM_ERROR;
    }
    else if ((xdoc->state == XST_CHILD_TN) ||
             (xdoc->state == XST_CLOSED))
    {
        status = UMS_STATUS_DXML_FORMAT_INCORRECT;
    }
    else if ((xdoc->num_el + 1u) > ARRAY_SIZE(xdoc->el))
    {
        status = UMS_STATUS_DXML_EL_DEPTH_EXCEED;
    }
    else
    {
        size_t el_name_len = 0u;

        if (xdoc->state == XST_EL_OPEN)
        {
            /* need to close the open brace on the last element */
            status = appendStringKnownLen(&(xdoc->buff), TAG_CLOSE, NUM_CHARS(TAG_CLOSE));
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            status = addElementOpenTag(&(xdoc->buff), el_name, &el_name_len);
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            /* Store pointer to element name within the current document. */
            xdoc->el[xdoc->num_el].el_name =
                    (((uint8_t *)xdoc->buff.p + xdoc->buff.pos) - el_name_len);
            xdoc->el[xdoc->num_el].el_name_len = el_name_len;
            xdoc->num_el++;

            xdoc->state = XST_EL_OPEN;
        }
    }

    return status;
}

SYSTEM_STATUS UMS_DXML_close_element(struct dxml_doc *xdoc)
{
    SYSTEM_STATUS status;

    if (xdoc == NULL)
    {
        status = UMS_STATUS_DXML_PARAM_ERROR;
    }
    else if ((xdoc->state == XST_START) ||
             (xdoc->state == XST_CLOSED) ||
             (xdoc->num_el == 0u) )
    {
        status = UMS_STATUS_DXML_FORMAT_INCORRECT;
    }
    else
    {
        if (xdoc->state == XST_EL_OPEN)
        {
            /* need to self-terminate last element */
            status = appendStringKnownLen(&(xdoc->buff),
                                          TAG_CLOSE_STERM,
                                          NUM_CHARS(TAG_CLOSE_STERM));
        }
        else
        {
            /* (xdoc->state == XST_CHILD_EL) ||
               (xdoc->state == XST_CHILD_TN) */
            status = addElementCloseTag(
                        &(xdoc->buff),
                        xdoc->el[xdoc->num_el - 1u].el_name,
                        xdoc->el[xdoc->num_el - 1u].el_name_len);
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            xdoc->num_el--;
            xdoc->el[xdoc->num_el].el_name = NULL;
            xdoc->el[xdoc->num_el].el_name_len = 0u;

            xdoc->state = XST_CHILD_EL;
        }
    }
    return status;
}

SYSTEM_STATUS UMS_DXML_add_attribute(struct dxml_doc *xdoc,
                                     const uint8_t *attr_name,
                                     const uint8_t *attr_val)
{
    SYSTEM_STATUS status;

    if ((xdoc == NULL) ||
        (attr_name == NULL) ||
        (attr_val == NULL))
    {
        status = UMS_STATUS_DXML_PARAM_ERROR;
    }
    else if (xdoc->state != XST_EL_OPEN)
    {
        status = UMS_STATUS_DXML_FORMAT_INCORRECT;
    }
    else
    {
        status = addAttribute(&(xdoc->buff), attr_name, attr_val);
    }

    return status;
}

SYSTEM_STATUS UMS_DXML_add_text_node(struct dxml_doc *xdoc,
                                     const uint8_t *text)
{
    SYSTEM_STATUS status = UMS_STATUS_DXML_OK;

    if ((xdoc == NULL) ||
        (text == NULL))
    {
        status = UMS_STATUS_DXML_PARAM_ERROR;
    }
    else if (xdoc->state != XST_EL_OPEN)
    {
        status = UMS_STATUS_DXML_FORMAT_INCORRECT;
    }
    else
    {
        /* need to close the open brace on the last element */
        status = appendStringKnownLen(&(xdoc->buff), TAG_CLOSE,
                                      NUM_CHARS(TAG_CLOSE));

        if (SYSTEM_STATUS_IS_OK(status))
        {
            status = appendStringWithEscaping(&(xdoc->buff), text);
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            xdoc->state = XST_CHILD_TN;
        }
    }

    return status;
}

SYSTEM_STATUS UMS_DXML_close_doc(struct dxml_doc *xdoc,
                                 size_t *len)
{
    SYSTEM_STATUS status;

    if ((xdoc == NULL) ||
        (len == NULL))
    {
        status = UMS_STATUS_DXML_PARAM_ERROR;
    }
    else if ((xdoc->num_el != 0u) ||
             (xdoc->state == XST_CLOSED))
    {
        status = UMS_STATUS_DXML_FORMAT_INCORRECT;
    }
    else
    {
        status = appendSingleCharacter(&(xdoc->buff), (uint8_t)'\0');

        if (SYSTEM_STATUS_IS_OK(status))
        {
            xdoc->state = XST_CLOSED;
            *len = xdoc->buff.pos - 1u;
        }
    }

    return status;
}

void *UMS_DXML_get_buffer(const struct dxml_doc *xdoc)
{
    return xdoc->buff.p;
}

