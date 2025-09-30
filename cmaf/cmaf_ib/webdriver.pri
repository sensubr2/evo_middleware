CONFIG(activate_webdriver) {
    message("cmaf_ib - Activate WebDriver")

    DEFINES += ACTIVATE_WEBDRIVER
    QT += xml

    INCLUDEPATH += $$(WEBDRIVER_INC_PATH)
    LIBS += -L$$(WEBDRIVER_PATH)
    LIBS += -lWebDriver_core -lchromium_base -lWebDriver_extension_qt_base -lWebDriver_extension_qt_quick
}

