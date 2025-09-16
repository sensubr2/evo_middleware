#ifndef XTVSER_CONFIG_PROJECT_DIRECTV

#ifndef __XLOC_PARSER_STUBS_C__
#define __XLOC_PARSER_STUBS_C__

#include "xloc_parser_stubs.h"

#ifdef SKIT_XLOC_PARSER  //for SKIT that doesn't have code of OCP
#include "xloc_parser_skit.c"
#elif FOXTEL_XLOC_PARSER //for FOXTEL that doesn't have code of OCP
#include "xloc_parser_foxtel.c"
#elif XTVSER_CONFIG_PROJECT_MOR
//JU@NDS for MOR: to call via XRPC
#else                    //for BSKYB that doesn't have code of OCP from XTV 1.0.5.3
#include "xloc_parser_bskyb.c"
#endif

//#if !defined (SKIT_XLOC_PARSER) && !defined(FOXTEL_XLOC_PARSER)
//JU@NDS from XTV 1.0.5.3 all projects need it
#if 0
void TREC_Configured (TREC *this ){}
int	o_strncpy(char *str_a, const char *str_b, size_t len){return 1;}

  void TREC_WaitUnrealized(TREC *this _in_out_){}
  void TREC_WaitRealize(TREC *this _in_out_){}
  void TREC_WaitSVL(TREC *this _in_out_){}
  void TREC_WaitSvlIndex(TREC *this _in_out_){}
  void TREC_WaitTune(TREC *this _in_out_){}
  void TREC_WaitService(TREC *this _in_out_){}
  void TREC_WaitEITPresent(TREC *this _in_out_){}
  void TREC_CheckEITPresent(TREC *this _in_out_){}
  void TREC_WaitRunStart(TREC *this _in_out_){}
  void TREC_WaitRunStop(TREC *this _in_out_){}
  void TREC_WaitRetryReady(TREC *this _in_out_){}
  void TREC_Abort(TREC *this _in_out_){}
  void TREC_BackToIdle (	_in_out_ TREC *this ){}

#endif

int		o_strcmp(const char *str_a, const char *str_b)
{
	return 0;
}

char *	o_strcpy(char *str_a, const char *str_b)
{
	return "";

}

#endif /* __XLOC_PARSER_STUBS_C__ */

#endif /* XTVSER_CONFIG_PROJECT_DIRECTV */
