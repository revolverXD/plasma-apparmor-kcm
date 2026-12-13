// SPDX-License-Identifier: GPL-2.0-or-later
#include "kcm_apparmor.h"

#include <KPluginFactory>

#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QVariantMap>

#ifndef APPARMOR_HELPER_PATH
#define APPARMOR_HELPER_PATH "/usr/libexec/plasma-apparmor-helper"
#endif

K_PLUGIN_CLASS_WITH_JSON(AppArmorKcm, "../kcm_apparmor.json")

namespace {

QString readTrimmedFile(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return {};
    }
    return QString::fromUtf8(f.readAll()).trimmed();
}

bool checkSystemctl(const QString &subcmd)
{
    QProcess p;
    p.start(QStringLiteral("systemctl"), {subcmd, QStringLiteral("--quiet"), QStringLiteral("apparmor.service")});
    return p.waitForFinished(3000) && p.exitCode() == 0;
}

QString extractField(const QString &line, const QString &key)
{
    const QRegularExpression re(key + QStringLiteral("=\"([^\"]*)\""));
    const auto m = re.match(line);
    return m.hasMatch() ? m.captured(1) : QString();
}

} // namespace

AppArmorKcm::AppArmorKcm(QObject *parent, const KPluginMetaData &data)
    : KQuickConfigModule(parent, data)
{
    setButtons(NoAdditionalButton);
    refreshBasicStatus();
}

void AppArmorKcm::setBusy(bool b)
{
    if (m_busy != b) {
        m_busy = b;
        Q_EMIT busyChanged();
    }
}

void AppArmorKcm::setMessage(const QString &msg, bool isError)
{
    m_statusMessage = msg;
    m_statusError = isError;
    Q_EMIT messageChanged();
}

void AppArmorKcm::clearMessage()
{
    setMessage({}, false);
}

void AppArmorKcm::refreshBasicStatus()
{
    const QString enabledStr = readTrimmedFile(QStringLiteral("/sys/module/apparmor/parameters/enabled"));
    m_kernelEnabled = (enabledStr == QLatin1String("Y") || enabledStr == QLatin1String("1"));
    m_activeLsms = readTrimmedFile(QStringLiteral("/sys/kernel/security/lsm"));
    m_serviceActive = checkSystemctl(QStringLiteral("is-active"));
    m_serviceEnabled = checkSystemctl(QStringLiteral("is-enabled"));
    m_toolsInstalled = !QStandardPaths::findExecutable(QStringLiteral("aa-status")).isEmpty()
        || QFileInfo::exists(QStringLiteral("/usr/sbin/aa-status"))
        || QFileInfo::exists(QStringLiteral("/usr/bin/aa-status"));

    Q_EMIT statusChanged();
}

void AppArmorKcm::runHelper(const QStringList &args,
                            std::function<void(int, const QString &, const QString &)> callback)
{
    if (m_busy) {
        return;
    }
    setBusy(true);

    auto *proc = new QProcess(this);
    QStringList pkArgs;
    pkArgs << QStringLiteral(APPARMOR_HELPER_PATH);
    pkArgs.append(args);

    connect(proc, &QProcess::finished, this, [this, proc, callback](int exitCode, QProcess::ExitStatus exitStatus) {
        const QString out = QString::fromUtf8(proc->readAllStandardOutput());
        const QString err = QString::fromUtf8(proc->readAllStandardError()).trimmed();
        proc->deleteLater();
        setBusy(false);

        if (exitStatus != QProcess::NormalExit) {
            setMessage(QStringLiteral("Helper crashed or was terminated."), true);
            callback(-1, out, err);
            return;
        }
        if (exitCode == 126 || exitCode == 127) {
            // Polkit dismissed (126) or pkexec/helper missing (127)
            if (exitCode == 126) {
                setMessage(QStringLiteral("Authentication cancelled."), false);
            } else {
                setMessage(err.isEmpty() ? QStringLiteral("Required AppArmor tool or helper not found.") : err, true);
            }
            callback(exitCode, out, err);
            return;
        }
        callback(exitCode, out, err);
    });

    connect(proc, &QProcess::errorOccurred, this, [this, proc, callback](QProcess::ProcessError) {
        const QString err = proc->errorString();
        proc->deleteLater();
        setBusy(false);
        setMessage(QStringLiteral("Failed to launch pkexec: %1").arg(err), true);
        callback(-1, {}, err);
    });

    proc->start(QStringLiteral("pkexec"), pkArgs);
}

void AppArmorKcm::refreshPrivilegedStatus()
{
    refreshBasicStatus();
    if (!m_kernelEnabled) {
        setMessage(QStringLiteral("AppArmor is not enabled in the running kernel."), true);
        return;
    }
    runHelper({QStringLiteral("status")}, [this](int code, const QString &out, const QString &err) {
        if (code != 0) {
            if (code != 126 && code != 127) {
                setMessage(err.isEmpty() ? QStringLiteral("aa-status failed (code %1)").arg(code) : err, true);
            }
            return;
        }
        parseAaStatusJson(out.toUtf8());
        m_unlocked = true;
        Q_EMIT dataChanged();
        setMessage(QStringLiteral("Loaded %1 profiles (%2 enforce, %3 complain).")
                       .arg(m_profiles.size())
                       .arg(m_enforceCount)
                       .arg(m_complainCount),
                   false);
    });
}

void AppArmorKcm::parseAaStatusJson(const QByteArray &jsonData)
{
    m_profiles.clear();
    m_processes.clear();
    m_enforceCount = 0;
    m_complainCount = 0;
    m_otherProfileCount = 0;
    m_confinedProcessCount = 0;
    m_unconfinedProcessCount = 0;

    QJsonParseError perr;
    const QJsonDocument doc = QJsonDocument::fromJson(jsonData, &perr);
    if (perr.error != QJsonParseError::NoError || !doc.isObject()) {
        setMessage(QStringLiteral("Failed to parse aa-status JSON: %1").arg(perr.errorString()), true);
        return;
    }

    const QJsonObject root = doc.object();
    const QJsonObject profilesObj = root.value(QStringLiteral("profiles")).toObject();
    const QJsonObject processesObj = root.value(QStringLiteral("processes")).toObject();

    // Count processes per profile and build process list
    QHash<QString, int> procCountByProfile;
    for (auto it = processesObj.constBegin(); it != processesObj.constEnd(); ++it) {
        const QString exe = it.key();
        const QJsonArray arr = it.value().toArray();
        for (const QJsonValue &val : arr) {
            const QJsonObject po = val.toObject();
            const QString prof = po.value(QStringLiteral("profile")).toString();
            const QString pid = po.value(QStringLiteral("pid")).toString();
            const QString st = po.value(QStringLiteral("status")).toString();

            if (st == QLatin1String("unconfined")) {
                m_unconfinedProcessCount++;
            } else {
                m_confinedProcessCount++;
            }
            procCountByProfile[prof] = procCountByProfile.value(prof, 0) + 1;

            QVariantMap pmap;
            pmap.insert(QStringLiteral("exe"), exe);
            pmap.insert(QStringLiteral("profile"), prof);
            pmap.insert(QStringLiteral("pid"), pid);
            pmap.insert(QStringLiteral("status"), st);
            m_processes.append(pmap);
        }
    }

    QStringList names = profilesObj.keys();
    names.sort(Qt::CaseInsensitive);
    for (const QString &name : names) {
        const QString mode = profilesObj.value(name).toString();
        if (mode == QLatin1String("enforce")) {
            m_enforceCount++;
        } else if (mode == QLatin1String("complain")) {
            m_complainCount++;
        } else {
            m_otherProfileCount++;
        }

        const bool isSubprofile = name.contains(QLatin1String("//"));
        QVariantMap map;
        map.insert(QStringLiteral("name"), name);
        map.insert(QStringLiteral("mode"), mode);
        map.insert(QStringLiteral("processCount"), procCountByProfile.value(name, 0));
        map.insert(QStringLiteral("modifiable"), !isSubprofile);
        m_profiles.append(map);
    }
}

void AppArmorKcm::refreshDenials()
{
    runHelper({QStringLiteral("denials"), QStringLiteral("100")},
              [this](int code, const QString &out, const QString &err) {
                  if (code != 0) {
                      if (code != 126 && code != 127) {
                          setMessage(err.isEmpty() ? QStringLiteral("Failed to read audit denials.") : err, true);
                      }
                      return;
                  }
                  parseDenialsOutput(out);
                  Q_EMIT denialsChanged();
                  setMessage(m_denials.isEmpty()
                                 ? QStringLiteral("No AppArmor denials recorded in this boot.")
                                 : QStringLiteral("Found %1 AppArmor denial(s).").arg(m_denials.size()),
                             false);
              });
}

void AppArmorKcm::parseDenialsOutput(const QString &output)
{
    m_denials.clear();
    const QStringList lines = output.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    // Newest first
    for (int i = lines.size() - 1; i >= 0; --i) {
        const QString &line = lines.at(i);
        if (!line.contains(QLatin1String("apparmor=\"DENIED\""))) {
            continue;
        }
        QVariantMap d;
        const int sp = line.indexOf(QLatin1Char(' '));
        d.insert(QStringLiteral("time"), sp > 0 ? line.left(sp) : QString());
        d.insert(QStringLiteral("profile"), extractField(line, QStringLiteral("profile")));
        d.insert(QStringLiteral("operation"), extractField(line, QStringLiteral("operation")));
        d.insert(QStringLiteral("name"), extractField(line, QStringLiteral("name")));
        d.insert(QStringLiteral("requested"), extractField(line, QStringLiteral("requested_mask")));
        d.insert(QStringLiteral("denied"), extractField(line, QStringLiteral("denied_mask")));
        d.insert(QStringLiteral("comm"), extractField(line, QStringLiteral("comm")));
        d.insert(QStringLiteral("raw"), line);
        m_denials.append(d);
    }
}

void AppArmorKcm::refreshLogs()
{
    runHelper({QStringLiteral("logs"), QStringLiteral("200")},
              [this](int code, const QString &out, const QString &err) {
                  if (code != 0) {
                      if (code != 126 && code != 127) {
                          setMessage(err.isEmpty() ? QStringLiteral("Failed to read AppArmor logs.") : err, true);
                      }
                      return;
                  }
                  parseLogsOutput(out);
                  Q_EMIT logsChanged();
                  Q_EMIT denialsChanged();
                  setMessage(m_logs.isEmpty()
                                 ? QStringLiteral("No AppArmor audit entries recorded in this boot.")
                                 : QStringLiteral("Loaded %1 AppArmor log entries (%2 denied).")
                                       .arg(m_logs.size())
                                       .arg(m_deniedLogCount),
                             false);
              });
}

void AppArmorKcm::parseLogsOutput(const QString &output)
{
    m_logs.clear();
    m_denials.clear();
    m_deniedLogCount = 0;

    const QStringList lines = output.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    // Newest first
    for (int i = lines.size() - 1; i >= 0; --i) {
        const QString &line = lines.at(i);
        const QString event = extractField(line, QStringLiteral("apparmor"));
        if (event.isEmpty()) {
            continue;
        }
        QVariantMap entry;
        const int sp = line.indexOf(QLatin1Char(' '));
        entry.insert(QStringLiteral("time"), sp > 0 ? line.left(sp) : QString());
        entry.insert(QStringLiteral("event"), event);
        entry.insert(QStringLiteral("profile"), extractField(line, QStringLiteral("profile")));
        entry.insert(QStringLiteral("operation"), extractField(line, QStringLiteral("operation")));
        entry.insert(QStringLiteral("name"), extractField(line, QStringLiteral("name")));
        entry.insert(QStringLiteral("requested"), extractField(line, QStringLiteral("requested_mask")));
        entry.insert(QStringLiteral("denied"), extractField(line, QStringLiteral("denied_mask")));
        entry.insert(QStringLiteral("comm"), extractField(line, QStringLiteral("comm")));
        entry.insert(QStringLiteral("raw"), line);
        m_logs.append(entry);

        if (event == QLatin1String("DENIED")) {
            m_deniedLogCount++;
            m_denials.append(entry);
        }
    }
}

void AppArmorKcm::setProfileMode(const QString &profile, const QString &mode)
{
    if (mode != QLatin1String("enforce") && mode != QLatin1String("complain") && mode != QLatin1String("disable")) {
        return;
    }
    runHelper({mode, profile}, [this, profile, mode](int code, const QString &out, const QString &err) {
        if (code != 0) {
            if (code != 126 && code != 127) {
                const QString detail = err.isEmpty() ? out.trimmed() : err;
                setMessage(QStringLiteral("Failed to set %1 to %2: %3").arg(profile, mode, detail), true);
            }
            return;
        }
        setMessage(QStringLiteral("Set %1 to %2.").arg(profile, mode), false);
        refreshPrivilegedStatus();
    });
}

void AppArmorKcm::reloadAllProfiles()
{
    runHelper({QStringLiteral("reload")}, [this](int code, const QString &out, const QString &err) {
        if (code != 0) {
            if (code != 126 && code != 127) {
                const QString detail = err.isEmpty() ? out.trimmed() : err;
                setMessage(QStringLiteral("Reload failed: %1").arg(detail), true);
            }
            return;
        }
        setMessage(QStringLiteral("Reloaded AppArmor profiles."), false);
        refreshPrivilegedStatus();
    });
}

void AppArmorKcm::toggleServiceEnabled(bool enable)
{
    const QString cmd = enable ? QStringLiteral("service-enable") : QStringLiteral("service-disable");
    runHelper({cmd}, [this, enable](int code, const QString &, const QString &err) {
        refreshBasicStatus();
        if (code != 0) {
            if (code != 126 && code != 127) {
                setMessage(err.isEmpty() ? QStringLiteral("Failed to update apparmor.service.") : err, true);
            }
            return;
        }
        setMessage(enable ? QStringLiteral("Enabled apparmor.service.") : QStringLiteral("Disabled apparmor.service."),
                   false);
    });
}

#include "kcm_apparmor.moc"
