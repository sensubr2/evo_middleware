/*
 * Copyright Synamedia, All rights reserved
 */

#ifndef PRIVSVC_H
#define PRIVSVC_H

// IMPORTANT : This header file is a duplicated in camf_core &
//             cmaf_priv_svc, keep the in sync

const QString PRIV_SVC_DBUS_NAME("com.cisco.cmaf.privSvc");
const QString PRIV_SVC_DBUS_PATH("/com/cisco/cmaf/sudo");

const int EXEC_TIMEOUT_MS = 15 * 1000;

// keys for parsing json response
const QString COMMAND("Command");           // sudo command string
const QString EXIT_CODE("ExitCode");        // exit code of sudo command
const QString OUTPUT("Output");             // console output (std err + std out) of sudo command
const QString ERROR("Error");               // bool, true if there was an error during exec of command
const QString ERROR_STRING("ErrorString");  // Error description, avalible only if Error = true

// SAMPLE JSON RESPONSE
// {
//    "Command": "echo Hello,World!",
//    "Error": false,
//    "ExitCode": 0,
//    "Output": "Hello,World!"
// }

#endif // PRIVSVC_H

