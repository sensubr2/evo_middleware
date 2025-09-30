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
*  File Name           :  EvoUtils.h
*  Author              :  ArunPrasad R
*
*  Description         :  Contains helper functions to do the things quickly
*
******************************************************************************/

#ifndef _EVOUTILS_
#define _EVOUTILS_

class QWebElement;

#define EVO_UTIL_ARRAY_SIZE(arrayName) (int)(sizeof(arrayName)/sizeof(arrayName[0]))

typedef void (*EvoMainThreadCallback)(void* userData);

// Here the Class EvoUtils used for namespace also. Creating a instance for this class has no use.
class EvoUtils {
private:
    // Don't allow Instance Creation.
    EvoUtils() {};
public:
    // Returns true if success. "size" param will have the size of the "file" in bytes
    static bool getFileSize(const char* file, int& size);
    // Returns true if success. Reads the content of the "file" from begining to "size". It must be used conjuction with
    // getFileSize(), otherwise you don't about the size of the file.
    static bool readFile(const char* file, void* buffer, const int& size);
    //Returns Number of system ticks after System boots up
    static void getMonotonicTickCount(unsigned long int*);
    // Convert DVB String to UTF8 string
    static void convertDvbToUTF8(const unsigned char* source, unsigned char* dst, unsigned short int maxDSTLength);
    // To call the given function from Qt main thread context. Caller will be waiting until function execution completes
    static void callOnMainThreadAndWait(EvoMainThreadCallback callback, void* userData);
    // To call the given function from Qt main thread context. Given function will be executed async.
    static void callOnMainThread(EvoMainThreadCallback callback, void* userData);
    // To check whether webpage has editable element
    static bool isEditableElement(QWebElement& element);
};

#endif //_EVOUTILS_
