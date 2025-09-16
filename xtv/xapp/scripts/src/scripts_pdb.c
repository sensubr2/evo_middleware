/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:
 
  ===========================================================================
   File name: CtlgTollFuncs.c    Author: rktorza  Date: 07/11/06

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "scripts_pdb.h"
#include "xapp_pdb.h"
#include "xtt_833.h"
#include "deviceman.h"



//#include "memprof.h"


//#define XERR_RET(expression) if ( (expression) ) goto __XDEBUG_EXIT_LABEL

#define ERROR_MESS_LENGTH 100

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef char PDB_NAME_STRING[MAX_TITLE_SIZE];

/*****************************************************************************\
  \Variables
\*****************************************************************************/
	
static	PDB_NAME_STRING				ChannelsNames[MAX_SEARCH_RESULT_PAGE_SIZE];
static	PDB_NAME_STRING				Titles[MAX_SEARCH_RESULT_PAGE_SIZE];
static	DEVICEMAN_CLIENT_HANDLE		PDBTest_ClientHandle;






/*****************************************************************************\
  \Private functions definitions
\*****************************************************************************/
PRVFUNC void SCRIPT_PrintCurrentPage(_in_  int		Handle);
PRVFUNC void SCRIPT_PrintSearchResultRecord(_in_ SEARCH_RESULT_RECORD *record);
PRVFUNC XSTATUS SCRIPT_GoThroughAllThePages(int handle/*, int * reason*/);
PRVFUNC XSTATUS SCRIPT_FromFirstToLast(	_in_	int					handle,
										_out_	STATUS_REASON_TYPE	*reason);
PRVFUNC XSTATUS SCRIPT_PDB_SrchByPrefix_Sanity(XBOOL pass_over);
PRVFUNC XSTATUS SCRIPT_PDB_All_Charact_Searches(XBOOL pass_over);
/*PRVFUNC XSTATUS GetRandPrefix( char * prefix);
PRVFUNC int DuplicateFiltersSettings(GENERAL_FILTER filt1, GENERAL_FILTER filt2);
PRVFUNC void PrintSetFilters(GENERAL_FILTER filt1, GENERAL_FILTER filt2);
PRVFUNC void ExpandEventsOfCurrentPage(_in_  int	Handle);
PRVFUNC void ExpandCurrentEvent(_in_ SEARCH_RESULT_RECORD *record);
PRVFUNC XSTATUS PdbTest_FromCurrentToLast(	_in_ char * prefix, 
											_in_	int					handle,
                                  			_out_ STATUS_REASON_TYPE	*reason);
PRVFUNC XSTATUS PdbTest_FromCurrentToFirst(	_in_ char * prefix, 
											_in_	int					handle,
                                  			_out_ STATUS_REASON_TYPE	*reason);
PRVFUNC void CheckJumpIsValidInPage(	_in_	char	* prefix, 
										_in_	int value,
										_in_	int		Handle);
PRVFUNC XSTATUS EditEachAEIFromMEI(		struct_param2 * params,
										_out_ STATUS_REASON_TYPE	*reason);
PRVFUNC void PrintAEIOfCurrentPage(_in_  int					Handle);

*/
/*****************************************************************************/
/* General definitions section */

/*static void PDBTest_NotifyFunc(void * clientData, XLONG eventData1, XLONG eventData2){
		/* Nothing for now */

/*}*/


XSTATUS Do_PDB_Script(_in_ int script_number, 
					  _out_ PDB_SCRIPTS_RESULT *results		)
{
	XSTATUS status = 0;
	switch (script_number)
	{
		case 220:
		{
			status = SCRIPT_PDB_SrchByPrefix_Sanity(XTRUE);
			results->status_pdb =  status;
			results->script_status =  status;
			strcpy(results->error_mess, "No error");
		}
		break;
		case 221:
		{
			status = SCRIPT_PDB_SrchByPrefix_Sanity(XTRUE);
			results->status_pdb =  status;
			results->script_status =  status;
			strcpy(results->error_mess, "No error");
		}
		break;
		case 222:
		{
			status = SCRIPT_PDB_All_Charact_Searches(XFALSE);
		}
		break;
		case 223:
		{
			status = SCRIPT_PDB_All_Charact_Searches(XFALSE);
			//status = SCRIPT_PDB_Special_Searches();
		}
		break;
		case 224:
		{
			status = SCRIPT_PDB_All_Charact_Searches(XFALSE);
			//status = SCRIPT_PDB_Search_WithAllFilter();
		}
		break;
		case 225:
		{
			status = SCRIPT_PDB_All_Charact_Searches(XFALSE);
			//status = SCRIPTS_PDB_SearchByPrefix_WithAllGenres();
		}
		break;
		case 226:
		{
			status = SCRIPT_PDB_All_Charact_Searches(XFALSE);
			//status = SCRIPTS_PDB_Jump_To_Each_Charactere();
		}
		break;
		case 227:
		{
			status = SCRIPT_PDB_All_Charact_Searches(XFALSE);
			//status = SCRIPTS_PDB_Check_Paralel_MEI_AEI_Line();
		}
		break;

	}
	return status;
}


/*===========================================================================
	DESCRIPTION:																 
	This function perform some sanity searches							 
===========================================================================*/
//221
PRVFUNC XSTATUS SCRIPT_PDB_SrchByPrefix_Sanity(XBOOL pass_over)
{

	SEARCH_FILTER		filters;
	int handle = 0;
	int reason = 0;
	XSTATUS status1 = 0;
	XSTATUS status2 = 0;
	int test_number = 1;
	unsigned long		start_time;
	unsigned long		end_time;
	int status = 0;
	int i = 0;
	
	char *prefix[] = { "s", "b", "sc", "rachel", "{", "sssssssssssssssssssss", "", "%s", "", NULL };
	
	filters.sub_genre_mask	= 0xFFFFFFFF;
	filters.genre_mask		= 0xFF;		
	filters.what_to_compare = GENERAL_FILTER_NONE;
	filters.general_filters = GENERAL_FILTER_NONE;


	o_printf("Test_number\tPrefix\tType_Search\tSearch time\tStat\tReas\tERROR\n");

	
	while (prefix[i] != NULL)
	{
	
		start_time = X_NDS_OS_Get_Time_In_Ticks();
		status1 = XAPP_PDB_SearchByPrefix_WoFilter(prefix[i], &handle, &reason);
		end_time = X_NDS_OS_Get_Time_In_Ticks();
		end_time -= start_time;

        o_printf("Test_no_%d\t%s\tByPrefix\t%d\t%d\t%d", 
				test_number, prefix[i], end_time, status1, reason);

		if( (status1 == XSTATUS_OK) && (reason == E_STATUS_REASON_TYPE_OK) )
			o_printf("\n");
		else if( (status1 == XSTATUS_ERROR) && (reason == E_STATUS_REASON_TYPE_DATA_NOT_FOUND) )
		{
			o_printf("\tNO_DATA\n");
			pass_over = XFALSE;
		}
		else
		{
			o_printf("\tERROR\n");
			pass_over = XFALSE;
		}
		
		//Check if error
		if( pass_over == XTRUE )
		{
			o_printf("\n");
			status1 = SCRIPT_GoThroughAllThePages(handle/*, &reason*/);
		}
		
		status2 = XAPP_PDB_EndSearch( handle );
		test_number++;
		i++;
	}
	return status; 
} 
/*===========================================================================*/




/*===========================================================================
	DESCRIPTION: This function performs a serach with all the single letters 
	or characters that are in the array prefix. Then it performs searches 
	with all the possible combinaison of prefixes with 2 letters from the 
	characteres that are into the array.
	PARAMETERS:
	pass_over: Only if pass_over->state is true, the function also go through 
	all the events
===========================================================================*/
//222
PRVFUNC XSTATUS SCRIPT_PDB_All_Charact_Searches(XBOOL pass_over)
{
	int handle = 0;
	int reason1 =0, reason2 = 0;
	XSTATUS status1 = 0;
	XSTATUS status2 = 0;
	int test_number = 1;
	unsigned long		start_time;
	unsigned long		end_time;
	int i = 0, j = 0;
	char prefix_tmp[5] = "";

	char *prefix[] = { "a", "b", "c", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m", "n", 
						"o", "p", "q", "r", "s", "t", "u", "v", "w", "x", "y", "z", "", 
						"!", "\"", "#", "$", "%", "&", "\'", "(", ")", "*", "+", "-", ",", ".", 
						"\\", "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", ":", ";", "<", ">", 
						"=", "?", "@", "[", "]", "^", "_", "`", "{", "|", "}", "~", "/", "the", 
						"A", "E", "L", "10a", NULL };

		
	o_printf("Test_no\tPrefix\tType\tTime(ms)\tStat\tReas\tERROR\n");

	while (prefix[i] != NULL)
	{
		//From current to last
		start_time = X_NDS_OS_Get_Time_In_Ticks();
		status1 = XAPP_PDB_SearchByPrefix_WoFilter(prefix[i], &handle, &reason1);
		end_time = X_NDS_OS_Get_Time_In_Ticks();
		end_time -= start_time;

		o_printf("Test_no%d\t%s\tBy_Prefix\t%d\t%d\t%d", 
			test_number, prefix[i], end_time, status1, reason1);

		//Check if error
		if( (status1 == XSTATUS_OK) && (reason1 == E_STATUS_REASON_TYPE_OK) )
			o_printf("\n");
		else if( (status1 == XSTATUS_ERROR) && (reason1 == E_STATUS_REASON_TYPE_DATA_NOT_FOUND) )
		{
			o_printf("\tNO_DATA\n");
			pass_over = XFALSE;
		}
		else
		{
			o_printf("\tERROR\n");
			pass_over = XFALSE;
		}
		
		//Check if error
		if( pass_over == XTRUE )
		{
			o_printf("\n");
			status1 = SCRIPT_GoThroughAllThePages(handle/*, &reason*/);
		}
		
		status2 = XAPP_PDB_EndSearch( handle );
		test_number++;
		i++;
	}
	i = 0;

	while (prefix[i] != NULL)
	{
		while (prefix[j] != NULL)
		{
			o_strcpy(prefix_tmp, prefix[i]);
			o_strcat(prefix_tmp, prefix[j]); 
			
			//From current to last
			start_time = X_NDS_OS_Get_Time_In_Ticks();
			status1 = XAPP_PDB_SearchByPrefix_WoFilter(prefix_tmp, &handle, &reason1);
			end_time = X_NDS_OS_Get_Time_In_Ticks();
			end_time -= start_time;

			o_printf("Test_no%d\t%s\tBy_Prefix\t%d\t%d\t%d", 
				test_number, prefix_tmp, end_time, status1, reason1);

			//Check if error
			//Check if error
			if( (status1 == XSTATUS_OK) && (reason1 == E_STATUS_REASON_TYPE_OK) )
				o_printf("\n");
			else if( (status1 == XSTATUS_ERROR) && (reason1 == E_STATUS_REASON_TYPE_DATA_NOT_FOUND) )
			{
				o_printf("\tNO_DATA\n");
				pass_over = XFALSE;
			}
			else
			{
				o_printf("\tERROR\n");
				pass_over = XFALSE;
			}
		
			//Check if error
			if( pass_over == XTRUE )
			{
				o_printf("\n");
				status1 = SCRIPT_GoThroughAllThePages(handle/*, &reason*/);
			}
		
			status2 = XAPP_PDB_EndSearch( handle );
			test_number++;
			j++;
		}
		j=0;
		i++;
	}
	return status1; 
} 
/*===========================================================================*/

/*===========================================================================
	DESCRIPTION:																 
	OTN1
===========================================================================*/
//223
/*XSTATUS SCRIPT_PDB_Special_Searches()
{
	SEARCH_FILTER		filters;
	int handle = 0;
	int reason_bypref = 0, reason_bytime = 0, reason = 0;
	XSTATUS status_bypref = 0, status_bytime = 0, status = 0;
	struct_param2 param2;
	struct_param1 param1;
	int test_number = 1;
	unsigned long		start_time_bypref, start_time_bytime;
	unsigned long		end_time_bypref, end_time_bytime;
	
	char *prefix[] = { "pr", "te", "th", "ho", "NE", "pre", "tel", "NEW", "LAT", "ITV", 
                        "BBC", "HOM", "LIT", "NB", "90", "RS", "WM", "NR", "SS", "TUB", "VET", 
                        "YUM", "EAG", "CEO", "IMP", NULL };

	int sub_genre_range[9][10]={{4, 0, 9, -1},								//genre = 2
								{8, 0, 9, 11, 11, 15, 15, 20, 22, -1 },		//genre = 3
								{8, 10, 10, 12, 14, 16, 19, 23, 26, -1 },	//genre = 3
								{16, 0, 12, 14, 31, -1},					//genre = 4
								{32, 2, 6, 9, 17, 21, 21, 23, 23, -1},		//genre = 5
								{32, 0, 1, 7, 8, 18, 20, 22, 22, -1},		//genre = 5
								{64, 0, 2, 4, 19, -1},						//genre = 6
								{128, 0, 21, -1},							//genre = 7
								{255, 0, 31, -1}};							


	filters.sub_genre_mask	= 0;
	filters.genre_mask		= 0;	
	filters.what_to_compare = GENERAL_FILTER_NONE;
	filters.general_filters = GENERAL_FILTER_NONE;

	param2.handle = param1.handle = &handle;
	param2.search_type = SEARCH_TYPE_BY_PREFIX;

	o_printf("Test_no\tPrefix\tGenre\tSubgenre\tBy_Pref_Time(ms)\tSearch_Stat\tERROR\n");

	int i = 0;
	while (prefix[i] != NULL)
	{
		int perform_by_time =1;
		int j = 0;
		while (j<9)
		{
			int k = 1;
			filters.genre_mask		= sub_genre_range[j][0];
			filters.sub_genre_mask	= 0;
			int genre = sub_genre_range[j][0];

			if( genre == 8 || genre == 32)
			{
				while ( sub_genre_range[j][k] != -1)
				{
					int index;
					for ( index = sub_genre_range[j][k]; index <= sub_genre_range[j][k+1]; index++ )
					{
						unsigned long tmp;
						tmp = 1<<(index);
						filters.sub_genre_mask |= tmp ;
					}
					k+=2;
				}
			}
			else
				filters.sub_genre_mask = 0xFFFFFFFF;


			//By prefix
			start_time_bypref = X_NDS_OS_Get_Time_In_Ticks();
			status_bypref = PDMServ_SearchByPrefix_WithFilter(	prefix[i], filters, param2.handle, &reason_bypref);
			end_time_bypref = X_NDS_OS_Get_Time_In_Ticks();
			end_time_bypref -= start_time_bypref;

			o_printf("Test_no%d\t%s\t0x%X\t0x%X\t%d\t%d-%d", 
			test_number++, prefix[i], filters.genre_mask, filters.sub_genre_mask, end_time_bypref, status_bypref, reason_bypref);

			//Check if error
			if( (status_bypref == XSTATUS_OK) && (reason_bypref == E_STATUS_REASON_TYPE_OK) )
				o_printf("\n");
			else if( (status_bypref == XSTATUS_ERROR) && (reason_bypref == E_STATUS_REASON_TYPE_DATA_NOT_FOUND) )
				o_printf("\tNO_DATA\n");
			else
				o_printf("\tERROR\n");

			//status = PdbTest_GoThroughAllThePages(	&param2, &reason);
			status = PdbTest_EndSearch(&param1 , &reason);
				
			j++;
		}
		i++;
		perform_by_time = 1;
	}
	return status; 
} 
/*===========================================================================*/



/*===========================================================================
	DESCRIPTION:																 
	This function perform a search without all the different filters.							 
===========================================================================*/
//224
/*XSTATUS SCRIPT_PDB_Search_WithAllFilter()
{
	SEARCH_FILTER		filters;
	int handle = 0;
	int reason_bypref = 0, reason_bytime = 0, reason = 0;
	XSTATUS status_bypref = 0, status_bytime = 0, status = 0;
	struct_param2 param2;
	struct_param1 param1;
	int test_number = 1;
	unsigned long		start_time_bypref, start_time_bytime;
	unsigned long		end_time_bypref, end_time_bytime;

	filters.sub_genre_mask	= 0xFFFFFFFF;
	filters.genre_mask		= 0xFF;	

	param2.handle = param1.handle = &handle;

	param2.search_type = SEARCH_TYPE_BY_PREFIX;

	o_printf("Test_no\tPPV\tADULT\tNEW_SHOW\tEVENT_FLAG\tBy_Pref_Time(ms)\tSearch_Stat\tBy_Time_Time(ms)\tSearch_Stat\tERROR\n");

	
	for ( filters.what_to_compare = 0x0; filters.what_to_compare <= 0xF; filters.what_to_compare++)
	{
		for ( filters.general_filters = 0x0; filters.general_filters <= 0xF; filters.general_filters++)
		{
			if (!DuplicateFiltersSettings(filters.what_to_compare, filters.general_filters))
			{
				//By prefix
				start_time_bypref = X_NDS_OS_Get_Time_In_Ticks();
				status_bypref = PDMServ_SearchByPrefix_WithFilter("", filters, param2.handle, &reason_bypref);
				end_time_bypref = X_NDS_OS_Get_Time_In_Ticks();
				end_time_bypref -= start_time_bypref;
				//status = PdbTest_GoThroughAllThePages(	&param2, &reason);
				status = PdbTest_EndSearch(&param1 , &reason);

				//By Time
				start_time_bytime = X_NDS_OS_Get_Time_In_Ticks();
				status = PDMServ_BeginSearchByTime(filters, 3600, XFALSE, 9, param2.handle, &reason);
				end_time_bytime = X_NDS_OS_Get_Time_In_Ticks();
				end_time_bytime -= start_time_bytime;
				//status = PdbTest_GoThroughAllThePages(	&param2, &reason );
				status = PdbTest_EndSearch( &param1 , &reason );


				o_printf("Test_no%d\t", test_number++);
				PrintSetFilters(filters.what_to_compare, filters.general_filters);
                o_printf("%d\t%d-%d\t", end_time_bypref, status_bypref, reason_bypref);
				o_printf("%d\t%d-%d\t", end_time_bytime, status_bytime, reason_bytime);

					//Check if error
				if( ((status_bypref == XSTATUS_OK) && (reason_bypref == E_STATUS_REASON_TYPE_OK)) ||
					((status_bytime == XSTATUS_OK) && (reason_bytime == E_STATUS_REASON_TYPE_OK)) )
					o_printf("\n");
				else if( (status_bypref == XSTATUS_ERROR) && (reason_bypref == E_STATUS_REASON_TYPE_DATA_NOT_FOUND) ||
						 (status_bytime == XSTATUS_ERROR) && (reason_bytime == E_STATUS_REASON_TYPE_DATA_NOT_FOUND)	)
					o_printf("\tNO_DATA\n");
				else
					o_printf("\tERROR\n");
			}
		}
	}
	return status; 
} 
/*===========================================================================*/


/*===========================================================================
	DESCRIPTION:																 
225	OTN1
===========================================================================*/
/*XSTATUS SCRIPTS_PDB_SearchByPrefix_WithAllGenres(	struct_param1 * param,
												_out_ STATUS_REASON_TYPE	*reason)
{
	SEARCH_FILTER		filters;
	int handle = 0;
	int reason_bypref = 0, reason_bytime = 0, reason = 0;
	XSTATUS status_bypref = 0, status_bytime = 0, status = 0;
	struct_param2 param2;
	struct_param1 param1;
	int test_number = 1;
	unsigned long		start_time_bypref, start_time_bytime;
	unsigned long		end_time_bypref, end_time_bytime;
	int k, i=0, j=0;
		
	char *prefix[] = { "a", "b", "c", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m", "n", 
						"o", "p", "q", "r", "s", "t", "u", "v", "w", "x", "y", "z", "", 
						"pr", "te", "th", "ho", "NE", "pre", "tel", "NEW", "LAT", "ITV", 
                        "BBC", "HOM", "LIT", "NB", "90", "RS", "WM", "NR", "SS", "TUB", "VET", 
                        "YUM", "EAG", "CEO", "IMP", NULL };

	int sub_genre_range[9][10]={{4, 0, 9, -1},								//genre = 2
								{8, 0, 9, 11, 11, 15, 15, 20, 22, -1 },		//genre = 3
								{8, 10, 10, 12, 14, 16, 19, 23, 26, -1 },	//genre = 3
								{16, 0, 12, 14, 31, -1},					//genre = 4
								{32, 2, 6, 9, 17, 21, 21, 23, 23, -1},		//genre = 5
								{32, 0, 1, 7, 8, 18, 20, 22, 22, -1},		//genre = 5
								{64, 0, 2, 4, 19, -1},						//genre = 6
								{128, 0, 21, -1},							//genre = 7
								{255, 0, 31, -1}};							


	filters.sub_genre_mask	= 0;
	filters.genre_mask		= 0;	
	filters.what_to_compare = GENERAL_FILTER_NONE;
	filters.general_filters = GENERAL_FILTER_NONE;

	param2.handle = param1.handle = &handle;
	param2.search_type = SEARCH_TYPE_BY_PREFIX;

	//o_printf("Test_no\tPrefix\tGenre\tSubgenre\tBy_Pref_Time(ms)\tSearch_Stat\tBy_Time_Time(ms)\tSearch_Stat\n");

	o_printf("Test_no\tType\tPrefix\Time\tGenre\tSubgenre\tTime(ms)\tStatus\n");

//I- ERROR CASES

	//Wrong filters when Search By prefix
	start_time_bypref = X_NDS_OS_Get_Time_In_Ticks();
	status_bypref = PDMServ_SearchByPrefix_WithFilter(	"", filters, param2.handle, &reason_bypref);
	end_time_bypref = X_NDS_OS_Get_Time_In_Ticks();
	end_time_bypref -= start_time_bypref;

	//status = PdbTest_GoThroughAllThePages(	&param2, &reason );
	status = PdbTest_EndSearch(&param1 , &reason);
	
	//Wrong filters when Search By time
	start_time_bytime = X_NDS_OS_Get_Time_In_Ticks();
	status_bytime = PDMServ_BeginSearchByTime(filters, 3600, XFALSE, 9, param2.handle, &reason_bytime);
	end_time_bytime = X_NDS_OS_Get_Time_In_Ticks();
	end_time_bytime -= start_time_bytime;

	//status = PdbTest_GoThroughAllThePages(	&param2, &reason );
	status = PdbTest_EndSearch( &param1 , &reason );
	
	o_printf("Test_no%d\tBy_Prefix\tEmpty\tERROR_TEST\tFilters=0\t%d\t%d-%d\n", 
	test_number++, end_time_bypref, status_bypref, reason_bypref);

	o_printf("Test_no%d\tBy_Time\t3600\tERROR_TEST\tFilters=0\t%d\t%d-%d\n", 
	test_number++, end_time_bytime, status_bytime, reason_bytime);

//II- BY TIME
	
	while (j<9)
	{
		int k = 1;
		filters.genre_mask		= sub_genre_range[j][0];
		filters.sub_genre_mask	= 0;

		while ( sub_genre_range[j][k] != -1)
		{
			int index;
			for ( index = sub_genre_range[j][k]; index <= sub_genre_range[j][k+1]; index++ )
			{
				unsigned long tmp;
				tmp = 1<<(index);
				filters.sub_genre_mask |= tmp ;
			}
			k+=2;
		}
		
		for ( k=1; k<4; k++)
		{
			unsigned long depth = k*3600;
			start_time_bytime = X_NDS_OS_Get_Time_In_Ticks();
			status_bytime = PDMServ_BeginSearchByTime(filters, depth, XFALSE, 6, param2.handle, &reason_bytime);
			end_time_bytime = X_NDS_OS_Get_Time_In_Ticks();
			end_time_bytime -= start_time_bytime;

			o_printf("Test_no%d\tBy_Time\t%d\t0x%X\t0x%X\t%d\t%d-%d\n", 
			test_number++, depth, filters.genre_mask, filters.sub_genre_mask, 
			end_time_bytime, status_bytime, reason_bytime);

			//status = PdbTest_GoThroughAllThePages(	&param2, &reason );
			status = PdbTest_EndSearch( &param1 , &reason );
		}
		j++;
	}

	
//III- BY PREFIX

	while (prefix[i] != NULL)
	{
		j = 0;
		while (j<9)
		{
			int k = 1;
			filters.genre_mask		= sub_genre_range[j][0];
			filters.sub_genre_mask	= 0;

			while ( sub_genre_range[j][k] != -1)
			{
				int index;
				for ( index = sub_genre_range[j][k]; index <= sub_genre_range[j][k+1]; index++ )
				{
					unsigned long tmp;
					tmp = 1<<(index);
					filters.sub_genre_mask |= tmp ;
				}
				k+=2;
			}

			//By prefix
			//Wo adult
			filters.what_to_compare = GENERAL_FILTER_NONE;
			filters.general_filters = GENERAL_FILTER_NONE;
			start_time_bypref = X_NDS_OS_Get_Time_In_Ticks();
			status_bypref = PDMServ_SearchByPrefix_WithFilter(	prefix[i], filters, param2.handle, &reason_bypref);
			end_time_bypref = X_NDS_OS_Get_Time_In_Ticks();
			end_time_bypref -= start_time_bypref;

			//status = PdbTest_GoThroughAllThePages(	&param2, &reason);
			status = PdbTest_EndSearch(&param1 , &reason);
			
			o_printf("Test_no%d\tBy_Prefix\t%s\t0x%X\t0x%X\t%d\t%d-%d\n", 
				test_number++, prefix[i], filters.genre_mask, filters.sub_genre_mask, end_time_bypref, status, reason);

			//with adult
			filters.what_to_compare = 0x2;
			filters.general_filters = 0x2;
			start_time_bypref = X_NDS_OS_Get_Time_In_Ticks();
			status_bypref = PDMServ_SearchByPrefix_WithFilter(	prefix[i], filters, param2.handle, &reason_bypref);
			end_time_bypref = X_NDS_OS_Get_Time_In_Ticks();
			end_time_bypref -= start_time_bypref;

			//status = PdbTest_GoThroughAllThePages(	&param2, &reason);
			status = PdbTest_EndSearch(&param1 , &reason);

			
			o_printf("Test_no%d\tBy_Pref(With_Adult)\t%s\t0x%X\t0x%X\t%d\t%d-%d\n", 
				test_number++, prefix[i], filters.genre_mask, filters.sub_genre_mask, end_time_bypref, status, reason);

			j++;
		}
		i++;
	}
	return status; 
} 
/*===========================================================================*/



/*===========================================================================
	DESCRIPTION:																 
	OTN1
	\\226
===========================================================================*/
/*XSTATUS SCRIPTS_PDB_Jump_To_Each_Charactere()
{
	int handle = 0;
	int reason1 =0, reason2 = 0;
	XSTATUS status1 = 0;
	XSTATUS status2 = 0;
	struct_param1 param1;
	int test_number = 1;
	unsigned long		start_time;
	unsigned long		end_time;
	int i = 0, j=0;
	char prefix_tmp[5] = "";

	char *prefix[] = { "a", "b", "c", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m", "n", 
						"o", "p", "q", "r", "s", "t", "u", "v", "w", "x", "y", "z", "", 
						"!", "\"", "#", "$", "%", "&", "\'", "(", ")", "*", "+", "-", ",", ".", 
						"\\", "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", ":", ";", "<", ">", 
						"=", "?", "@", "[", "]", "^", "_", "`", "{", "|", "}", "~", "/", "the", 
						"A", "E", "L", "10a", NULL };

	param1.handle = &handle;
		
	o_printf("Test_no\tPrefix\tType\tTime(ms)\tStat\tReas\n");

	while (prefix[i] != NULL)
	{
			//From current to last
			start_time = X_NDS_OS_Get_Time_In_Ticks();
			status1 = PDMTool_JumpToPrefix_WoFilter(	prefix[i], 11, XTRUE, &handle, &reason1);
			end_time = X_NDS_OS_Get_Time_In_Ticks();
			end_time -= start_time;

			o_printf("%d\t%s\tJump_To(forward)\t%d\t%d\t%d\n", 
				test_number, prefix[i], end_time, status1, reason1);

			if ( pass_over->state > 0 )
			{
				status1 = PdbTest_FromCurrentToLast(prefix[i], handle, &reason1);
				status2 = PdbTest_EndSearch(&param1 , &reason2);
				o_printf("Test_no_%db\t-\t-\t-\t-\t-\t%d-%d\t%d-%d\n", 
				test_number++, status1, reason1, status2, reason2);
			}
			else
			{
				status2 = PdbTest_EndSearch(&param1 , &reason1);
				test_number++;
			}

			//From current to first
			start_time = X_NDS_OS_Get_Time_In_Ticks();
			status1 = PDMTool_JumpToPrefix_WoFilter(	prefix[i], 11, XTRUE, &handle, &reason1);
			end_time = X_NDS_OS_Get_Time_In_Ticks();
			end_time -= start_time;

			o_printf("%d\t%s\tJump_To(backward)\t%d\t%d\t%d\n", 
				test_number, prefix[i], end_time, status1, reason1);

			if ( pass_over->state > 0 )
			{
				status1 = PdbTest_FromCurrentToFirst(prefix[i],	handle, &reason1);
				status2 = PdbTest_EndSearch(&param1 , &reason2);
				o_printf("Test_no_%db\t-\t-\t-\t-\t-\t%d-%d\t%d-%d\n", 
				test_number++, status1, reason1, status2, reason2);
			}
			else
			{
				status2 = PdbTest_EndSearch(&param1 , &reason1);
				test_number++;
			}
		i++;
	}
	i = 0;

	while (prefix[i] != NULL)
	{
		while (prefix[j] != NULL)
		{
			o_strcpy(prefix_tmp, prefix[i]);
			o_strcat(prefix_tmp, prefix[j]); 
			
			//From current to last
			start_time = X_NDS_OS_Get_Time_In_Ticks();
			status1 = PDMTool_JumpToPrefix_WoFilter(	prefix_tmp, 11, XTRUE, &handle, &reason1);
			end_time = X_NDS_OS_Get_Time_In_Ticks();
			end_time -= start_time;

			o_printf("%d\t%s\tJump_To(forward)\t%d\t%d\t%d\n", 
				test_number, prefix_tmp, end_time, status1, reason1);

			if ( pass_over->state > 0 )
			{
				status1 = PdbTest_FromCurrentToLast(prefix[i], handle, &reason1);
				status2 = PdbTest_EndSearch(&param1 , &reason2);
				o_printf("Test_no_%db\t-\t-\t-\t-\t-\t%d-%d\t%d-%d\n", 
				test_number++, status1, reason1, status2, reason2);
			}
			else
			{
				status2 = PdbTest_EndSearch(&param1 , &reason1);
				test_number++;
			}

			//From current to first
			start_time = X_NDS_OS_Get_Time_In_Ticks();
			status1 = PDMTool_JumpToPrefix_WoFilter(	prefix_tmp, 11, XTRUE, &handle, &reason1);
			end_time = X_NDS_OS_Get_Time_In_Ticks();
			end_time -= start_time;

			o_printf("%d\t%s\tJump_To(backward)\t%d\t%d\t%d\n", 
				test_number, prefix_tmp, end_time, status1, reason1);

			if ( pass_over->state > 0 )
			{
				status1 = PdbTest_FromCurrentToFirst(prefix_tmp,	handle, &reason1);
				status2 = PdbTest_EndSearch(&param1 , &reason2);
				o_printf("Test_no_%db\t-\t-\t-\t-\t-\t%d-%d\t%d-%d\n", 
				test_number++, status1, reason1, status2, reason2);
			}
			else
			{
				status2 = PdbTest_EndSearch(&param1 , &reason1);
				test_number++;
			}
			j++;
		}
		j=0;
		i++;
	}

	
	return status1; 
} 
/*===========================================================================*/



/*===========================================================================
	DESCRIPTION:																 
	This function check that to each event from MEI there is AEI row					 
===========================================================================*/
//227
/*XSTATUS SCRIPTS_PDB_Check_Paralel_MEI_AEI_Line()
{

	SEARCH_FILTER		filters;
	int handle = 0;
	int reason = 0;
	XSTATUS status1 = 0;
	XSTATUS status2 = 0;
	struct_param2 param2;
	struct_param1 param1;
	int test_number = 1;
	unsigned long		start_time;
	unsigned long		end_time;
	int status = 0;
	
	
	filters.sub_genre_mask	= 0xFFFFFFFF;
	filters.genre_mask		= 0xFF;		
	filters.what_to_compare = GENERAL_FILTER_NONE;
	filters.general_filters = GENERAL_FILTER_NONE;

	param2.handle = param1.handle = &handle;
	param2.search_type = SEARCH_TYPE_BY_PREFIX;

	
	start_time = X_NDS_OS_Get_Time_In_Ticks();
	status1 = PDMServ_SearchByPrefix_WoFilter("", param2.handle, &reason);
	end_time = X_NDS_OS_Get_Time_In_Ticks();
	end_time -= start_time;

   	status1 = EditEachAEIFromMEI(&param2, &reason);
	status2 = PdbTest_EndSearch(&param1 , &reason);

	return status; 
} 
/*===========================================================================*/



/*===========================================================================*/
/*DESCRIPTION:																 */
/*This function perform a search without any filter, according to the	 */
/*prefix and the page size get												 */
/*===========================================================================*/
/*STATUS ExpandEventWoFilter(	_in_	char				* title,
								_in_	unsigned short		channel_group_id,
								_out_	int					* handle,
								_out_ STATUS_REASON_TYPE	*reason)
{
	SEARCH_FILTER		filters;
	unsigned long		start_time;
	unsigned long		end_time;
	
	filters.sub_genre_mask	= 0xFFFFFFFF;
	filters.genre_mask		= 0xFF;	
	filters.what_to_compare = GENERAL_FILTER_NONE;
	filters.general_filters = GENERAL_FILTER_NONE;

	start_time = X_NDS_OS_Get_Time_In_Ticks();
	XSTATUS status = X_OK;
	/*status = PDMServ_BeginSearchByTitle(	title,
													channel_group_id,
													filters,
													10,
                                                    handle,
													reason);*/
	/*end_time = X_NDS_OS_Get_Time_In_Ticks();
	end_time -= start_time;
	o_printf("ExpandEventWoFilter - status: %d, reason: %d\n", status, *reason);
	o_printf("Search time with title %s was %d \n", title, end_time);
	return status; 
} 
/*===========================================================================*/


/*===========================================================================
DESCRIPTION:																
This function perform a search without any filter, according to the 
page size get and with a random prefix										
===========================================================================*/
/*XSTATUS PdbTest_SearchByRandPrefix_WoFilter(struct_param3 * params,
										_out_ STATUS_REASON_TYPE	*reason)
{
	XSTATUS status;
	char * prefix = "";
	GetRandPrefix(prefix);
	int handle = 0;
	int reason = 0;
	
	status =  PDMServ_SearchByPrefix_WoFilter(prefix, &handle, &reason);

	return status; 
} 
/*===========================================================================*/


/*===========================================================================*/
/*DESCRIPTION:																 */
/*This function go through all the pages.				
*/
/*===========================================================================*/
PRVFUNC XSTATUS SCRIPT_GoThroughAllThePages(int handle/*, int * reason*/)
{
	int reason = 0;
	XSTATUS				status;
	SEARCH_RESULT_PAGE	epg_page;
	int i;
	
	for (i=0; i < MAX_SEARCH_RESULT_PAGE_SIZE; i++)
	{
		epg_page.data[i].channel_name = (char*)ChannelsNames[i];
		epg_page.data[i].title		  = (char*)Titles[i];
	}
	
	status = XAPP_PDB_GetCurrentPage(handle, &epg_page, &reason);
	
	if(epg_page.size == 0)
	{
		o_printf("------------------------------------- NO RESULT -----------------------------------\n");
		return status;
	}
	
	if ( (status != X_OK) || (reason!= E_STATUS_REASON_TYPE_OK) )
	{
		o_printf("EX2 - PdbTest_GoThroughAllThePages - status: %d, reason: %d\n", status, reason);
		return status;
	}

	status = SCRIPT_FromFirstToLast(handle, &reason);
	if ( (status != X_OK) || (reason!= E_STATUS_REASON_TYPE_OK) )
	{
		o_printf("EX5 - PdbTest_GoThroughAllThePages - status: %d, reason: %d\n",
			status, reason);
		return status;
	}

	/*param2.handle = params->handle ; 
	param2.epg_page = &epg_page ; 
	status = PdbTest_FromLastToFirst(&param2, reason);
	if ( (status != X_OK) || (*reason!= E_STATUS_REASON_TYPE_OK) )
	{
		o_printf("EX6 - PdbTest_GoThroughAllThePages - status: %d, reason: %d\n", status, reason);
		return status;
	}
*/
	return status; 
} 
/*===========================================================================*/


/*===========================================================================*/
/*DESCRIPTION:																 */
/*This function go through all the pages.				
*/
/*===========================================================================*/
/*PRVFUNC XSTATUS EditEachAEIFromMEI(		struct_param2 * params,
										_out_ STATUS_REASON_TYPE	*reason)
{
	XSTATUS				status;
	SEARCH_RESULT_PAGE	epg_page;
	struct_param4		param1;
	struct_param4		param2;
	PAGE_POSITION		position;


	int i;
	
	for (i=0; i < MAX_SEARCH_RESULT_PAGE_SIZE; i++)
	{
		epg_page.data[i].channel_name = (char*)ChannelsNames[i];
		epg_page.data[i].title		  = (char*)Titles[i];
	}
	
	status = PDMServ_GetCurrentPage(*(params->handle), &epg_page, reason);
	if(epg_page.size == 0)
	{
		o_printf("------------------------------------- NO RESULT -----------------------------------\n");
		return status;
	}
	
	param1.handle = params->handle ; 
	param1.epg_page = &epg_page ; 
	
	status = PDMServ_PrefixFirstPage(*(params->handle), reason);

	o_printf("Test_number\tPrefix\tType_Search\tSearch time\tStat\tReas\tERROR\n");

	
	PrintAEIOfCurrentPage(*(params->handle));

	status = PDMServ_PrefixGetPosition( *(params->handle), &position, reason);
	if (position == E_PAGE_POSITION_SINGLE_PAGE)
		return status;

	while(position != E_PAGE_POSITION_LAST_PAGE)
	{
		status = PDMServ_PrefixNextPage( *(params->handle), reason);
		if ( (status != X_OK) || (*reason!= E_STATUS_REASON_TYPE_OK) )
		{
			o_printf("EX3 - PdbTest_FromFirstToLast - status: %d, reason: %d\n", status, reason);
			return status;
		}
		
		PrintAEIOfCurrentPage(*(params->handle));	

		status = PDMServ_PrefixGetPosition( *(params->handle), &position, reason);
	}

	return status; 
} 
/*===========================================================================*/




/*===========================================================================
	DESCRIPTION:																 
	This function go from the current page to the last page.
	This function is in use especially from the JumpToLetter function
===========================================================================*/
/*PRVFUNC XSTATUS PdbTest_FromCurrentToLast(	_in_ char * prefix, 
											_in_	int					handle,
                                  			_out_ STATUS_REASON_TYPE	*reason)
{
	XSTATUS				status;
	SEARCH_RESULT_PAGE	epg_page;
	PAGE_POSITION		position;

	int i;
	
	for (i=0; i < MAX_SEARCH_RESULT_PAGE_SIZE; i++)
	{
		epg_page.data[i].channel_name = (char*)ChannelsNames[i];
		epg_page.data[i].title		  = (char*)Titles[i];
	}
	
	status = PDMServ_GetCurrentPage( handle, &epg_page, reason);
	if(epg_page.size == 0)
		return status;
	
	PrintCurrentPage(handle);
	CheckJumpIsValidInPage(prefix, -1, handle);
		
	status = PDMServ_PrefixGetPosition( handle, &position, reason);
	if (position == E_PAGE_POSITION_SINGLE_PAGE)
		return status;

	while(position != E_PAGE_POSITION_LAST_PAGE)
	{
		status = PDMServ_PrefixNextPage( handle, reason);
		PrintCurrentPage(handle);
		CheckJumpIsValidInPage(prefix, -1, handle);
		status = PDMServ_PrefixGetPosition( handle, &position, reason);
    }
	return status; 
} 
/*===========================================================================*/

/*===========================================================================
	DESCRIPTION:																 
	This function go from the previous page to the first page.
	This function is in use especially from the JumpToLetter function
===========================================================================*/
/*PRVFUNC XSTATUS PdbTest_FromCurrentToFirst(	_in_ char * prefix, 
											_in_	int					handle,
                                  			_out_ STATUS_REASON_TYPE	*reason)
{
	XSTATUS				status;
	SEARCH_RESULT_PAGE	epg_page;
	PAGE_POSITION		position;

	int i;
	
	for (i=0; i < MAX_SEARCH_RESULT_PAGE_SIZE; i++)
	{
		epg_page.data[i].channel_name = (char*)ChannelsNames[i];
		epg_page.data[i].title		  = (char*)Titles[i];
	}
	
	status = PDMServ_GetCurrentPage( handle, &epg_page, reason);
	if(epg_page.size == 0)
		return status;
	
	status = PDMServ_PrefixGetPosition( handle, &position, reason);
	if (position == E_PAGE_POSITION_SINGLE_PAGE)
		return status;

	while(position != E_PAGE_POSITION_FIRST_PAGE)
	{
		status = PDMServ_PrefixPreviousPage( handle, reason);
		PrintCurrentPage(handle);
		CheckJumpIsValidInPage(prefix, 1, handle);
		status = PDMServ_PrefixGetPosition( handle, &position, reason);
	}
	return status; 
} 
/*===========================================================================*/




/*===========================================================================*/
/*DESCRIPTION:																 */
/*This function go through all the pages and expand all the collapsed events.				
*/
/*===========================================================================*/
/*XSTATUS PdbTest_ExpandAllPages(		struct_param2 * params,
									_out_ STATUS_REASON_TYPE	*reason)
{
	XSTATUS				status;
	SEARCH_RESULT_PAGE	epg_page;
	int i;
	PAGE_POSITION		position;
	
	for (i=0; i < MAX_SEARCH_RESULT_PAGE_SIZE; i++)
	{
		epg_page.data[i].channel_name = (char*)ChannelsNames[i];
		epg_page.data[i].title		  = (char*)Titles[i];
	}
/*error to check*/
	/*status = PDMServ_GetCurrentPage(*(params->handle), &epg_page, reason);
	if(epg_page.size == 0)
	{
		o_printf("------------------------------------- NO RESULT -----------------------------------\n");
		return status;
	}
	
	do
	{
		ExpandEventsOfCurrentPage( *(params->handle) );
		
		status = PDMServ_PrefixNextPage( *(params->handle), reason);
		if ( (status != X_OK) || (*reason!= E_STATUS_REASON_TYPE_OK) )
		{
			o_printf("ExpandAllPages - status: %d, reason: %d\n", status, *reason);
			return status;
		}
		
		status = PDMServ_PrefixGetPosition( *(params->handle), &position, reason);
	}
	while( (position != E_PAGE_POSITION_LAST_PAGE) ||  (position != E_PAGE_POSITION_SINGLE_PAGE));
	
	return status; 
} 
/*===========================================================================*/


/*===========================================================================*/
/*DESCRIPTION:																 */
/*This function go through all the pages from the first page to the last page.												 */
/*===========================================================================*/
PRVFUNC XSTATUS SCRIPT_FromFirstToLast(	_in_	int					handle,
										_out_	STATUS_REASON_TYPE	*reason)
{
	XSTATUS				status;
	PAGE_POSITION		position;
	

	status = XAPP_PDB_PrefixFirstPage(handle, reason);
	if ( (status != X_OK) || (*reason!= E_STATUS_REASON_TYPE_OK) )
	{
		o_printf("EX1 - PdbTest_FromFirstToLast - status: %d, reason: %d\n",
					status, reason);
		return status;
	}

	SCRIPT_PrintCurrentPage(handle);

	status = XAPP_PDB_PrefixGetPosition( handle, &position, reason);
	if (position == E_PAGE_POSITION_SINGLE_PAGE)
		return status;

	while(position != E_PAGE_POSITION_LAST_PAGE)
	{
		status = XAPP_PDB_PrefixNextPage( handle, reason);
		if ( (status != X_OK) || (*reason!= E_STATUS_REASON_TYPE_OK) )
		{
			o_printf("EX3 - SCRIPT_FromFirstToLast - status: %d, reason: %d\n",
					status, reason);
			return status;
		}
		
		SCRIPT_PrintCurrentPage( handle );	

		status = XAPP_PDB_PrefixGetPosition( handle, &position, reason);
	}
	return status; 
} 
/*===========================================================================*/



/*===========================================================================*/
/*DESCRIPTION:																 */
/*This function go through all the pages from the Last page to the First page.												 */
/*===========================================================================*/
/*XSTATUS PdbTest_FromLastToFirst(	struct_param4 *params,
									_out_ STATUS_REASON_TYPE	*reason)
{
	XSTATUS				status;
	PAGE_POSITION		position;

	status = PDMServ_PrefixLastPage(*(params->handle), reason);
	if ( (status != X_OK) || (*reason!= E_STATUS_REASON_TYPE_OK) )
	{
		o_printf("EX1 - SCRIPT_FromFirstToLast - status: %d, reason: %d\n", status, reason);
		return status;
	}

	status = PDMServ_GetCurrentPage(	*(params->handle), params->epg_page, reason); 
	if ( (status != X_OK) || (params->epg_page->size == 0) || (*reason!= E_STATUS_REASON_TYPE_OK) )
	{
		o_printf("EX2 - PdbTest_FromFirstToLast - status: %d, reason: %d\n", status, reason);
		return status;
	}

	status = PDMServ_PrefixGetPosition( *(params->handle), &position, reason);
	if (position == E_PAGE_POSITION_SINGLE_PAGE)
		return status;

	while(position != E_PAGE_POSITION_FIRST_PAGE)
	{
		status = PDMServ_PrefixPreviousPage( *(params->handle), reason);
		if ( (status != X_OK) || (*reason!= E_STATUS_REASON_TYPE_OK) )
		{
			o_printf("EX3 - SCRIPT_FromFirstToLast - status: %d, reason: %d\n", status, reason);
			return status;
		}
		
		status = PDMServ_GetCurrentPage(	*(params->handle), params->epg_page, reason); 
		if ( (status != X_OK) || (params->epg_page->size == 0) || (*reason!= E_STATUS_REASON_TYPE_OK) )
		{
			o_printf("EX4 - SCRIPT_FromFirstToLast - status: %d, reason: %d\n", status, reason);
			return status;
		}
		status = PDMServ_PrefixGetPosition( *(params->handle), &position, reason);
	}
	return status; 
} 
/*===========================================================================*/



/*===========================================================================*/
/*DESCRIPTION:																 */
/*This function goes to the first page and tries to request the previous page*/
/*===========================================================================*/
/*XSTATUS PdbTest_FromFirstToPrevious(	struct_param1 *params,
											_out_ STATUS_REASON_TYPE	*reason)
{
	XSTATUS				status;
	SEARCH_RESULT_PAGE	epg_page;
	PAGE_POSITION		position;

	int i;
	
	for (i=0; i < MAX_SEARCH_RESULT_PAGE_SIZE; i++)
	{
		epg_page.data[i].channel_name = (char*)ChannelsNames[i];
		epg_page.data[i].title		  = (char*)Titles[i];
	}

	status = PDMServ_PrefixFirstPage(*(params->handle), reason);
	if ( (status != X_OK) || (*reason!= E_STATUS_REASON_TYPE_OK) )
	{
		o_printf("EX1 - PdbTest_FromFirstToPrevious - status: %d, reason: %d\n", status, reason);
		return status;
	}

	status = PDMServ_GetCurrentPage(	*(params->handle), 
										&epg_page,
										reason); 
	if ( (status != X_OK) || (epg_page.size == 0) || (*reason!= E_STATUS_REASON_TYPE_OK) )
	{
		o_printf("EX2 - PdbTest_FromFirstToPrevious - status: %d, reason: %d\n", status, reason);
		return status;
	}

	status = PDMServ_PrefixPreviousPage( *(params->handle), reason );
	if ( (status != X_OK) || (*reason!= E_STATUS_REASON_TYPE_OK) )
	{
		o_printf("EX3 - PdbTest_FromFirstToPrevious - status: %d, reason: %d\n", status, reason);
		return status;
	}
	
	status = PDMServ_GetCurrentPage( *(params->handle), &epg_page, reason); 
	if ( (status != X_OK) || (epg_page.size == 0) || (*reason!= E_STATUS_REASON_TYPE_OK) )
	{
		o_printf("EX4 - PdbTest_FromFirstToPrevious - status: %d, reason: %d\n", status, reason);
		return status;
	}
		
	return status; 
} 
/*===========================================================================*/

/*===========================================================================*/
/*DESCRIPTION:																 */
/*This function goes to the first page and tries to request the previous page*/
/*===========================================================================*/
/*XSTATUS PdbTest_FromLastToNext(struct_param1 *params,
									_out_ STATUS_REASON_TYPE	*reason)
{
	XSTATUS				status;
	SEARCH_RESULT_PAGE	epg_page;
	PAGE_POSITION		position;

	int i;
	
	for (i=0; i < MAX_SEARCH_RESULT_PAGE_SIZE; i++)
	{
		epg_page.data[i].channel_name = (char*)ChannelsNames[i];
		epg_page.data[i].title		  = (char*)Titles[i];
	}

	status = PDMServ_PrefixLastPage(*(params->handle), reason);
	if ( (status != X_OK) || (*reason!= E_STATUS_REASON_TYPE_OK) )
	{
		o_printf("EX1 - PdbTest_FromLastToNext - status: %d, reason: %d\n", status, reason);
		return status;
	}

	status = PDMServ_GetCurrentPage(	*(params->handle), &epg_page, reason); 
	if ( (status != X_OK) || (epg_page.size == 0) || (*reason!= E_STATUS_REASON_TYPE_OK) )
	{
		o_printf("EX2 - PdbTest_FromLastToNext - status: %d, reason: %d\n", status, reason);
		return status;
	}

	status = PDMServ_PrefixNextPage( *(params->handle), reason );
	if ( (status != X_OK) || (*reason!= E_STATUS_REASON_TYPE_OK) )
	{
		o_printf("EX3 - PdbTest_FromLastToNext - status: %d, reason: %d\n", status, reason);
		return status;
	}
	
	status = PDMServ_GetCurrentPage( *(params->handle), &epg_page, reason); 
	if ( (status != X_OK) || (epg_page.size == 0) || (*reason!= E_STATUS_REASON_TYPE_OK) )
	{
		o_printf("EX4 - PdbTest_FromLastToNext - status: %d, reason: %d\n", status, reason);
		return status;
	}
		
	return status; 
} 
/*===========================================================================*/


/*===========================================================================*/
/*DESCRIPTION:																 */
/*This function go through all the pages.				
*/
/*===========================================================================*/
/*PRVFUNC IsJumpValid(	_in_	int					*handle,
						_out_	STATUS_REASON_TYPE	*reason)
{
	XSTATUS				status;
	SEARCH_RESULT_PAGE	epg_page;
	struct_param4		param1;
	struct_param4		param2;

	int i;
	
	for (i=0; i < MAX_SEARCH_RESULT_PAGE_SIZE; i++)
	{
		epg_page.data[i].channel_name = (char*)ChannelsNames[i];
		epg_page.data[i].title		  = (char*)Titles[i];
	}
	
	//status = PDMServ_GetCurrentPage(*(params->handle), &epg_page, reason);
	if(epg_page.size == 0)
	{
		o_printf("------------------------------------- NO RESULT -----------------------------------\n");
		return status;
	}
	
	if ( (status != X_OK) || (*reason!= E_STATUS_REASON_TYPE_OK) )
	{
		o_printf("EX2 - PdbTest_GoThroughAllThePages - status: %d, reason: %d\n", status, reason);
		return status;
	}
	//if(params->search_type == SEARCH_TYPE_BY_PREFIX)
	//{
	//	status = PDMServ_PrefixLastPage(*(params->handle), reason);
		if ( (status != X_OK) || (*reason!= E_STATUS_REASON_TYPE_OK) )
		{
			o_printf("EX3 - PdbTest_GoThroughAllThePages - status: %d, reason: %d\n", status, reason);
			return status;
		}

		//status = PDMServ_GetCurrentPage(*(params->handle), &epg_page, reason); 
		if ( (status != X_OK) || (epg_page.size == 0) || (*reason!= E_STATUS_REASON_TYPE_OK) )
		{
			o_printf("EX4 - PdbTest_GoThroughAllThePages - status: %d, reason: %d\n", status, reason);
			return status;
		}
	//}

	//param1.handle = params->handle ; 
	param1.epg_page = &epg_page ; 
	status = SCRIPT_FromFirstToLast(&param1, reason);
	if ( (status != X_OK) || (*reason!= E_STATUS_REASON_TYPE_OK) )
	{
		o_printf("EX5 - PdbTest_GoThroughAllThePages - status: %d, reason: %d\n", status, reason);
		return status;
	}

	//param2.handle = params->handle ; 
	param2.epg_page = &epg_page ; 
	status = PdbTest_FromLastToFirst(&param2, reason);
	if ( (status != X_OK) || (*reason!= E_STATUS_REASON_TYPE_OK) )
	{
		o_printf("EX6 - PdbTest_GoThroughAllThePages - status: %d, reason: %d\n", status, reason);
		return status;
	}

	return status; 
} 
/*===========================================================================*/


/*XSTATUS DiskRegister(struct_param5 *params,
									_out_ STATUS_REASON_TYPE	*reason)
{
	XSTATUS status;

	status = DEVICEMAN_RegisterClient( (XCHAR *)"PDB_TEST",
				F_DEVICEMAN_CLIENT_NOTIFY_DEVICE(E_DEVICEMAN_DEVICE_DISK1),
				PDBTest_NotifyFunc, NULL, &PDBTest_ClientHandle);

	if(status != X_OK)			
		return status;

	status = DEVICEMAN_SetClientPowerSave( PDBTest_ClientHandle, E_DEVICEMAN_DEVICE_DISK1, params->state );
	//true: i don't need the disk and then power_need with false

	return status;
	
	
}

XSTATUS IsPowerNeeded(struct_param5 *params, _out_ STATUS_REASON_TYPE	*reason)
{
	XSTATUS status;

	status = DEVICEMAN_SetClientPowerNeed( PDBTest_ClientHandle,
												   E_DEVICEMAN_DEVICE_DISK1,
												   params->state);
	return status;
	
}

/*===========================================================================
	DESCRIPTION:																 
	This function perform some sanity searches							 
===========================================================================*/
/*XSTATUS PrintMemoryDetails(		struct_param5 * pass_over,
								_out_ STATUS_REASON_TYPE	*reason)
{
	MP_trackPrint();
	return 1;
} */
/*===========================================================================*/
/*===========================================================================
	DESCRIPTION:																 
	This function perform some sanity searches							 
===========================================================================*/
/*XSTATUS PrintMemoryDetails(		struct_param5 * pass_over,
								_out_ STATUS_REASON_TYPE	*reason)
{
	//MP_trackPrint(passOver->state);fdfgdf
	return 1;
} 
/*===========================================================================*/



/*===========================================================================*/
/*PRVFUNC XSTATUS GetRandPrefix( char * prefix)
{
	int start_time = X_NDS_OS_Get_Time_In_Ticks();
	char rnd = (char)(rand(start_time)%89 + 33) ; //wonder how random is this.. range 33-122, '!' to 'z'
	prefix[0] = rnd;
	prefix[1] = 0;
	return 0;
}
/*===========================================================================*/

/*===========================================================================*/



/** @brief Print one search result record
    @param[in] Record 
    @return None
*/
PRVFUNC void SCRIPT_PrintSearchResultRecord(_in_ SEARCH_RESULT_RECORD *record)
{
	o_printf("\tEvent Identifier: [%d, %d, %d, %s]\n",	
										record->event.event_id,
										record->event.start_date,
										record->event.service_key,
										record->title);
}
/*===========================================================================*/

/*===========================================================================*/
/** @brief Print one search result record
    @param[in] Record 
    @return None
*/
/*PRVFUNC void PrintAuxilaryData(_in_ SEARCH_RESULT_RECORD *record)
/*---------------------------------------------------------------------------*/
/*{
	PDM_EVENT_IDENTIFIER	event_ref;
	AUXILIARY_INFO			info;
	STATUS_REASON_TYPE		reason;
	XSTATUS					status;
	char synop[MAX_SYNOPSIS_SIZE] = "shalom";
    char mark_mess[MAX_MARKETING_MSG_SIZE] = "bye bye";  

	info.synopsis = synop;
	info.special_msg = mark_mess;

	event_ref.service_key = record->event.service_key;
	event_ref.event_id = record->event.event_id;
	event_ref.start_date = record->event.start_date;

	status = PDMTool_GetAllAuxliaryDataFromDB(	event_ref, &info, &reason);
	
	if ( status == X_OK )
        o_printf("\tSKEVT A of [%d, %d, %d, %s]: [%s, %s, %d] \n" ,	
		record->event.event_id, record->event.start_date, record->event.service_key, record->title,
		info.synopsis, info.special_msg, info.series_id );
	else
		o_printf("\tSKEVT A of [%d, %d, %d, %s]: ERROR status: %d \n" ,	
		record->event.event_id, record->event.start_date, record->event.service_key, record->title,	status );


}


/*===========================================================================*/
/*PRVFUNC void CheckAuxiliaryData(_in_  PDM_EVENT_IDENTIFIER	event_ref,
								   _in_ AUXILIARY_INFO			info,
								   _out_ STATUS_REASON_TYPE		*reason)
{
	SEARCH_RESULT_PAGE	epg_page;
	STATUS_REASON_TYPE	reason;
	XSTATUS				status;
	int					i;
	struct_param5 param_false = {XFALSE}; 

	for (i=0; i < MAX_SEARCH_RESULT_PAGE_SIZE; i++)
	{
		epg_page.data[i].channel_name = (char*)ChannelsNames[i];
		epg_page.data[i].title		  = (char*)Titles[i];
	}
		
	status = PDM_GetCurrentPage(Handle, &epg_page, &reason);

	for (i=0; i<epg_page.size; i++)
	{
		PrintSearchResultRecord(&epg_page.data[i]);
		//PrintAuxilaryData(&epg_page.data[i]);
	}

//	PrintAuxilaryDataTemp(param_false, &reason);


}
*/


/*XSTATUS PrintAuxilaryDataTemp(struct_param5 *params,
									_out_ STATUS_REASON_TYPE	*reason)
/*---------------------------------------------------------------------------*/
/*{
	PDM_EVENT_IDENTIFIER	event_ref;
	AUXILIARY_INFO			info;
	STATUS_REASON_TYPE		reason;
	XSTATUS					status;
	char synop[MAX_SYNOPSIS_SIZE] = "shalom";
    char mark_mess[MAX_MARKETING_MSG_SIZE] = "bye bye";  

	info.synopsis = synop;
	info.special_msg = mark_mess;

	event_ref.service_key = 241;
	event_ref.event_id = 299;
	event_ref.start_date = 54213;

	PDMTool_GetAllAuxliaryDataFromDB(	event_ref, &info, &reason);
	
	o_printf("\tSKEVT A of [%d, %d, %d]: [%s, %s, %d] \n" ,	
		event_ref.event_id, event_ref.start_date, event_ref.service_key, 
		info.synopsis, info.special_msg, info.series_id );

	o_memset(info.synopsis, 0, MAX_SYNOPSIS_SIZE);
	o_memset(info.special_msg, 0, MAX_MARKETING_MSG_SIZE);
	info.series_id = 0;


	/*event_ref.service_key = 241;
	event_ref.event_id = 301;
	event_ref.start_date = 54213;*/

	/*PDMTool_GetSeriesIDFromDB(	event_ref, &info, &reason);
	
	o_printf("\tSeries id - SKEVT A of [%d, %d, %d]: [%s, %s, %d] \n" ,	
		event_ref.event_id, event_ref.start_date, event_ref.service_key, 
		info.synopsis, info.special_msg, info.series_id );
	
	o_memset(info.synopsis, 0, MAX_SYNOPSIS_SIZE);
	o_memset(info.special_msg, 0, MAX_MARKETING_MSG_SIZE);
	info.series_id = 0;


		/*event_ref.service_key = 241;
	event_ref.event_id = 301;
	event_ref.start_date = 54213;*/

	/*PDMTool_GetMarketingMsgFromDB(	event_ref, &info, &reason);
	
	o_printf("\t Market msg - SKEVT A of [%d, %d, %d]: [%s, %s, %d] \n" ,	
		event_ref.event_id, event_ref.start_date, event_ref.service_key, 
		info.synopsis, info.special_msg, info.series_id );

	o_memset(info.synopsis, 0, MAX_SYNOPSIS_SIZE);
	o_memset(info.special_msg, 0, MAX_MARKETING_MSG_SIZE);
	info.series_id = 0;


	/*event_ref.service_key = 241;
	event_ref.event_id = 301;
	event_ref.start_date = 54213;*/

	/*PDMTool_GetSynopsisFromDB(	event_ref, &info, &reason);
	
	o_printf("\t synopsis - SKEVT A of [%d, %d, %d]: [%s, %s, %d] \n" ,	
		event_ref.event_id, event_ref.start_date, event_ref.service_key, 
		info.synopsis, info.special_msg, info.series_id );

	return 0;

}
/*===========================================================================*/


/*===========================================================================*/
PRVFUNC void SCRIPT_PrintCurrentPage(_in_  int		Handle)
{
	SEARCH_RESULT_PAGE	epg_page;
	STATUS_REASON_TYPE	reason;
	int					i;
	
	for (i=0; i < MAX_SEARCH_RESULT_PAGE_SIZE; i++)
	{
		epg_page.data[i].channel_name = (char*)ChannelsNames[i];
		epg_page.data[i].title		  = (char*)Titles[i];
	}
		
	PDM_GetCurrentPage(Handle, &epg_page, &reason);

	for (i=0; i<epg_page.size; i++)
	{
		SCRIPT_PrintSearchResultRecord(&epg_page.data[i]);
		//PrintAuxilaryData(&epg_page.data[i]);
	}

//	PrintAuxilaryDataTemp(param_false, &reason);
}
/*===========================================================================*/



/*===========================================================================*/
/*PRVFUNC void PrintAEIOfCurrentPage(_in_  int					Handle)
{
	SEARCH_RESULT_PAGE	epg_page;
	STATUS_REASON_TYPE	reason;
	int					i;
	struct_param5 param_false = {XFALSE}; 

	for (i=0; i < MAX_SEARCH_RESULT_PAGE_SIZE; i++)
	{
		epg_page.data[i].channel_name = (char*)ChannelsNames[i];
		epg_page.data[i].title		  = (char*)Titles[i];
	}
		
	PDM_GetCurrentPage(Handle, &epg_page, &reason);

	for (i=0; i<epg_page.size; i++)
	{
		PrintAuxilaryData(&epg_page.data[i]);
	}
}
/*===========================================================================*/

/*===========================================================================*/
/*PRVFUNC void CheckJumpIsValidInPage(	_in_	char	* prefix, 
										_in_	int value,
										_in_	int		Handle)
{
	SEARCH_RESULT_PAGE	epg_page;
	STATUS_REASON_TYPE	reason;
	int					i;
	struct_param5 param_false = {XFALSE}; 
	char title[10] = "";

	for (i=0; i < MAX_SEARCH_RESULT_PAGE_SIZE; i++)
	{
		epg_page.data[i].channel_name = (char*)ChannelsNames[i];
		epg_page.data[i].title		  = (char*)Titles[i];
	}
		
	PDM_GetCurrentPage(Handle, &epg_page, &reason);

	for (i=0; i<epg_page.size; i++)
	{
		int res = o_strcmp( prefix , epg_page.data[i].title);
		if(  (res == 0) ||  (res == value) );
		else
			o_printf("ERROR\t JUMP_TO_LETTER\t%s\t%s\t%d\n", prefix, epg_page.data[i].title, value); 
	}

	return XSTATUS_OK;
}
/*===========================================================================*/

/** @brief Print one search result record
    @param[in] Record 
    @return None
*/
/*PRVFUNC void ExpandCurrentEvent(_in_ SEARCH_RESULT_RECORD *record)
/*---------------------------------------------------------------------------*/
/*{
	int Handle = 0;
	int Reason = 0;
	struct_param2 param2;
	struct_param1 param1;

	param2.handle = param1.handle = &Handle;
	param2.search_type = SEARCH_TYPE_BY_PREFIX;

	if( record->is_group == 1)
	{
		ExpandEventWoFilter(	record->title, 
								record->channel_group_id, 
								param2.handle, 
								&Reason);
		

		PdbTest_GoThroughAllThePages(	&param2, &Reason);
		PdbTest_EndSearch(&param1 , &Reason);
	}
}
/*===========================================================================*/




/*===========================================================================
	DESCRIPTION:															
	This function expands all the collapsed events that are in a specific page
===========================================================================*/
/*PRVFUNC void ExpandEventsOfCurrentPage(_in_  int	Handle)
{
	SEARCH_RESULT_PAGE	epg_page;
	STATUS_REASON_TYPE	reason;
	XSTATUS				status;
	int					i;
	struct_param5 param_false = {XFALSE}; 

	for (i=0; i < MAX_SEARCH_RESULT_PAGE_SIZE; i++)
	{
		epg_page.data[i].channel_name = (char*)ChannelsNames[i];
		epg_page.data[i].title		  = (char*)Titles[i];
	}
		
	status = PDM_GetCurrentPage(Handle, &epg_page, &reason);

	for (i=0; i<epg_page.size; i++)
	{
		ExpandCurrentEvent(&epg_page.data[i]);
	}
}
/*===========================================================================*/




/*===========================================================================*/
/*PRVFUNC int DuplicateFiltersSettings(GENERAL_FILTER filt1, GENERAL_FILTER filt2)
{
	if	( 
			( GENERAL_FILTER_IS_PPV(filt1)				== 0 &&  GENERAL_FILTER_IS_PPV(filt2)			> 0) ||
			( GENERAL_FILTER_IS_ADULT_CHANNEL(filt1)	== 0 &&  GENERAL_FILTER_IS_ADULT_CHANNEL(filt2) > 0) ||
			( GENERAL_FILTER_IS_NEW_SHOW(filt1)			== 0 &&  GENERAL_FILTER_IS_NEW_SHOW(filt2)		> 0) ||
			( GENERAL_FILTER_IS_EVENT_FLAG(filt1)		== 0 &&  GENERAL_FILTER_IS_EVENT_FLAG(filt2)	> 0)
		)
		return 1;
	else
		return 0;
}
/*===========================================================================*/


/*===========================================================================*/
/*PRVFUNC void PrintSetFilters(GENERAL_FILTER filt1, GENERAL_FILTER filt2)
{
	if ( GENERAL_FILTER_IS_PPV(filt1) == 0 )
		o_printf(" 2\t");
	else if( GENERAL_FILTER_IS_PPV(filt2) == 0 )
		o_printf(" 0\t");
	else if( GENERAL_FILTER_IS_PPV(filt2) > 0 )
		o_printf(" 1\t");

	if ( GENERAL_FILTER_IS_ADULT_CHANNEL(filt1) == 0 )
		o_printf("2\t");
	else if( GENERAL_FILTER_IS_ADULT_CHANNEL(filt2) == 0 )
		o_printf("0\t");
	else if( GENERAL_FILTER_IS_ADULT_CHANNEL(filt2) > 0 )
		o_printf("1\t");

	if ( GENERAL_FILTER_IS_NEW_SHOW(filt1) == 0 )
		o_printf("2\t");
	else if( GENERAL_FILTER_IS_NEW_SHOW(filt2) == 0 )
		o_printf("0\t");
	else if( GENERAL_FILTER_IS_NEW_SHOW(filt2) > 0 )
		o_printf("1\t");

	if ( GENERAL_FILTER_IS_EVENT_FLAG(filt1) == 0 )
		o_printf("2\t");
	else if( GENERAL_FILTER_IS_EVENT_FLAG(filt2) == 0 )
		o_printf("0\t");
	else if( GENERAL_FILTER_IS_EVENT_FLAG(filt2) > 0 )
		o_printf("1\t");

}
/*===========================================================================*/



