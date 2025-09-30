/****************************************************************************
 * Copyright  (C) 2000 - 2008 Jungo Ltd. All Rights Reserved.
 *
 *  rg/pkg/dslhome/cwmp_soap_encoder.c *
 *
 * This file is Jungo's confidential and proprietary property.
 * This file may not be copied,
 * distributed or otherwise used in any way without
 * the express prior approval of Jungo Ltd.
 * For information contact info@jungo.com
 *
 *
 */

#include "cwmp_session.h"
#include "cwmp_soap_encoder.h"
#include "cwmp_soap_strings.h"
#include <util/str.h>
#include <stdarg.h>
#include <stdio.h>
#include "pan_common.h"
#include "pan_utils.h"

/* Standard error strings */
static num2str_t cwmp_errors_list[] = {
	{ CWMP_SRV_ERR_METHOD_NOT_SUPPORTED, "Method not supported" },
	{ CWMP_SRV_ERR_REQUEST_DENIED, "Request denied" },
	{ CWMP_SRV_ERR_INTERNAL_ERROR, "Internal error" },
	{ CWMP_SRV_ERR_INVALID_ARGS, "Invalid arguments" },
	{ CWMP_SRV_ERR_RESRC_EXCEEDED, "Resources exceeded" },
	{ CWMP_SRV_ERR_RETRY_REQ, "Retry request" },
	{ CWMP_ERR_METHOD_NOT_SUPPORTED, "Method not supported" },
	{ CWMP_ERR_REQUEST_DENIED, "Request denied" },
	{ CWMP_ERR_INTERNAL_ERROR, "Internal error" },
	{ CWMP_ERR_INVALID_ARGS, "Invalid arguments" },
	{ CWMP_ERR_RESRC_EXCEEDED, "Resources exceeded" },
	{ CWMP_ERR_INVALID_PARM_NAME, "Invalid parameter name" },
	{ CWMP_ERR_INVALID_PARM_TYPE, "Invalid parameter type" },
	{ CWMP_ERR_INVALID_PARM_VAL, "Invalid parameter value" },
	{ CWMP_ERR_NON_WRITE_PARM, "Attempt to set a non-writable parameter" },
	{ CWMP_ERR_REQUEST_REJECTED, "Notification request rejected" },
	{ CWMP_ERR_DOWNLOAD_FAIL, "Download failure" },
	{ CWMP_ERR_UPLOAD_FAIL, "Upload failure" },
	{ CWMP_ERR_AUTH_FAIL, "File transfer server authentication failure" },
	{ CWMP_UNSUPPORTED_PROTO, "Unsupported protocol for file transfer" },
};
static lookup_t cwmp_errors = {.table = cwmp_errors_list, .len = ARRAY_SIZE(cwmp_errors_list)};

static struct soap_snippet_tag{
    char* raw;
    char* header;
    char* footer;
} soap_snippet;

char *cwmp_soap_encode_envelope(xml_t **xml_body, char *envelope_id, cwmp_soap_buffer *csb)
{
	xml_t *envelope = xml_alloc(SOAP_NS(SOAP_ENVELOPE)), **header, **body;
	char *serialized_envelope;
	char* buf = NULL;
	size_t len = 0;

	if(NULL != csb)
	{
	    buf = &csb->buf[csb->len];
	    len = csb->capacity - csb->len;
	}

	xml_set_attrib(&envelope, "", SOAP_NS_NAME, SOAP_NS_VALUE);
	xml_set_attrib(&envelope, "", SOAP_ENCODING_NAME, SOAP_ENCODING_VALUE);
	xml_set_attrib(&envelope, "", CWMP_NS_NAME, CWMP_NS_VALUE);
	xml_set_attrib(&envelope, "", XML_XSI_NAME, XML_XSI_URL);
	xml_set_attrib(&envelope, "", XML_XSD_NAME, XML_XSD_URL);

	header = xml_set(&envelope, SOAP_NS(SOAP_HEADER));

	if (!str_isempty(envelope_id))
	{
	xml_t **id = xml_set(header, CWMP_NS(CWMP_ID));

	xml_set_attrib(id, "", SOAP_NS(SOAP_MUST_UNDERSTAND), "1");
	xml_set_str(id, "", envelope_id);
	}

	body = xml_set(&envelope, SOAP_NS(SOAP_BODY));


	xml_attach(body, *xml_body);

	xml_set_attrib(body, "", SOAP_ENCODING_STYLE_NAME, SOAP_ENCODING_VALUE);

	serialized_envelope = xml_serialize_with_decl(&envelope, XML_DECL, buf, len);

	xml_detach(body);
	xml_free(&envelope);
	
	return serialized_envelope;
}

xml_t **cwmp_soap_encode_fault(xml_t **xml_head, cwmp_error_code_t err,
	char *err_str)
{
	xml_t **detail;
	xml_free(xml_head);
	*xml_head = xml_alloc(SOAP_NS(SOAP_FAULT));
	xml_set_str(xml_head, SOAP_FAULT_CODE, "Client");
	xml_set_str(xml_head, SOAP_FAULT_STR, "CWMP fault");

	detail = xml_set(xml_set(xml_head, SOAP_DETAIL), CWMP_NS(CWMP_FAULT));
	xml_set_int(detail, CWMP_FAULT_CODE, err);
	xml_set_str(detail, CWMP_FAULT_STR,
	err_str ? err_str : PAN_LOOKUP_Get(cwmp_errors, err));

	return detail;
}

void cwmp_soap_encode_set_param_values_fault(xml_t **xml_head,
	char *param_name, cwmp_error_code_t err, char *err_str)
{
	xml_t **fault = xml_add(xml_head, CWMP_SET_PARAMETER_VALUE_FAULT);
	xml_set_str(fault, CWMP_PARAMETER_NAME, param_name);
	xml_set_int(fault, CWMP_FAULT_CODE, err);
	xml_set_str(fault, CWMP_FAULT_STR,
	err_str ? err_str : PAN_LOOKUP_Get(cwmp_errors, err));
}

void cwmp_add_array_type_attr(xml_t **param_list, char *type_name)
{
	char *array_type = NULL;
	int n;
	xml_t **p;

	for (n = 0, p = xml_get_son(param_list); p ; n++, p = xml_get_next(p));
	str_printf(&array_type, "%s[%d]", type_name, n);
	xml_set_attrib(param_list, "", SOAP_ARRAY_TYPE_NS, array_type);
	str_free(&array_type);
}

int cwmp_soap_buffer_write(cwmp_soap_buffer *csb, const char* fmt, /* args */...)
{
    va_list ap;
    int wc = 0;
    int maxWrite = (int)(csb->capacity-csb->len);
    int rv = 0;


    /* ignore if no string to write */
    if((NULL != fmt) && ('\0' != fmt[0]))
    { 
	va_start(ap, fmt);
	wc = vsnprintf(&csb->buf[csb->len], maxWrite, fmt, ap);

	if (0 > wc)
	{
	    rv = -1;
	}
	else 
	{
	    /* wc should include the null terminator if there's place */
	    csb->len += wc;
	    if('\0' != csb->buf[csb->len])
	    {
		rv = -1;
	    }
	}
    }

    return rv;
}

void cwmp_soap_buffer_subst(cwmp_soap_buffer *csb, const char* str1, const char* str2)
{
    char* wp = strstr(csb->buf, str1);
    size_t l1 = strlen(str1);
    size_t l2 = strlen(str2);
    size_t wc = l1 > l2 ? l2 : l1;
    int i;

    if(NULL != wp)
    {
	memcpy(wp, str2, wc);
	
	for(i = wc ; i < l1 ; ++i)
	{
	    wp[i] = ' ';
	}
    }
}

int cwmp_soap_buffer_header(cwmp_soap_buffer *csb, const char *envelope_id)
{
    return cwmp_soap_buffer_write(csb, soap_snippet.header, envelope_id);
}

int cwmp_soap_buffer_footer(cwmp_soap_buffer *csb)
{
    return cwmp_soap_buffer_write(csb, soap_snippet.footer);
}

int cwmp_soap_buffer_encode_xml(cwmp_soap_buffer *csb, xml_t **xml)
{
    int rv = -1;
    if(xml_serialize_with_decl(xml, NULL, &csb->buf[csb->len], csb->capacity - csb->len))
    {
	csb->len += strlen(&csb->buf[csb->len]);
	rv = 0;
    }
    return rv;
}

void cwmp_soap_encoder_init(void)
{
    char* dummy = "dummy";
    char* dummyNode = NULL;
    xml_t *d = xml_alloc(dummy);
    soap_snippet.raw = cwmp_soap_encode_envelope(&d, "%s", NULL);
    soap_snippet.header = soap_snippet.raw;    
    dummyNode = strstr(soap_snippet.raw, dummy);
    --dummyNode;
    *dummyNode = '\0';
    /* dummyNode is "<dummy/>" dummyNode points at the opening '<' moving it forward 
       by the length of "dummy" + 3 for '<', '/' and '>' */
    soap_snippet.footer = dummyNode + strlen(dummy) + 3;
    xml_free(&d);
}

void cwmp_soap_encoder_term(void)
{
    PANOS_VFree(soap_snippet.raw);
}
