/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef STORE_H
#define STORE_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Put the calling thread to sleep based on the current limit and the amount acquired so far.
 * @param[in] amountAcquired Bytes acquired so far.
 */
void throttle(const unsigned long amountAcquired);

#ifdef __cplusplus
}
#endif

#endif
