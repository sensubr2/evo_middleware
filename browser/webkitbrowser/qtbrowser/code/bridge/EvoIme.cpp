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
*  Project Name        :  Webkit Browser
*  Task/Module Name    : QT Browser Chinese IME
*  File Name           :  EvoIme.cpp
*  Author              :  shivkumara
*
*  Description         : This module exposes the Chinese IME related methods to application via QT bridge
*
******************************************************************************/

extern "C" {
#ifdef FEATURE_CHINESE_INPUT_METHOD
#include "ChinesePinyinTypes.h"
#include "ChinesePinyinTrie.h"
#include "ChinesePinyinAPI.h"
#endif
#include "wkcommon.h"
#include "wkdebug.h"
#include "wkmemory.h"
}

#include <QWebPage>
#include <QWebFrame>
#include <QStringList>
#include <QStringBuilder>
#include <QVariant>

#include "EvoIme.h"


#define WK_DBG(x) WK_IME_DBG(x)


#ifdef FEATURE_CHINESE_INPUT_METHOD

/* Inheriting the middleware struct in to local private class */
struct EvoIme::PinyinImeStat : public PINYIN_IME_STAT_INFO {
};

int EvoIme::s_instanceCount = 0;

EvoIme::EvoIme()
    : EvoInjectable()
{
    WK_ENTRY_DBG();

    // Injection Object Creation
    m_jsObjList.append(QPair<QString, QObject*>(QLatin1String("Ime"), this));

    m_isInitialiseSuccess = false;
    m_pinyinInfo = new PinyinImeStat;

    init();

    PINYIN_IME_STATUS initialiseStatus = ENGAPIPinyinIMEGetInformation(m_pinyinInfo);
    if (initialiseStatus == PINYIN_IME_STATUS_OK) {
        m_isInitialiseSuccess = true;
        WK_DBG(("EvoIme:: ENGAPIPinyinIMEGetInformation success  max_pinyin_cnt_for_each_num_str: [%d]"
            "max_pinyin_str_len: [%d] max_chinese_chars_str_len: [%d] ",m_pinyinInfo->max_pinyin_cnt_for_each_num_str,
            m_pinyinInfo->max_pinyin_str_len, m_pinyinInfo->max_chinese_chars_str_len));
    } else {
        WK_ERROR_DBG(("EvoIme:: ENGAPIPinyinIMEGetInformation error occured initialiseStatus: [%d]", initialiseStatus));
    }

    WK_EXIT_DBG();
}

EvoIme::~EvoIme()
{
    WK_ENTRY_DBG();

    deInit();

    delete m_pinyinInfo;

    WK_EXIT_DBG();
}

void EvoIme::init() {
    if (0 == s_instanceCount) {
        PINYIN_IME_STATUS initialiseStatus = ENGAPIPinyinIMEInitPinyin();
        if (initialiseStatus != PINYIN_IME_STATUS_OK) {
            WK_ERROR_DBG(("ENGAPIPinyinIMEInitPinyin error initialiseStatus: [%d]", initialiseStatus));
        }
    }
    ++s_instanceCount;
}

void EvoIme::deInit() {
    --s_instanceCount;
    if (0 == s_instanceCount) {
        ENGAPIPinyinIMEDestroyPinyin();
    }
}

QVariant EvoIme::getChinesePinyinStrings(const QString& inputNum)
{
    PINYIN_IME_STATUS pinyinRetStatus   = PINYIN_IME_STATUS_OK;
    bool  isValid                       = false;
    ULONG pinyinCountSize               = 0;
    const char *inputText               = NULL;
    unsigned char **outPinyinStr        = NULL;
    QVariant outPinyinList;

    WK_ENTRY_DBG();

    /* Converting Qstring input to const char* */
    QByteArray pinyinByteArray = inputNum.toUtf8();
    inputText = pinyinByteArray.constData();

    WK_DBG(("EvoIme::getChineseChars: inputText: [%s]", inputText));

    if (m_isInitialiseSuccess) {

        outPinyinStr = allocateMemoryForPinyinInfo();
        if (outPinyinStr) {
            pinyinCountSize = ((m_pinyinInfo->max_pinyin_str_len + 1) * m_pinyinInfo->max_pinyin_cnt_for_each_num_str);
            WK_DBG(("EvoIme::getChinesePinyinStrings max_pinyinCountSize for pinyin strings: [%d]", pinyinCountSize));
            pinyinRetStatus = ENGAPIPinyinIMEInputNumber((UBYTE*)inputText, pinyinByteArray.length(), outPinyinStr, &pinyinCountSize);

            WK_DBG(("EvoIme::getChinesePinyinStrings: ENGAPIPinyinIMEInputNumber success, pinyinCountSize returned: [%d]", pinyinCountSize));
            if (pinyinRetStatus == PINYIN_IME_STATUS_OK) {
                isValid = true;
            } else if (pinyinRetStatus == PINYIN_IME_STATUS_NO_CANDIDATES) {
                isValid = true;
                WK_DBG(("EvoIme::getChinesePinyinStrings: ENGAPIPinyinIMEInputNumber No candidates available, pinyinRetStatus: [%d]", pinyinRetStatus));
            } else {
                WK_ERROR_DBG(("EvoIme::getChinesePinyinStrings: ENGAPIPinyinIMEInputNumber error occured, pinyinRetStatus: [%d]", pinyinRetStatus));
            }
        } else {
           WK_ERROR_DBG(("EvoIme::getChinesePinyinStrings: allocateMemoryForPinyinInfo memory allocation failed"));
        }
    }

    if (isValid) {
        if (pinyinCountSize) {
            QString pinyinString;

            for (unsigned int pinyinIndex = 0; pinyinIndex < pinyinCountSize; pinyinIndex++) {
                pinyinString = pinyinString % QLatin1String(",") % QString::fromUtf8(reinterpret_cast<const char*>(outPinyinStr[pinyinIndex]));
            }
            outPinyinList = pinyinString.split(",", QString::SkipEmptyParts);
        } else {
            /* Sending an empty array list to application JS for No candidates available */
            outPinyinList = QStringList();
        }
    } else {
        /* Need to send return type as "undefined" for error cases */
        WK_ERROR_DBG(("EvoIme::getChinesePinyinStrings: error "));
    }

    if (outPinyinStr) {
        releaseMemoryForPinyinInfo(outPinyinStr);
        outPinyinStr = NULL;
    }
    WK_EXIT_DBG();
    return outPinyinList;
}

QVariant EvoIme::getChineseChars(const QString& inputPinyin)
{
    PINYIN_IME_STATUS inputPinyinStatus     = PINYIN_IME_STATUS_INTERNAL_ERR;
    ULONG  chineseCharSize                  = 0;
    UBYTE *chineseStr                       = NULL;
    UBYTE *outChineseChar                   = NULL;
    const char* inputPinyinText             = NULL;
    QVariant outChineseCharList;

    WK_ENTRY_DBG();

    /* Converting QString input to const Char* */
    QByteArray chineseByteArray = inputPinyin.toUtf8();
    inputPinyinText = chineseByteArray.constData();

    WK_DBG(("EvoIme::getChineseChars: inputPinyinText: [%s]", inputPinyinText));

    /* Allocating the memory for complete max chinese String(UTF-8 encoded) */
    chineseCharSize = (m_pinyinInfo->max_chinese_chars_str_len + 1) * sizeof(UBYTE); /* adding +1 for NULL */
    outChineseChar  = static_cast<UBYTE*>(WKMEMORY_Malloc(chineseCharSize));

    if (outChineseChar) {

        inputPinyinStatus = ENGAPIPinyinIMEInputPinyin((UBYTE*)inputPinyinText, chineseByteArray.length(), outChineseChar, &chineseCharSize);
        WK_DBG(("EvoIme::getChineseChars: ENGAPIPinyinIMEInputPinyin, chineseCharSize returned: [%d]", chineseCharSize));

        if (inputPinyinStatus == PINYIN_IME_STATUS_OK) {
            chineseStr = outChineseChar;
        } else if (inputPinyinStatus == PINYIN_IME_STATUS_NO_CANDIDATES) {
            chineseStr = (UBYTE*)"";
            WK_DBG(("EvoIme::getChineseChars: ENGAPIPinyinIMEInputPinyin No candidates available, inputPinyinStatus: [%d]", inputPinyinStatus));
        } else {
            WK_ERROR_DBG(("EvoIme::getChineseChars: ENGAPIPinyinIMEInputPinyin error occured, inputPinyinStatus: [%d]", inputPinyinStatus));
        }
    } else {
        WK_ERROR_DBG(("EvoIme::getChineseChars: memory allocation failed for [%d] bytes", chineseCharSize));
    }
    if (chineseStr) {
        QString chineseString = QString::fromUtf8((const char*)chineseStr);
        QStringList outStr = chineseString.split("", QString::SkipEmptyParts);
        outChineseCharList = QVariant(outStr);
    } else {
        /* Sending undefined incase of error case */
        WK_ERROR_DBG(("EvoIme::getChineseChars: error occurred"));
    }
    if (outChineseChar) {
        WKMEMORY_Free(outChineseChar);
        outChineseChar = NULL;
    }
    WK_EXIT_DBG();
    return outChineseCharList;
}

unsigned char** EvoIme::allocateMemoryForPinyinInfo()
{
    ULONG  pinyinLength    = 0,
           pinyinStringLen = 0;
    UBYTE **outPinyin      = NULL;
    UBYTE  *pinyinStr      = NULL;

    WK_ENTRY_DBG();

    /* Allocating the memory for rows and columns for 2D array
       outPinyin[max_pinyin_cnt_for_each_num_str][max_pinyin_str_len + 1] */

    pinyinLength = (m_pinyinInfo->max_pinyin_cnt_for_each_num_str * sizeof(UBYTE *));
    outPinyin = static_cast<UBYTE**>(WKMEMORY_Malloc(pinyinLength));

    if (outPinyin) {
        pinyinStringLen = (((m_pinyinInfo->max_pinyin_str_len + 1) * sizeof(UBYTE)) * m_pinyinInfo->max_pinyin_cnt_for_each_num_str);
        pinyinStr       = static_cast<UBYTE*>(WKMEMORY_Malloc(pinyinStringLen));

        if (pinyinStr) {
            for (unsigned int pinyinIndex = 0; pinyinIndex < m_pinyinInfo->max_pinyin_cnt_for_each_num_str; pinyinIndex++) {
                outPinyin[pinyinIndex] = pinyinStr + pinyinIndex * ((m_pinyinInfo->max_pinyin_str_len + 1) * sizeof(UBYTE));
            }
        } else {
            WK_ERROR_DBG(("allocateMemoryForPinyinInfo: pinyinStr memory allocation failed for [%d] bytes", pinyinStringLen));
        }
    } else {
        WK_ERROR_DBG(("allocateMemoryForPinyinInfo: outPinyin memory allocation failed for [%d] bytes", pinyinLength));
    }

    WK_EXIT_DBG();
    return outPinyin;
}


void EvoIme::releaseMemoryForPinyinInfo(unsigned char** pinyinStr)
{
    WK_ENTRY_DBG();

    if (pinyinStr) {
        if (*pinyinStr) {
            WKMEMORY_Free(*pinyinStr);
            *pinyinStr = NULL;
        }
        WKMEMORY_Free(pinyinStr);
        pinyinStr = NULL;
    }

    WK_EXIT_DBG();
}

#include "moc_EvoIme.cpp"

#endif /* FEATURE_CHINESE_INPUT_METHOD */

