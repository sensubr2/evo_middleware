/*
 * Copyright (c) 2014: Cisco Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in Cisco Limited and
 * may not be used except in accordance with the terms of the license that you
 * have entered into with Cisco Limited. Use of this material without an express
 * license from Cisco Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#ifndef PREPROCESSORCALLBACKS_H
#define PREPROCESSORCALLBACKS_H

#include "ABR.h"
#include "PortableObjects.h"
#include "HttpTypesAsync.h"

namespace abr {
    namespace future {
        /**
         * A callback interface for handling preprocessing of downloaded chunks.
         */
        struct PreprocessCallbacks {

            /**
             * Asynchronously preprocess some data.
             * @see {ABR_ASYNC_PREPROCESS_CHUNK}.
             */
            virtual int preProcessAsync(const ABR_PREPROCESS_INFO *const preProcessInfo,
                                        const unsigned char *const sourceData,
                                        unsigned char *const intermediateBuffer,
                                        unsigned char *const destinationBuffer,
                                        const unsigned long dataLength,
                                        ABR_PREPROCESS_RESULT *const result) = 0;

            /**
             * Handle a key change in the application.
             * @see {ABR_HANDLE_KEY_URI_CHANGE}.
             */
            virtual void handleKeyUriChange(const char *const keyUri) = 0;

        protected:
            /**
             * Prohibit deletion of interface instance from base class.
             */
            virtual ~PreprocessCallbacks() {}
        };
    }
}



#endif // PREPROCESSORCALLBACKS_H
