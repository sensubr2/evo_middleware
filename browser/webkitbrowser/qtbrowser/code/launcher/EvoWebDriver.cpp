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
*  Task/Module Name    :  QT Selenium Webdriver
*  File Name           :  webdriver.cpp
*  Author              :
*
*  Description         : QT Browser webdriver Launcher
*
******************************************************************************/
#include "webview.h"
#include "wkdebug.h"
#include "EvoUtils.h"
#include "EvoWebDriver.h"
/* WebDriver library header files */
#include "q_session_lifecycle_actions.h"
#include "webdriver_server.h"
#include "web_view_creator.h"
#include "web_view_executor.h"
#include "web_view_enumerator.h"
#include "qwebviewext.h"
#include "q_view_runner.h"
#include "webdriver_switches.h"
#include "wd_event_dispatcher.h"
#include "vnc_event_dispatcher.h"

#define WEBDRIVER_PORT    "-port=9517"

#define WK_DBG(x) WK_WEBDRIVER_DBG(x)

namespace EvoWebDriver {
    void create(void)
    {
        const char *argvwd[] = {WEBDRIVER_PORT};
        QString address(QLatin1String("127.0.0.1"));
        int port = 5900;

        /* Register view */
        webdriver::ViewCreator* viewCreator = new webdriver::QWebViewCreator();
        if(viewCreator) {
            /* configure WebDriver Qt specifics */
            webdriver::ViewRunner::RegisterCustomRunner<webdriver::QViewRunner>();
            webdriver::SessionLifeCycleActions::RegisterCustomLifeCycleActions<webdriver::QSessionLifeCycleActions>();

            /* configure web view */
            viewCreator->RegisterViewClass<WebView>("WebView");
            webdriver::ViewFactory::GetInstance()->AddViewCreator(viewCreator);
            webdriver::ViewEnumerator::AddViewEnumeratorImpl(new webdriver::WebViewEnumeratorImpl());
            webdriver::ViewCmdExecutorFactory::GetInstance()->AddViewCmdExecutorCreator(new webdriver::QWebViewCmdExecutorCreator());
        }
        else {
            WK_FATAL_DBG(("webDriverCreate: Failed to create WebView for WebDriver"));
        }

        CommandLine cmdLine(CommandLine::NO_PROGRAM);

        QTextCodec::setCodecForCStrings(QTextCodec::codecForName("utf8"));

        cmdLine.InitFromArgv(EVO_UTIL_ARRAY_SIZE(argvwd), argvwd);

        /* VNC client is used to simulate remote key presses with webdriver */
        if (cmdLine.HasSwitch(webdriver::Switches::kVNCServer) || cmdLine.HasSwitch(webdriver::Switches::kVNCPort)) {
            if (cmdLine.HasSwitch(webdriver::Switches::kVNCServer)) {
                address = QString::fromStdString(cmdLine.GetSwitchValueASCII(webdriver::Switches::kVNCServer));
            }
            if (cmdLine.HasSwitch(webdriver::Switches::kVNCPort)) {
                port = QString::fromStdString(cmdLine.GetSwitchValueASCII(webdriver::Switches::kVNCPort)).toInt();
            }

            VNCClient *client = VNCClient::getInstance();
            if (!client->isReady()) {
                client->Init(address, port);
            }

            WDEventDispatcher::getInstance()->add(new VNCEventDispatcher(client));
        }
        /* Starting the webdriver server thread */
        webdriver::Server* server = webdriver::Server::GetInstance();
        if (server && !(server->Configure(cmdLine))) {
            /* new thread is spawned here -its Not a blocking call*/
            server->Start();
        }
    }
}

