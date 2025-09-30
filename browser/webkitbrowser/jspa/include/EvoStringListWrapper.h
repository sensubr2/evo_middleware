/*****************************************************************************
*  Copyright (c) 2014  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  QT Browser
*  Task/Module Name    :  JSPA
*  File Name           :  EvoStringListWrapper.h
*  Author              :  Shivkumara
*
*  Description         :  Contains helper functions to do the stringList operations quickly
*                          for JSPA implementations
*
******************************************************************************/

#ifndef _EVOSTRINGLISTWRAPPER_
#define _EVOSTRINGLISTWRAPPER_

class EvoStringListWrapper
{ 
    public:
            EvoStringListWrapper(const QVariantList stringList)
                            : m_stringList(stringList)
            {
            }
            bool contains(const QString& str) const
            {
                return m_stringList.empty() || m_stringList.contains(str);
            }
            bool contains(const QLatin1String& str) const
            {
                return m_stringList.empty() || m_stringList.contains(str);
            }
            bool contains(const char* str) const
            {
                return m_stringList.empty() || m_stringList.contains(QLatin1String(str));
            }
    private:
            const QVariantList m_stringList;
};

#endif
