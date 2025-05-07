/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           :  CableVision
*  Task/Module Name       :  PLAYER
*  File Name              :  player_serverselection.c
*  Author                 :  Pranay A
*  Originated             :  April 5 2013
*
*  Description            :
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.1  $$Author:    $$ Date:     $
*
******************************************************************************/



/*includes*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef ENABLE_PLAYER_VOD_SERVER_SELECTION

#include "type.h"
#include "apitype.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "coredbg.h"
#include "mem_obj.h"
#include "ip_types.h"
#include "player_serverselection.h"
#include "ucos.h"
#include "rtc.h"



/*Prototypes*/

static ULONG GenerateRandom(void);
ULONG CalculateRange(PLAYER_SERVER_INFOLIST* server_list);
void CopyServerDetails(PLAYER_SERVER_IP *dest,PLAYER_SERVER_INFO *source);
extern void GetIrdCaNumber(ULONG *serial_number);

/*Functions*/
/*******************************************************************************
 *
 *  Function Name : GenerateRandom
 *  Description   : Generates Random number
 *
 *
 *  Parameters    : Input : void
 *
 *                  Output : ULONG random number
 *
 *  Changes       :
 *  Returns       : random number
 *
 ******************************************************************************/

static ULONG GenerateRandom(void)
{
    struct tm td = {0};
    ULONG random_number;
    ULONG serial_number = 0;
    ULONG seed;
    ULONG current_time ;

    RTCGetAnsiTimeDate(&td);
    current_time = (td.tm_hour * 60 * 60)+ (td.tm_min * 60)+(td.tm_sec);

    GetIrdCaNumber(&serial_number);
    PLAYER_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GenerateRandom","SERIAL_NUMBER = [%lu]",serial_number));
    serial_number = serial_number % 1000;
    seed = current_time + serial_number;
    PLAYER_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GenerateRandom","SEED = [%lu]",seed));
    srand(seed);
    random_number = (rand()%(1000));
    PLAYER_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GenerateRandom","RANDOM_NUMBER = [%d]",random_number));

    return random_number;
}


/*******************************************************************************
 *
 *  Function Name : CalculateRange
 *  Description   : calculates range by summation of capacities.
 *
 *
 *  Parameters    : Input : PLAYER_SERVER_INFOLIST*
 *
 *                  Output : ULONG random number
 *
 *  Changes       :
 *  Returns       : range
 *
 ******************************************************************************/


ULONG  CalculateRange(PLAYER_SERVER_INFOLIST* server_list)
{
    ULONG i = 0;
    ULONG range = 0;
    while (i < server_list->no_of_server)
    {
        server_list->server_info_l[i].server_capacity = 101 - server_list->server_info_l[i].load;
        range = range + server_list->server_info_l[i].server_capacity;
        i++;
    }

    return range;
}

/*******************************************************************************
 *
 *  Function Name : CopyServerDetails
 *  Description   : copy details from source to destination
 *
 *
 *  Parameters    : Input : PLAYER_SERVER_IP *dest,
                                    PLAYER_SERVER_INFO *source*
 *
 *                  Output : copies from source to destination.
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/


void CopyServerDetails(PLAYER_SERVER_IP *dest,PLAYER_SERVER_INFO *source)
{

    strncpy(dest->ip,source->ip,IPV4_ADDRESS_STRING_LENGTH);
    dest->port = source->port;

}
/*******************************************************************************
 *
 *  Function Name : GetIpAddrofServer
 *  Description   : copy details from source to destination
 *
 *
 *  Parameters    : Input : PLAYER_SERVER_INFOLIST *,
                                    PLAYER_SERVER_IP *
 *
 *                  Output : selects the server .
 *
 *  Changes       :
 *  Returns       :STATUS OK , NOT_OK
 *
 ******************************************************************************/

STATUS GetIpAddrofServer(PLAYER_SERVER_INFOLIST* server_info_list, PLAYER_SERVER_IP *serv_info)
{


    ULONG random_selector;
    ULONG range = 0;
    USHORT j = 0;
    ULONG lower_range = 0;
    ULONG upper_range ;
    STATUS status = NOT_OK;



    range = CalculateRange(server_info_list);

    random_selector = range * GenerateRandom();

    PLAYER_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"GetIpAddrofServer","random_selector = [%lu]",random_selector));
    upper_range = ((server_info_list->server_info_l[0].server_capacity)* 1000);

    while (j < server_info_list->no_of_server)
    {

        if ((random_selector >=lower_range) && (random_selector <= upper_range))
        {
            CopyServerDetails(serv_info,&server_info_list->server_info_l[j]);
            status = OK;

        }
        j++;
        lower_range = upper_range;

        upper_range = upper_range + ((server_info_list->server_info_l[j].server_capacity)*1000);

    }
    return status;

}



#endif


