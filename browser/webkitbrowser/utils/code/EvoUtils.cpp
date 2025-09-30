/*****************************************************************************
*  Copyright (c) 2013  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  QT Browser
*  Task/Module Name    :  QT Browser Utils
*  File Name           :  EvoUtils.cpp
*  Author              :  ArunPrasad R
*
*  Description         :  Contains helper functions to do the things quickly
*
******************************************************************************/
// Include only necessary headers
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <errno.h>

extern "C" {
#include "type.h"
#include "apitype.h"
#include "wkstrutil.h"
}
#include "EvoFile.h"
#include "wkdebug.h"

#include "EvoUtils.h"
#include "EvoMainThread.h"

#include <QWebElement>

#define WK_DBG(x) WK_UTIL_DBG(x)

#define DVB_PREFIX(A) (unsigned char)((((unsigned char)A>(unsigned char)0x1F) \
                                        && ((unsigned char)A != (unsigned char)0x9F)) ? \
                                        (unsigned char)0:(unsigned char)A)

bool EvoUtils::getFileSize(const char* file, int& size)
{
    WKFILE_STATUS status;
    WKFILE_OPEN_PARAMS params;
    WKFILE_HANDLE fileHandle;
    bool isSuccess = false;

    // fill out the file open params
    params.fileName = const_cast<char*>(file); // FIXME: change structure member to const char*
    params.openMode = WKFILE_MODE_RD;
    params.fileSize = 0;
    params.callBack = NULL;
    params.data = NULL;

    // Open the file
    status = WKFILE_Open(&params, &fileHandle);
    if (status == WKFILE_OK) {
        // Get the size
        status = WKFILE_GetSize(fileHandle, reinterpret_cast<unsigned*>(&size));
        if (status == WKFILE_OK) {
            WK_DBG(("Size of file (%s) is (%d) bytes", file, size));
            isSuccess = true;
        } else {
            WK_ERROR_DBG(("Unable get file size (%s), status(%#X)", file, status));
        }

        // Close the file
        WKFILE_Close(fileHandle);
    } else {
         WK_ERROR_DBG(("Unable to open (%s), status(%#X)", file, status));
    }

    return isSuccess;
}

bool EvoUtils::readFile(const char* file, void* buffer, const int& size)
{
    WKFILE_STATUS status;
    WKFILE_OPEN_PARAMS params;
    WKFILE_HANDLE fileHandle;
    bool isSuccess = false;

    // fill out the file open params
    params.fileName = const_cast<char*>(file); // FIXME: change structure member to const char*
    params.openMode = WKFILE_MODE_RD;
    params.fileSize = 0;
    params.callBack = NULL;
    params.data = NULL;

    status = WKFILE_Open(&params, &fileHandle);
    if (status == WKFILE_OK) {
        // In some file systems can't read the requested size in one-shot. Iterate until get error or request size is read
        // fully.
        int totalBytesRead = 0;
        while (size > totalBytesRead) {
            int bytesRead;
            status = WKFILE_Read(fileHandle, static_cast<unsigned char*>(buffer) + totalBytesRead, size - totalBytesRead, &bytesRead);
            if (status == WKFILE_OK) {
                totalBytesRead += bytesRead;
            } else {
                WK_ERROR_DBG(("Unable to read (%s), requested(%d), read(%d), status(%#X)", file, size, totalBytesRead, status));
            }
        }

        // Success incase only if requested size entirly read. Because the nature of
        // the function requests full read, not partial.
        if (totalBytesRead == size) {
            isSuccess = true;
            WK_DBG(("Read (%d) bytes from file (%s)", size, file));
        }

        // Close the file
        WKFILE_Close(fileHandle);
    } else {
        WK_ERROR_DBG(("Unable to open (%s), status(%#X)", file, status));
    }

    return isSuccess;
}

void EvoUtils::getMonotonicTickCount(unsigned long int* numTicks)
{
    struct timespec now;
    int retValue = -1;

    retValue = clock_gettime(CLOCK_MONOTONIC, &now);
#ifdef WK_DEBUG
    int tempErrNo = errno;
#endif
    if (retValue == 0) {
        *numTicks = now.tv_sec * 1000.0 + now.tv_nsec / 1000000.0;
        *numTicks /= 10;
    } else {
        WK_ERROR_DBG(("Timer error! errno  [%d] errorString [%s]", tempErrNo, strerror(tempErrNo)));
    }
}

void EvoUtils::convertDvbToUTF8(const unsigned char* source, unsigned char* dst, unsigned short int maxDSTLength)
{
    unsigned short int srcLen = 0;
    unsigned short int dataLen = 0;

    WKSTRUTIL_APIStrLen(source, &srcLen);

    if (DVB_PREFIX(source[0]) == DVB_UNICODE_PRE) {
        srcLen -= 2;    /*  two NULL */
    } else {
        srcLen -= 1;    /* one NULL */
    }

    switch (DVB_PREFIX(source[0])) {
    //Add cases for different charcode foramts like chinese, DVB_LATIN9_PRE etc
    default:
        dataLen = srcLen < (maxDSTLength - 1) ? srcLen : (maxDSTLength - 2);
        memcpy (dst, source, dataLen);        
        dst[dataLen] = '\0';
        dst[dataLen + 1] = '\0';  /*  two NULL for UNICODE*/
        break;
    }
}


void EvoUtils::callOnMainThreadAndWait(EvoMainThreadCallback callback, void* userData)
{
    QMetaObject::invokeMethod(&EvoMainThread::sharedInstance(), "call", Qt::BlockingQueuedConnection, Q_ARG(EvoMainThreadCallback, callback), Q_ARG(void*, userData));
}

void EvoUtils::callOnMainThread(EvoMainThreadCallback callback, void* userData)
{
    QMetaObject::invokeMethod(&EvoMainThread::sharedInstance(), "call", Qt::QueuedConnection, Q_ARG(EvoMainThreadCallback, callback), Q_ARG(void*, userData));
}

bool EvoUtils::isEditableElement(QWebElement& element)
{
    bool isEditable = false;
    QString tagName = element.tagName().toLower();
    if (tagName == QLatin1String("input")) {
        QString type = element.evaluateJavaScript(QLatin1String("this.type")).toString().toLower();
        if (QLatin1String("text") == type || QLatin1String("password") == type
            || QLatin1String("search") == type || QLatin1String("email") == type
            || QLatin1String("number") == type  || QLatin1String("tel") == type) {
            isEditable = true;
        }

        WK_DBG(("input element type [%s] isEditable [%d]", type.toUtf8().data(), isEditable));
    } else if (tagName == QLatin1String("textarea")) {
        isEditable = true;
        WK_DBG(("textarea element isEditable [%d]", isEditable));
    }

    // FIXME: Check the visibility of the element as well. In WebKit :focus selects the element
    // eventhough it is not visible in the screen(hidden using visibility:hidden or disply:none)
    if (isEditable) {
        isEditable = element.evaluateJavaScript(QLatin1String("!this.readOnly && !this.disabled")).toBool();
    }
    return isEditable;
}

