/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef LOGFILENAMES_H
#define LOGFILENAMES_H

/**
 * @param file filename of interest
 * @returns true if filename is on list of Host/Tester files
 */
bool isHostFile(const char * const file);
/**
 * @param file filename of interest
 * @returns true if filename is on list of HttpClient files
 */
bool isHTTPFile(const char * const file);

#endif // LOGFILENAMES_H
