// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <KQuickConfigModule>
#include <QProcess>
#include <QString>
#include <QStringList>
#include <QVariantList>

class AppArmorKcm : public KQuickConfigModule
{
    Q_OBJECT

    Q_PROPERTY(bool kernelEnabled READ kernelEnabled NOTIFY statusChanged)
    Q_PROPERTY(QString activeLsms READ activeLsms NOTIFY statusChanged)
    Q_PROPERTY(bool serviceActive READ serviceActive NOTIFY statusChanged)
    Q_PROPERTY(bool serviceEnabled READ serviceEnabled NOTIFY statusChanged)
    Q_PROPERTY(bool toolsInstalled READ toolsInstalled NOTIFY statusChanged)

    Q_PROPERTY(bool unlocked READ unlocked NOTIFY dataChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY messageChanged)
    Q_PROPERTY(bool statusError READ statusError NOTIFY messageChanged)

    Q_PROPERTY(int enforceCount READ enforceCount NOTIFY dataChanged)
    Q_PROPERTY(int complainCount READ complainCount NOTIFY dataChanged)
    Q_PROPERTY(int otherProfileCount READ otherProfileCount NOTIFY dataChanged)
    Q_PROPERTY(int confinedProcessCount READ confinedProcessCount NOTIFY dataChanged)
    Q_PROPERTY(int unconfinedProcessCount READ unconfinedProcessCount NOTIFY dataChanged)

    Q_PROPERTY(QVariantList profiles READ profiles NOTIFY dataChanged)
    Q_PROPERTY(QVariantList processes READ processes NOTIFY dataChanged)
    Q_PROPERTY(QVariantList denials READ denials NOTIFY denialsChanged)
    Q_PROPERTY(QVariantList logs READ logs NOTIFY logsChanged)
    Q_PROPERTY(int deniedLogCount READ deniedLogCount NOTIFY logsChanged)

public:
    explicit AppArmorKcm(QObject *parent, const KPluginMetaData &data);

    bool kernelEnabled() const { return m_kernelEnabled; }
    QString activeLsms() const { return m_activeLsms; }
    bool serviceActive() const { return m_serviceActive; }
    bool serviceEnabled() const { return m_serviceEnabled; }
    bool toolsInstalled() const { return m_toolsInstalled; }

    bool unlocked() const { return m_unlocked; }
    bool busy() const { return m_busy; }
    QString statusMessage() const { return m_statusMessage; }
    bool statusError() const { return m_statusError; }

    int enforceCount() const { return m_enforceCount; }
    int complainCount() const { return m_complainCount; }
    int otherProfileCount() const { return m_otherProfileCount; }
    int confinedProcessCount() const { return m_confinedProcessCount; }
    int unconfinedProcessCount() const { return m_unconfinedProcessCount; }

    QVariantList profiles() const { return m_profiles; }
    QVariantList processes() const { return m_processes; }
    QVariantList denials() const { return m_denials; }
    QVariantList logs() const { return m_logs; }
    int deniedLogCount() const { return m_deniedLogCount; }

    Q_INVOKABLE void refreshBasicStatus();
    Q_INVOKABLE void refreshPrivilegedStatus();
    Q_INVOKABLE void refreshDenials();
    Q_INVOKABLE void refreshLogs();
    Q_INVOKABLE void setProfileMode(const QString &profile, const QString &mode);
    Q_INVOKABLE void reloadAllProfiles();
    Q_INVOKABLE void toggleServiceEnabled(bool enable);
    Q_INVOKABLE void clearMessage();

Q_SIGNALS:
    void statusChanged();
    void dataChanged();
    void denialsChanged();
    void logsChanged();
    void busyChanged();
    void messageChanged();

private:
    void runHelper(const QStringList &args, std::function<void(int, const QString &, const QString &)> callback);
    void parseAaStatusJson(const QByteArray &jsonData);
    void parseDenialsOutput(const QString &output);
    void parseLogsOutput(const QString &output);
    void setBusy(bool b);
    void setMessage(const QString &msg, bool isError = false);

    bool m_kernelEnabled = false;
    QString m_activeLsms;
    bool m_serviceActive = false;
    bool m_serviceEnabled = false;
    bool m_toolsInstalled = false;

    bool m_unlocked = false;
    bool m_busy = false;
    QString m_statusMessage;
    bool m_statusError = false;

    int m_enforceCount = 0;
    int m_complainCount = 0;
    int m_otherProfileCount = 0;
    int m_confinedProcessCount = 0;
    int m_unconfinedProcessCount = 0;

    QVariantList m_profiles;
    QVariantList m_processes;
    QVariantList m_denials;
    QVariantList m_logs;
    int m_deniedLogCount = 0;
};
