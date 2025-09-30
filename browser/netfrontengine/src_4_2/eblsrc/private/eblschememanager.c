/*
	eblschememanager.c
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include "ebl.h"

#ifdef EBL_USE_SCHEMEMANAGER

#include "eblprivate.h"
#include "eblschememanager.h"
#include <slim/libnf.h>

#define EBLSCHEMEM_IS_VALID_SCHEME(c) (slim_isalnum(c) || c == SLIM_C('+') ||  c == SLIM_C('-') || c == SLIM_C('.'))


static slim_bool 
EBLSchemeManager_isValidScheme(slim_char *in_scheme)
{
	slim_bool ret = slim_false;
	slim_int len = 0;
	slim_int index = 0;
	slim_char *scheme;

	if (slim_nil != in_scheme)
	{
		len = slim_strlen(in_scheme);
		scheme = in_scheme;

		while (index < len)
		{
			if (slim_isalpha(scheme[index]))
			{
				ret = slim_true;
				index++;
				continue;
			}

			if (!EBLSCHEMEM_IS_VALID_SCHEME(scheme[index]))
			{
				ret = slim_false;
				break;
			}

			ret = slim_true;
			index++;
		}
	}
	
	return ret;
}

slim_bool EBLSchemeManager_initialize(hEBLSchemeManager* self, hEBL ebl)
{
	sEBLSchemeManager* iself;
	sEBL* iBrowser;
	slim_bool ret = slim_false;

	iBrowser = slim_handle_lock(ebl);
	*self = slim_handle_alloc(sizeof(sEBLSchemeManager));
	if (*self)
	{
		iself = (sEBLSchemeManager*)slim_handle_lock(*self);
		EBLList_initialize(&iself->fSchemes, sizeof(sEBLSchemeEntry));
		slim_handle_unlock(*self);
		ret = slim_true;
	}
	slim_handle_unlock(ebl);
	return ret;
}

void EBLSchemeManager_finalize(hEBLSchemeManager self)
{
	sEBLSchemeEntry entry;
	slim_pix pix;
	sEBLSchemeManager* iself;
	iself = (sEBLSchemeManager*)slim_handle_lock(self);
	while (EBLList_isEmpty(&iself->fSchemes) == slim_false)
	{
		pix = EBLList_first(&iself->fSchemes);
		EBLList_getItem(&iself->fSchemes, pix, &entry);
		if (entry.fScheme)
		{
			TString_Delete(entry.fScheme);
		}
		EBLList_remove(&iself->fSchemes, pix);
	}

	EBLList_finalize(&iself->fSchemes);

	slim_handle_unlock(self);
	slim_handle_free(self);
}

slim_bool EBLSchemeManager_coreCommandHandler(TBrowserCommandHandler *in_self,
											  TBrowserCommand *in_cmd,
											  TBrowserReply *in_reply)
{
	hEBL ebl;
	sEBL*				iebl;
	slim_pix pix;
	sEBLSchemeEntry entry;
	sEBLSchemeManager* schememanager = slim_nil;
	EBL_onSchemeType	proc = slim_nil;
	void* arg = slim_nil;
	slim_bool ret = slim_false;

	ebl = (slim_handle)in_self->fUserData;
	iebl = (sEBL*)slim_handle_lock(ebl);
	if (iebl->fSchemeManager)
	{
		schememanager
		= (sEBLSchemeManager*)slim_handle_lock(iebl->fSchemeManager);
	}

	switch (in_cmd->fCommandID)
	{
		case SLIM_BRCOMMAND_QUERY_SETLOCATION:
			{
				pix = EBLList_first(&schememanager->fSchemes);
				while (pix)
				{
					EBLList_getItem(&schememanager->fSchemes, pix, &entry);
					if (entry.fScheme)
					{
						TURLString in_url;
						slim_char* url;
						slim_char* s;
						slim_int url_len;
						in_url = in_cmd->u.SetLocation.fContentRequest.fURL;

						s = TString_Lock(entry.fScheme);
						url = TURLString_Lock(in_url);
						url_len = TURLString_Length(in_url);
						ret = slim_ss_prefix_cs( url, url_len, s );
						TString_Unlock(entry.fScheme);

						if (ret)
						{
							proc = entry.schemeproc;
							arg = entry.schemeproc_arg;
							if (proc)
							{
								(*proc)(ebl,arg,url);
							}
						}
						TURLString_Unlock(in_url);

						if (ret)
						{
							in_reply->uSetLocation.fDoRequestContent
							= slim_false;
							break;
						}
					}
					pix = EBLList_next(&schememanager->fSchemes, pix);
				}
			}
			break;
	}
	if (iebl->fSchemeManager)
	{
		slim_handle_unlock(iebl->fSchemeManager);
	}
	slim_handle_unlock(ebl);
	return ret;
}

slim_bool EBL_addScheme(hEBL self, void* in_arg,
									 EBL_onSchemeType in_proc,
									 slim_char* in_scheme)
{
	sEBLSchemeEntry entry;
	sEBL* iBrowser;
	sEBLSchemeManager* schememanager;
	slim_pix pix;
	slim_bool exist = slim_false;
	slim_bool ret = slim_false;
		
	if (EBLSchemeManager_isValidScheme(in_scheme))
	{
		iBrowser = slim_handle_lock(self);
		schememanager = (sEBLSchemeManager*)slim_handle_lock(iBrowser->fSchemeManager);

		pix = EBLList_first(&schememanager->fSchemes);
		while (pix)
		{
			EBLList_getItem(&schememanager->fSchemes, pix, &entry);
			if (entry.fScheme)
			{
				slim_char* s;
				slim_int len;

				len = TString_Length(entry.fScheme);
				s = TString_Lock(entry.fScheme);
				exist = slim_ss_streq_cs(s, len, in_scheme);
				TString_Unlock(entry.fScheme);

				if (exist)
				{
					break;
				}
			}
			pix = EBLList_next(&schememanager->fSchemes, pix);
		}
		
		if(exist)
		{
			ret = slim_false;
		}
		else
		{
			entry.fScheme = String_NewCS(in_scheme);
			entry.schemeproc = in_proc;
			entry.schemeproc_arg = in_arg;
			EBLList_append(&schememanager->fSchemes,&entry);
			ret = slim_true;
		}
		
		slim_handle_unlock(iBrowser->fSchemeManager);
		slim_handle_unlock(self);
	}

	return ret;
}

slim_bool EBL_removeScheme(hEBL self, slim_char* in_scheme)
{
	sEBLSchemeEntry entry;
	sEBL* iBrowser;
	sEBLSchemeManager* schememanager;
	slim_pix pix;
	slim_bool ret;

	iBrowser = slim_handle_lock(self);
	schememanager
	= (sEBLSchemeManager*)slim_handle_lock(iBrowser->fSchemeManager);

	ret = slim_false;

	pix = EBLList_first(&schememanager->fSchemes);
	while (pix)
	{
		EBLList_getItem(&schememanager->fSchemes, pix, &entry);
		if (entry.fScheme)
		{
			slim_char* s;
			slim_int len;

			len = TString_Length(entry.fScheme);
			s = TString_Lock(entry.fScheme);
			ret = slim_ss_streq_cs(s, len, in_scheme);
			TString_Unlock(entry.fScheme);

			if (ret)
			{
				TString_Delete(entry.fScheme);
				EBLList_remove(&schememanager->fSchemes, pix);
				break;
			}
		}
		pix = EBLList_next(&schememanager->fSchemes, pix);
	}

	slim_handle_unlock(iBrowser->fSchemeManager);
	slim_handle_unlock(self);

	return ret;
}

slim_bool EBL_removeAllScheme(hEBL self)
{
	sEBLSchemeEntry entry;
	sEBL* iBrowser;
	sEBLSchemeManager* schememanager;
	slim_pix pix;
	slim_bool ret;
	
	ret = slim_true;
	
	iBrowser = slim_handle_lock(self);
	schememanager
	= (sEBLSchemeManager*)slim_handle_lock(iBrowser->fSchemeManager);

	pix = EBLList_first(&schememanager->fSchemes);
	while (pix)
	{
		EBLList_getItem(&schememanager->fSchemes, pix, &entry);

		if(entry.fScheme)
		{
			TString_Delete(entry.fScheme);
		}
		EBLList_remove(&schememanager->fSchemes, pix);
		
		pix = EBLList_first(&schememanager->fSchemes);
	}
	
	slim_handle_unlock(iBrowser->fSchemeManager);
	slim_handle_unlock(self);

	return ret;
}


slim_bool EBL_getSchemeNameByID(hEBL self, slim_int in_id, TString *out_scheme)
{
	sEBLSchemeEntry entry;
	sEBL* iBrowser;
	sEBLSchemeManager* schememanager;
	slim_int id;
	slim_pix pix;
	slim_bool ret;
	
	iBrowser = slim_handle_lock(self);
	schememanager = (sEBLSchemeManager*)slim_handle_lock(iBrowser->fSchemeManager);

	ret = slim_false;

	id = 0;
	if(out_scheme)
	{
		*out_scheme = slim_nil;
	}
		
	pix = EBLList_first(&schememanager->fSchemes);
	while (pix)
	{
		EBLList_getItem(&schememanager->fSchemes, pix, &entry);

		if(id == in_id && entry.fScheme)
		{
			*out_scheme = String_NewTS(entry.fScheme);
			ret = slim_true;
			break;
		}
		
		pix = EBLList_next(&schememanager->fSchemes, pix);

		id++;
	}

	return ret;
}
#endif
