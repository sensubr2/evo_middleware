/*
 * Copyright (c) NDS Limited 2010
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

#ifndef MOCK_SYSUTIL_H
#define MOCK_SYSUTIL_H

/******************************************************************************/
/*************************** I N C L U D E S **********************************/
/******************************************************************************/
#include "systemutil_xml.h"
#include "ixml.h"


/******************************************************************************/
/********************* A P I   P R O T O T Y P E S ****************************/
/******************************************************************************/
/*
 * NOTE:
 * The prototypes and implementation of each of following functions is just a
 * placeholder for now. Once these functions have been finalized, we will have
 * to properly implement them at that point.
 */

/**
 * @brief This function converts the SYSTEMUTIL_XML_Document to IXML_Document.
 *
 * @param[in] sys_doc - is a pointer to SYSTEMUTIL_XML_Document which is to be
 * used to get equivallent pointer to IXML_Document.
 *
 * @param[out] xml_doc - is used to get pointer to IXML_Document.
 *
 * @return int - 0 indicates successful completion of operation.
 */
int MOCK_SYSUTIL_ToIXMLDoc(SYSTEMUTIL_XML_Document_t sys_doc,
                           IXML_Document             **xml_doc);

/**
 * This function converts the IXML_Document to SYSTEMUTIL_XML_Document.
 *
 * @param[in] ixml_doc - is a pointer to IXML_Document which is to be used to
 * get equivallent pointer to SYSTEMUTIL_XML_Document_t.
 *
 * @param[out] sysutil_doc - is used to get pointer to SYSTEMUTIL_XML_Document.
 *
 * @return int - 0 indicates successful completion of operation.
 */
int MOCK_SYSUTIL_IXMLToSysDoc(IXML_Document             *ixml_doc,
                              SYSTEMUTIL_XML_Document_t *sysutil_doc);

#endif /* MOCK_SYSUTIL_H */
