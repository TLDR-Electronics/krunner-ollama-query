/******************************************************************************
 *  Copyright (C) 2013 – 2018 by David Baum <david.baum@naraesk.eu>           *
 *  Copyright (C) 2026 by Daniel Wood <aardwolfdigital@gmail.com>             *
 *                                                                            *
 *  This library is free software; you can redistribute it and/or modify      *
 *  it under the terms of the GNU Lesser General Public License as published  *
 *  by the Free Software Foundation; either version 2 of the License or (at   *
 *  your option) any later version.                                           *
 *                                                                            *
 *  This library is distributed in the hope that it will be useful,           *
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of            *
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU         *
 *  Library General Public License for more details.                          *
 *                                                                            *
 *  You should have received a copy of the GNU Lesser General Public License  *
 *  along with this library; see the file COPYING.LIB.                        *
 *  If not, see <http://www.gnu.org/licenses/>.                               *
 *****************************************************************************/

#include "config/config_keys.h"
#include "Ollama.h"
#include <KConfig>
#include <KConfigGroup>
#include <KConfigWatcher>
#include <KSharedConfig>
#include <KLocalizedString>
#include <QClipboard>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QtNetwork/QNetworkReply>
#include <QUrl>

K_PLUGIN_CLASS_WITH_JSON(Ollama, "plasma-runner-ollama.json")

Ollama::Ollama(QObject *parent, const KPluginMetaData &metaData): KRunner::AbstractRunner(parent, metaData) {
    KRunner::Action copy(QStringLiteral("copy"),
                         QStringLiteral("edit-copy"),
                         QStringLiteral("Copy to Clipboard"));

    actions = {copy};

    addSyntax(KRunner::RunnerSyntax(QString::fromLatin1("%1:q:").arg(i18n("?")),
                                     i18n("Ask ollama a question (e.g. 'what is the capital of France?')")));

    m_configWatcher = KConfigWatcher::create(KSharedConfig::openConfig(QStringLiteral("krunnerrc")));
    connect(m_configWatcher.data(), &KConfigWatcher::configChanged, this, &Ollama::reloadConfiguration);
}

void Ollama::match(KRunner::RunnerContext &context) {
    const QString term = context.query();

    if (term.endsWith(QStringLiteral("?"))) {
        QString queryText = term.mid(0, term.length() - 1).trimmed();
        if (queryText.isEmpty()) return;
        if (!context.isValid()) return;

        QJsonObject json;
        json.insert(QStringLiteral("model"), m_ollamaModel);
        json.insert(QStringLiteral("prompt"), queryText);
        json.insert(QStringLiteral("stream"), false);
        QJsonDocument doc(json);

        QNetworkAccessManager *manager = new QNetworkAccessManager(this);
        QNetworkRequest request;
        QString url = QStringLiteral("http://%1:%2/api/generate").arg(m_ollamaAddress, m_ollamaPort);
        request.setUrl(QUrl(url));
        request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));

        QEventLoop loop;
        QNetworkReply *reply = manager->post(request, doc.toJson(QJsonDocument::Compact));
        QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
        loop.exec();

        QString response = QString::fromUtf8(reply->readAll());
        reply->deleteLater();
        manager->deleteLater();

        QString result;
        QJsonObject responseJson = QJsonDocument::fromJson(response.toUtf8()).object();
        result = responseJson.value(QStringLiteral("response")).toString();

        if (result.isEmpty()) {
            QString fullResponse;
            QStringList lines = response.split(QStringLiteral("\n"), Qt::SkipEmptyParts);
            for (const QString &line : lines) {
                QJsonObject lineJson = QJsonDocument::fromJson(line.toUtf8()).object();
                fullResponse += lineJson.value(QStringLiteral("response")).toString();
            }
            result = fullResponse;
        }

        KRunner::QueryMatch match(this);
        match.setText(result);
        match.setMultiLine(true);
        match.setRelevance(1.0);
        match.setActions(actions);
        context.addMatch(match);
        return;
    }
}

void Ollama::run(const KRunner::RunnerContext &context, const KRunner::QueryMatch &match) {
    Q_UNUSED(context);
    QGuiApplication::clipboard()->setText(match.text());
}

void Ollama::reloadConfiguration() {
    qDebug() << "reloadConfiguration called";
    auto grp = config();

    m_ollamaModel = grp.readEntry(CONFIG_OLLAMA_MODEL, QStringLiteral("gemma3:1b"));
    m_ollamaAddress = grp.readEntry(CONFIG_OLLAMA_ADDRESS, QStringLiteral("localhost"));
    m_ollamaPort = grp.readEntry(CONFIG_OLLAMA_PORT, QStringLiteral("11434"));
    
    qDebug() << "Config loaded - Model:" << m_ollamaModel << "Address:" << m_ollamaAddress << "Port:" << m_ollamaPort;
}

Ollama::~Ollama() {
}

#include "Ollama.moc"
