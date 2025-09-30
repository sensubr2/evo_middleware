/*****************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  QT Browser
 *  Task/Module Name    :  QT Browser Chinese IME
 *  File Name           :  QEvoIme.h
 *  Author              : shivkumara
 *
 *  Description         : QT Browser Chinese IME
 *
 ******************************************************************************/

#ifndef _EVOIME_H
#define _EVOIME_H

#include <QObject>
#include <QVariant>
#include <QString>

#include "EvoInjectable.h"

class EvoIme : public EvoInjectable {

    Q_OBJECT

    /* using private class to avoid using midddleware specific header files */
    class PinyinImeStat;

public:

    Q_INVOKABLE EvoIme();
    ~EvoIme();

    Q_INVOKABLE QVariant getChinesePinyinStrings(const QString& inputText);
    Q_INVOKABLE QVariant getChineseChars(const QString& inputPinyinText);

private:
    unsigned char** allocateMemoryForPinyinInfo(void);
    void releaseMemoryForPinyinInfo(unsigned char** pinyin);
    void init();
    void deInit();

    PinyinImeStat* m_pinyinInfo;
    bool m_isInitialiseSuccess;

    static int s_instanceCount;

};

#endif // _EVOIME_H
