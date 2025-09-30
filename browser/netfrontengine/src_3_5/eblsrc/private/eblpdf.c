/*
	pdf.c
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/libwave.h>
#include <slim/libnf.h>

#include <slim/private/basis/coll.h>
#include <slim/private/libcore.h>

#include <slim/pdf/nppdf.h>

#include "ezprivate.h"

slim_int
AppPDFViewer_PDF_PostMessage(slim_opaque in_userdata, TPDFUtil *in_util, TPDFMessage *in_msg)
{
	return SLIM_E_OK;
}

void
AppPDFViewer_PDF_WakeUp(slim_opaque in_userdata)
{
/*	TApplicationManager *appmngr;

	appmngr = Application_ApplicationManager((TApplicationClass*)in_userdata);
	TApplicationManager_Wakeup(appmngr);*/
}

