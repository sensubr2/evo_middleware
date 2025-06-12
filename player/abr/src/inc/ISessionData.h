/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef ISESSIONCONFIG_H
#define ISESSIONCONFIG_H

#include "ABR.h"

namespace abr {
    /**
     * Interface to access session, user data and configuration
     */
    struct ISessionData
    {
        ISessionData() {}
        virtual ~ISessionData() {}

        virtual ABR_SESSION getSession() const = 0;
        virtual ABR_USER_DATA getUserData() const = 0;
        virtual const ABR_SESSION_CONFIG * const getSessionConfig() const = 0;
        virtual porting::shared_ptr<porting::vector<porting::string> > getRequestedPrivateHeaders() const = 0;
    };
}

#endif // ISESSIONCONFIG_H
