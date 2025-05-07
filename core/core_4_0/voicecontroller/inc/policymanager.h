/*
 * Copyright (c) Synamedia Limited 2021
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * policymanager.h
 * ============================
 *
 * @Author - Rajesh Siriguppa
 * @Created date - 24-07-2022
 *
 * @brief This file contains the declarations for policymanager module
 */

#ifndef VC_POLICYMNGR_H
#define VC_POLICYMNGR_H
#include <iostream>
#include <string>
#include <map>
#include "vcapi.h"


#include <unistd.h>
using std::string;

VC_STATUS policymanager_init();
char * vcpolicy(std::string Client,std::string Appname, std::string Command) ;

#endif /* VC_POLICYMNGR_H */


