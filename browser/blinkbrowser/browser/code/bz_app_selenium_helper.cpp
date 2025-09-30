/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2015
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this
* material.
*
***********************************************************************
*
* Project Name     : blink
* Task/Module Name :
* File Name        : bz_app_selenium_helper.cpp
* Author           : Suraj N
* Description      : Provides Selenium Interface for Robustness Testing.
*
***********************************************************************/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <string>

#include "browser/include/middleware_headers.h"

#include "browser/code/log/bz_app_debug.h"
#include "browser/code/bz_app_selenium_helper.h"
#include "browser/code/launcher/event/bz_app_key_event.h"

const int BzAppSeleniumHelper::kMaxCookies = 10;
const int BzAppSeleniumHelper::kMaxCookiesPerDomain = 5;

namespace {

void* SeleniumServer(void* payload) {
  // Create socket
  int server_sock = socket(AF_INET, SOCK_STREAM, 0);
  if (server_sock == -1) {
    BZAPP_ERR() << "Could not create socket";
  }

  BZAPP_LOG() << "Socket created at port 8888";

  struct sockaddr_in server;
  // Prepare the sockaddr_in structure
  server.sin_family = AF_INET;
  server.sin_addr.s_addr = INADDR_ANY;
  server.sin_port = htons(8888);

  // Bind
  if (bind(server_sock, (struct sockaddr*)&server, sizeof(server)) < 0) {
    // print the error message
    BZAPP_ERR() << "Bind failed. Error";
    return 0;
  }

  BZAPP_LOG() << "Bind done";
  // Listen
  listen(server_sock, 3);

  // Accept and incoming connection
  BZAPP_LOG() << "Waiting for incoming connections...";
  int c = sizeof(struct sockaddr_in);

  while (1) {
    // accept connection from an incoming client
    struct sockaddr_in client;
    int client_sock =
        accept(server_sock, (struct sockaddr*)&client,
        reinterpret_cast<socklen_t*>(&c));
    if (client_sock < 0) {
      BZAPP_ERR() << "Accept failed";
      return 0;
    }

    BZAPP_LOG() << "Client connected:" << client_sock;

    // Receive a message from client
    std::string command;
    char data;
    while (recv(client_sock, &data, 1, 0) > 0 && data != '\n') {
      command.append(&data);
    }

    if (command == "START_BROWSER") {
      APPMGR_SHOW_DATA appmgr_data = {0};
      appmgr_data.engineType = APPMGR_ENGINE_TYPE_ADVANCED;
      // if environment variable "URL" is defined, then environment variable
      // overrides below URL.
      appmgr_data.url = (UBYTE*)"http://localhost/index.html";
      APPMGRShowApplication(appmgr_data);
    } else if (!command.compare(0, 4, "KEY_")) {
      std::string key = command.substr(4);
      ULONG key_value = atoi(key.c_str());
      BzAppKeyHandler::SendKey(key_value, APPMGR_KEY_DOWN);
      BzAppKeyHandler::SendKey(key_value, APPMGR_KEY_UP);
    } else {
      BZAPP_LOG() << "Received command is not handled - |" << command << "|";
    }
    close(client_sock);
  }

  close(server_sock);
  return 0;
}

}  //  namespace

void BzAppSeleniumHelper::StartServer() {
  pthread_t server_thread;
  int error = pthread_create(&server_thread, NULL, SeleniumServer, NULL);
  BZAPP_LOG() << "Thread Created " << error;
}
