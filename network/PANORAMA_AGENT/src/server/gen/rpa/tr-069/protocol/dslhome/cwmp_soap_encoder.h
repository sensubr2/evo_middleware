/****************************************************************************
 * Copyright  (C) 2000 - 2008 Jungo Ltd. All Rights Reserved.
 * 
 *  rg/pkg/dslhome/cwmp_soap_encoder.h * 
 * 
 * This file is Jungo's confidential and proprietary property. 
 * This file may not be copied, 
 * distributed or otherwise used in any way without 
 * the express prior approval of Jungo Ltd. 
 * For information contact info@jungo.com
 * 
 * 
 */

#ifndef _CWMP_SOAP_DECODER_H_
#define _CWMP_SOAP_DECODER_H_

#include <xml/rg_xml.h>
#include "cwmp_session.h"

/* Encapsulate the body inside SOAP envelope, add SOAP header and return a
 * string of the entire envelope. If envelope_id is not NULL - it will be
 * added as ID atrtribute to the header. The string should be freed by the
 * caller. */
char *cwmp_soap_encode_envelope(xml_t **xml_body, char *envelope_id, cwmp_soap_buffer *csb);

/* Generate a fault element. the returned value points to the internal
 * cwmp:Fault object, which is suitable for
 * cwmp_soap_encode_set_param_values_fault(). If err_str is NULL, then the
 * standard error string is used. */
xml_t **cwmp_soap_encode_fault(xml_t **xml_head, cwmp_error_code_t err,
	char *err_str);

/* Generate a fault sub-element which should be returned for
 * SetParameterValues method. xml_head should point to the internal cwmp:Fault
 * object of a previously created error element. If err_str is NULL, then the
 * standard error string is used. */
void cwmp_soap_encode_set_param_values_fault(xml_t **xml_head,
	char *param_name, cwmp_error_code_t err, char *err_str);

/* Add soap:arraytype attribute to envelope */
void cwmp_add_array_type_attr(xml_t **envelope, char *type_name);

/*********************/
/* prepared envelope */
/*********************/

/* Writes given formatted string into the given buffer
 * Returns 0 on success other value on error (buffer exhausted)
 */
int cwmp_soap_buffer_write(cwmp_soap_buffer *csb, const char* fmt, /* args */...);

/* Sunbstitutes first occurence of str1 with str2. If sizes do not match
 * it either: padds the result with whitespaces, or
 * truncates the given string
 */
void cwmp_soap_buffer_subst(cwmp_soap_buffer *csb, const char* str1, const char* str2);

/* Writes CWMP SOAP header into given buffer
 * Returns 0 on success other value on error (buffer exhausted)
 */
int cwmp_soap_buffer_header(cwmp_soap_buffer *csb, const char *envelope_id);

/* Writes CWMP SOAP footer into given buffer
 * Returns 0 on success other value on error (buffer exhausted)
 */
int cwmp_soap_buffer_footer(cwmp_soap_buffer *csb);

/* Writes CWMP SOAP node  into given buffer
 * Returns 0 on success other value on error (buffer exhausted)
 */
int cwmp_soap_buffer_encode_xml(cwmp_soap_buffer *csb, xml_t **xml);

void cwmp_soap_encoder_init(void);
void cwmp_soap_encoder_term(void);

#endif

