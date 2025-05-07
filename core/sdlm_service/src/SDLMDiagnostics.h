/*
 * Copyright Synamedia, All rights reserved
 */

/*
SDLMDiagnostics
=============
This class is introduce for SDLM Service Diagnostics, it contains each CVT Message information and their operations
*/

#ifndef SDLMDIAGNOSTICS_H_
#define SDLMDIAGNOSTCIS_H_

#include <QObject>

#include "SDLMServiceEnumurations.h"

class SDLMDiagnostics: public QObject {
    Q_OBJECT
public:
    SDLMDiagnostics();
    SDLMDiagnostics(const SDLMDiagnostics &otherObj);
    virtual ~SDLMDiagnostics();

    void resetData();

    SDLMServiceEnums::CVTMSG_ACTION_TYPE getCvtActionType() const;
    void setCvtActionType(SDLMServiceEnums::CVTMSG_ACTION_TYPE cvtActionType);
    QString getCvtMsgProcessStatus() const;
    void setCvtMsgProcessStatus(QString cvtMsgProcessStatus);
    const QString& getPackageId() const;
    void setPackageId(const QString& packageId);
    const QString& getPackageVersion() const;
    void setPackageVersion(const QString& packageVersion);
    const QString& getProcessedDate() const;
    void setProcessedDate(const QString& processedDate);
    const QString& getProtocolType() const;
    void setProtocolType(const QString& protocolType);
    SDLMServiceEnums::eSDLM_Service_DownloadSubstates getSdlmSubstate() const;
    void setSdlmSubstate(SDLMServiceEnums::eSDLM_Service_DownloadSubstates sdlmSubstate);
    SDLMServiceEnums::eSDLM_Service_Superstate getSdlmSuperstate() const;
    void setSdlmSuperstate(SDLMServiceEnums::eSDLM_Service_Superstate sdlmSuperstate);
    qint64 getTimeTakenForProcess() const;
    void setTimeTakenForProcess(qint64 timeTakenForProcess);
    const QString& getRemarks() const;
    void setRemarks(const QString& remarks);

//    void displayItem(const SDLMDiagnostics &diagnosticData);
    /**
     * @brief displaySDLMDiagnostics, displays the diagnostics information
     * @param QMultiMap <QString, SDLMDiagnostics>, holds all CVT Msgs process status info of package vice list
     * @return
     */
    void displaySDLMDiagnostics(const QMultiMap <QString, SDLMDiagnostics> &diagnosticElements);
    /**
     * @brief getSDLMDiagnosticsData, returns the system online status
     * @param QMultiMap <QString, SDLMDiagnostics>, holds all CVT Msgs process status info of package vice list
     * @return QStringList
     */
    QStringList getSDLMDiagnosticsData(const QMultiMap <QString, SDLMDiagnostics> &diagnosticElements);
    /**
     * @brief updateCVTMSGStatusCount, increment status(Success/failed/progress) count based on status string
     * @param statusStr,
     * @param successCount,
     * @param progressCount,
     * @param statusStr,
     * @return
     */
    void updateCVTMSGStatusCount(const QString &statusStr, qint64 &successCount, qint64 &failedCount, qint64 &progressCount);

    /**
     * @brief getJsonString, create json obj from SDLMDiagnostics data and converts it into string
     * @param diagnosticsEle,
     * @return
     */
    QString getJsonString(const SDLMDiagnostics &diagnosticsEle);
    /**
     * @brief createActionSummaryJson, create action summary json object
     * @param count, total count
     * @param success, success count
     * @param failed, failed count
     * @param progress, progress count
     */
    void createActionSummaryJson(QJsonObject &actiObj, int count, int success, int failed, int progress);

private:
    QString m_packageId; //holds package id
    QString m_packageVersion; //holds package version
    QString m_protocolType; //holds source type
    qint64 m_timeTakenForProcess; //holds time taken to process the CVT msg info in MilliSeconds
    QString m_processedDate; //holds the info about CVT Msg processed date and time
    QString m_remarks; //holds CVT Msg status in detailed
    SDLMServiceEnums::CVTMSG_ACTION_TYPE m_cvtActionType; //holds CVT Msg action, either in INSTALL, UNINSTALL or UPGRADE
    QString m_cvtMsgProcessStatus; //holds CVT Msg processed status either in SUCCESS or FAILED
    SDLMServiceEnums::eSDLM_Service_Superstate m_sdlmSuperstate;
    SDLMServiceEnums::eSDLM_Service_DownloadSubstates m_sdlmSubstate;
};

#endif /* SDLMDIAGNOSTICS_H_ */
