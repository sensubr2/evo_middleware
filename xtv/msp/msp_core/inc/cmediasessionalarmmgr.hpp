/*****************************************************************************
*  Copyright (c) 2007  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :   PDL
*  Task/Module Name     :   Media Session Provider (MSP)
*  File Name            :   cmediasessionalarmmgr.hpp
*  Author               :   R.Vijay
*  Originated           :   04/04/2008
*
*  Description          :   Definition of class CMediaSessionAlarmMgr.
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date             Version     Author          Changes
*  ---------------------------------------------------------------------------
*  Apr 04, 2008     1.00        vijayr          Initial version
*
******************************************************************************/

#ifndef CMEDIASESSIONALARMMGR_HPP
#define CMEDIASESSIONALARMMGR_HPP

#include "mspinc.h"

extern "C" {
#ifdef MW_CORE
#include "ca_core.h"
#define MW_DELAY_REDUCTION_TICKS    (20)
#else
#include "xt_t048.h"
#define DEFAULT_ALARM_HANDLE        (1)
#endif
}
#include "ctime.hpp"
#include "cmsphelper.hpp"

class CMediaSessionAlarmMgr : public CLoggedObject  {

    private:
    MSP_ALARM_TAG   m_alarmTag;
    CList           m_regAlarmList;
    CMutex          m_alarmListMutex;
#ifdef MW_OTV
    ALARM_REL pTimer;
#endif /* MW_OTV */

    CMediaSessionAlarmMgr ();

    MSP_STATUS RequestMWAlarm (CTime alarmTime);
    MSP_STATUS CancelMWAlarm ();

#ifdef MW_CORE
    void SetMHCoreAlarm (XDURATION offsetDuration);
    void CancelMHCoreAlarm ();
#else
    XSTATUS SetOtvAlarm (XDURATION offsetDuration);
    XSTATUS CancelOtvAlarm ();
#endif

    MSP_ALARM_HANDLE GetAlarmHandle (MSP_ALARM_TAG alarmTag);
    MSP_STATUS RemoveCurrentAlarmAndScheduleNext (void);

    void HandleAlarmCallback (MSP_ALARM_TAG alarmTag);

    public:

    static CMediaSessionAlarmMgr * GetInstance ();

    static void MSPAlarmCallback (MSP_ALARM_TAG alarmTag);

#ifdef MW_OTV
    static XSTATUS MSPOtvAlarmCallback (ALARM_REL *pTimer);
#endif /* MW_OTV */

    MSP_STATUS RegisterAlarm (XDURATION offsetDuration,
                              MEDIA_SESSION_ALARM_EVENT *alarmEvent,
                              MSP_ALARM_HANDLE *handle);

    MSP_STATUS RegisterAlarm (CTime alarmTime,
                              MEDIA_SESSION_ALARM_EVENT *alarmEvent,
                              MSP_ALARM_HANDLE *handle);

    MSP_STATUS CancelAlarm (MSP_ALARM_HANDLE alarmHandle);
    void CancelAlarm (USHORT data);

    void CancelAlarm (MEDIA_SESSION_HANDLE sessHandle, BOOL bAllInstances);

};



#endif
