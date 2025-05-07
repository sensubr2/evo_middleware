#ifndef _PCDB_TEST_PLUGIN_H_
#define _PCDB_TEST_PLUGIN_H_

#include "pcdb.h"
#include "pcdbif.h"
#include "pcdb_test.h"

#define PCDB_RESULT_ATTRIB_OPPV           (0x1)   /*!< @brief Flag to indicate result is an 
                                                    Order-ahead Pay-Per-View event or asset. */
#define PCDB_RESULT_ATTRIB_IPPV           (0x2)   /*!< @brief Flag to indicate result is an 
                                                    Impluse Pay-Per-View event or asset. */
#define PCDB_RESULT_ATTRIB_SERIES         (0x4)   /*!< @brief Flag to indicate result is a 
                                                    series event or asset. */
#define PCDB_RESULT_ATTRIB_HD             (0x8)   /*!< @brief Flag to indicate result is 
                                                    High Definition event or asset. */
#define PCDB_RESULT_ATTRIB_SD            (0x10)   /*!< @brief Flag to indicate result is 
                                                    Standard Definition event or asset. */
#define PCDB_RESULT_ATTRIB_PUSH          (0x20)   /*!< @brief Flag to indicate
                                                    result is a XPUSH event. */
#define PCDB_RESULT_ATTRIB_USER_RECORDED  (0x40)   /*!< @brief Flag to indicate result is 
                                                    an user recorded event. */
#define PCDB_RESULT_ATTRIB_PDL           (0x80)   /*!< @brief Flag to indicate result is 
                                                    a Progressive-Download asset. */
#define PCDB_RESULT_ATTRIB_3D           (0x100)   /*!< @brief Flag to indicate result is 
                                                    3D supported*/

#define PCDB_TEST_PLUGIN_CLEARFIELD(x,y)  x &= ~y

typedef unsigned long PCDB_RESULT_ATTRIB;

typedef struct _PCDB_TEST_RESULT_ELEM_ {
    XULONG      relevancy_score;   /*!< @brief Result relevancy score for this result element */
    XBOOL       is_collapsed;      /*!< @This will tell whetehr the result is collapsed type or not */
    XUCHAR      result_name[61];   /*!< @brief Event Name */
    PCDB_RESULT_ATTRIB dvr_flag;   /*!< @brief Special Flags defined as */
    XULONG      prog_id;           /*!< @brief program id*/
    XULONG      recorded_time;     /*!< @brief Date and Time of event recorded */
    XULONG      series_id;         /*!< @brief Series ID if the result is part of a series */
    XULONG      duration;          /*!< @brief Duration in UTC format */
    XULONG      price;             /*!< @brief Price of the asset */
    XUCHAR      epg_info_bits;     /*!< @brief EPG info bits */
    XUCHAR      genre;             /*!< @brief Broadcaster defined genre */
    XUCHAR      sub_genre;         /*!< @brief Broadcaster defined sub genre */
    XUCHAR      content;           /*!< @brief Content bits */
    XUSHORT     parental_rating;   /*!< @brief Broadcaster defined parental rating */
   
    XULONG      programSizeInKB;
    XULONG      utcTimeOffset;
    XULONG      bookingTime;
    XULONG      diskQuotaId;
    XULONG      startTimeExt;
    XULONG      offerId;
    XULONG      signupId;  /* 4 Bytes*/
    XUSHORT     fecmId;  //2 /*2 bytes*/
    XUCHAR      channelName[PCDB_MAX_CHANNEL_NAME_LENGTH];   //61
}PCDB_TEST_RESULT_ELEM;



//PUBFUNC XSTATUS PCDB_Test_Plugin_CreateParamBags(pcdb_test_case_struct* pTestCase);
PUBFUNC XSTATUS PCDB_Test_Plugin_Util_Retrieve_Results(
                                      pcdb_test_case_struct*	pTestCase,
                                      XULONG                    retrievalIndex,
                                      XULONG*                   pNumElems, 
                                      PCDB_RESULT_SYSTEM_DLIST* pResultList);
PUBFUNC XSTATUS PCDB_Test_Plugin_Util_Get_Results(PCDB_SESSION_HANDLE     searchHandle,
                                      XPROGRAM_ID*             pProgIds, 
                                      XULONG                   numElems,
                                      PCDB_RESULT_SYSTEM_DLIST pResultList);

PUBFUNC XSTATUS PCDB_Test_Plugin_PrintnFreeSearchResults(
                                            PCDB_RESULT_SYSTEM_DLIST result_list,
                                            XBOOL                   bIsExpandResults,
                                            XUSHORT                     tc_id);


#endif /*_PCDB_TEST_PLUGIN_H_*/
