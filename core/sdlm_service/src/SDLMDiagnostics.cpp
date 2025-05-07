/*
 * Copyright Synamedia, All rights reserved
 */

/*
 * SDLMDiagnostics.cpp
 *
 *  Created on: 21-Sep-2017
 *      Author: cdouredd
 */

#include<QDebug>
#include <QJsonDocument>
#include <QJsonObject>

#include "SDLMDiagnostics.h"

using namespace SDLMServiceEnums;

SDLMDiagnostics::SDLMDiagnostics() {
    resetData();
}

SDLMDiagnostics::~SDLMDiagnostics() {
}

CVTMSG_ACTION_TYPE SDLMDiagnostics::getCvtActionType() const {
    return m_cvtActionType;
}

void SDLMDiagnostics::setCvtActionType(CVTMSG_ACTION_TYPE cvtActionType) {
    this->m_cvtActionType = cvtActionType;
}

QString SDLMDiagnostics::getCvtMsgProcessStatus() const {
    return m_cvtMsgProcessStatus;
}

void SDLMDiagnostics::setCvtMsgProcessStatus(QString cvtMsgProcessStatus) {
    this->m_cvtMsgProcessStatus = cvtMsgProcessStatus;
}

const QString& SDLMDiagnostics::getPackageId() const {
    return m_packageId;
}

void SDLMDiagnostics::setPackageId(const QString& packageId) {
    this->m_packageId = packageId;
}

const QString& SDLMDiagnostics::getPackageVersion() const {
    return m_packageVersion;
}

void SDLMDiagnostics::setPackageVersion(const QString& packageVersion) {
    this->m_packageVersion = packageVersion;
}

const QString& SDLMDiagnostics::getProcessedDate() const {
    return m_processedDate;
}

void SDLMDiagnostics::setProcessedDate(const QString& processedDate) {
    this->m_processedDate = processedDate;
}

const QString& SDLMDiagnostics::getProtocolType() const {
    return m_protocolType;
}

void SDLMDiagnostics::setProtocolType(const QString& protocolType) {
    this->m_protocolType = protocolType;
}

eSDLM_Service_DownloadSubstates SDLMDiagnostics::getSdlmSubstate() const {
    return m_sdlmSubstate;
}

void SDLMDiagnostics::setSdlmSubstate(eSDLM_Service_DownloadSubstates sdlmSubstate) {
    this->m_sdlmSubstate = sdlmSubstate;
}

eSDLM_Service_Superstate SDLMDiagnostics::getSdlmSuperstate() const {
    return m_sdlmSuperstate;
}

void SDLMDiagnostics::setSdlmSuperstate(eSDLM_Service_Superstate sdlmSuperstate) {
    this->m_sdlmSuperstate = sdlmSuperstate;
}

qint64 SDLMDiagnostics::getTimeTakenForProcess() const {
    return m_timeTakenForProcess;
}

SDLMDiagnostics::SDLMDiagnostics(const SDLMDiagnostics& otherObj) {
    this->m_packageId = otherObj.m_packageId;
    this->m_packageVersion = otherObj.m_packageVersion;
    this->m_protocolType = otherObj.m_protocolType;
    this->m_timeTakenForProcess = otherObj.m_timeTakenForProcess;
    this->m_processedDate = otherObj.m_processedDate;
    this->m_cvtActionType = otherObj.m_cvtActionType;
    this->m_cvtMsgProcessStatus = otherObj.m_cvtMsgProcessStatus;
    this->m_sdlmSuperstate  = otherObj.m_sdlmSuperstate;
    this->m_sdlmSubstate = otherObj.m_sdlmSubstate;
    this->m_remarks = otherObj.m_remarks;
}

void SDLMDiagnostics::setTimeTakenForProcess(qint64 timeTakenForProcess) {
    this->m_timeTakenForProcess = timeTakenForProcess;
}

void SDLMDiagnostics::resetData() {
    m_packageId = "";
    m_packageVersion = "";
    m_protocolType = "";
    m_timeTakenForProcess = 0;
    m_processedDate = "";
    m_cvtActionType = CVTMSG_ACTION_NONE;
    m_cvtMsgProcessStatus = "";
    m_sdlmSuperstate = STATE_NONE;
    m_sdlmSubstate = SUBSTATE_NONE;
    m_remarks = "";
}

const QString& SDLMDiagnostics::getRemarks() const {
    return m_remarks;
}

void SDLMDiagnostics::setRemarks(const QString& remarks) {
    m_remarks = remarks;
}

/*void SDLMDiagnostics::displayItem(const SDLMDiagnostics& diagnosticData) {
    QString msg = "PackageId: " + diagnosticData.m_packageId + " Action: " + convertCVTMSGActionToString(diagnosticData.m_cvtActionType) + " PackageVersion: " + diagnosticData.m_packageVersion + " ProtocolType: "
            "" + diagnosticData.m_protocolType + " Status: " + diagnosticData.m_cvtMsgProcessStatus + " TimeConsumedForOperation: "
            "" + QString::number(diagnosticData.m_timeTakenForProcess) + " ProcessedDate: " + diagnosticData.m_processedDate + " Remarks: "
            "" + diagnosticData.m_remarks + " SDLMSuperState: " + QString::number(diagnosticData.m_sdlmSuperstate) + " SDLMSubState: " + QString::number(diagnosticData.m_sdlmSubstate);
    qDebug()<<msg;
}*/


void SDLMDiagnostics::displaySDLMDiagnostics(const QMultiMap<QString, SDLMDiagnostics>& diagnosticElements) {
    QStringList diagnosticsData = getSDLMDiagnosticsData(diagnosticElements);
    foreach(QString element, diagnosticsData){
        qDebug()<<element;
    }
}

QStringList SDLMDiagnostics::getSDLMDiagnosticsData(const QMultiMap<QString, SDLMDiagnostics>& diagnosticElements) {
    qint64 installCount = 0, instSuccessCount = 0, instFailedCount = 0, instProgressCount=0;
    qint64 uninstallCount = 0, unInstSuccessCount = 0, unInstFailedCount = 0, unInstProgressCount=0;
    qint64 upgradeCount = 0, upgSuccessCount = 0, upgFailedCount = 0, upgProgressCount=0;
    qint64 totalCVTMsgProcessed = diagnosticElements.count();
    QStringList diagnosticsData;
    QStringList packagesList = diagnosticElements.uniqueKeys();

    foreach(QString packageId, packagesList){
        QList<SDLMDiagnostics> packageViceList = diagnosticElements.values(packageId);
        foreach(const SDLMDiagnostics &diagElement, packageViceList)
        {
            QString msg = getJsonString(diagElement);
            diagnosticsData.prepend(msg);
            switch (diagElement.m_cvtActionType) {
                case CVTMSG_ACTION_INSTALL:
                    installCount++;
                    updateCVTMSGStatusCount(diagElement.m_cvtMsgProcessStatus, instSuccessCount, instFailedCount, instProgressCount);
                    break;
                case CVTMSG_ACTION_UNINSTALL:
                    uninstallCount++;
                    updateCVTMSGStatusCount(diagElement.m_cvtMsgProcessStatus, unInstSuccessCount, unInstFailedCount, unInstProgressCount);
                    break;
                case CVTMSG_ACTION_UPGRADE:
                    upgradeCount++;
                    updateCVTMSGStatusCount(diagElement.m_cvtMsgProcessStatus, upgSuccessCount, upgFailedCount, upgProgressCount);
                    break;
                default:
                    break;
            }
        }
    }
    QJsonObject susmmaryJsonObj;
    susmmaryJsonObj.insert("Total CVT Msgs Processed", totalCVTMsgProcessed);

    QJsonObject actionStatObj;
    createActionSummaryJson(actionStatObj, installCount, instSuccessCount, instFailedCount, instProgressCount);
    susmmaryJsonObj.insert("Install", actionStatObj);

    createActionSummaryJson(actionStatObj, uninstallCount, unInstSuccessCount, unInstFailedCount, unInstProgressCount);
    susmmaryJsonObj.insert("UnInstall", actionStatObj);

    createActionSummaryJson(actionStatObj, upgradeCount, upgSuccessCount, upgFailedCount, upgProgressCount);
    susmmaryJsonObj.insert("Upgrade", actionStatObj);

    QJsonDocument doc(susmmaryJsonObj);
    QString statsMsg(doc.toJson(QJsonDocument::Compact));
    diagnosticsData.prepend(statsMsg);
    return diagnosticsData;
}

void SDLMDiagnostics::updateCVTMSGStatusCount(const QString& statusStr,
        qint64& successCount, qint64& failedCount, qint64& progressCount) {
    if(statusStr.compare(CVTMSG_PROCESS_SUCCESS) == 0){
        successCount++;
    } else if(statusStr.compare(CVTMSG_PROCESS_FAILED) == 0){
        failedCount++;
    } else {
        progressCount++;
    }
}

QString SDLMDiagnostics::getJsonString(
        const SDLMDiagnostics& diagnosticsEle) {
    QString jsonString;
    QJsonObject jsonObj;

    jsonObj.insert("PackageId", diagnosticsEle.m_packageId);
    jsonObj.insert("PackageVersion", diagnosticsEle.m_packageVersion);
    jsonObj.insert("ProtocolType", diagnosticsEle.m_protocolType);
    jsonObj.insert("Action", convertCVTMSGActionToString(diagnosticsEle.m_cvtActionType));
    jsonObj.insert("Status", diagnosticsEle.m_cvtMsgProcessStatus);
    jsonObj.insert("Date", diagnosticsEle.m_processedDate);
    jsonObj.insert("TimeConsumed", diagnosticsEle.m_timeTakenForProcess);
    jsonObj.insert("Remarks", diagnosticsEle.m_remarks);

    QJsonDocument doc(jsonObj);
    jsonString = doc.toJson(QJsonDocument::Compact);

    return jsonString;
}

void SDLMDiagnostics::createActionSummaryJson(QJsonObject& actiObj, int count, int success, int failed, int progress) {
    actiObj.insert("Total", count);
    actiObj.insert("Success", success);
    actiObj.insert("Failed", failed);
    actiObj.insert("Progress", progress);
}
