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
#include <QTimer>
#include <QUrl>

K_PLUGIN_CLASS_WITH_JSON(Ollama, "plasma-runner-ollama.json")

/// @brief Constructor for the Ollama runner. Initializes the runner with the given parent and metadata.
/// @param parent The parent object.
/// @param metaData The plugin metadata.
Ollama::Ollama(QObject *parent, const KPluginMetaData &metaData): KRunner::AbstractRunner(parent, metaData) {

    KRunner::Action copy(QStringLiteral("copy"),
                         QStringLiteral("edit-copy"),
                         QStringLiteral("Copy to Clipboard"));

    m_actions = {copy};

    // Add a syntax that matches any query ending with a question mark, allowing users to ask questions to Ollama.
    addSyntax(KRunner::RunnerSyntax(QString::fromLatin1("%1:q:").arg(i18n("?")),
                                     i18n("Ask ollama a question (e.g. 'what is the capital of France?')")));

    m_configWatcher = KConfigWatcher::create(KSharedConfig::openConfig(QStringLiteral("krunnerrc")));
    connect(m_configWatcher.data(), &KConfigWatcher::configChanged, this, &Ollama::reloadConfiguration);
}

/// @brief Matches the user query against the Ollama runner syntax and generates a response using the Ollama API if the query ends with a question mark.
/// @param context The runner context containing the user query and other information.
void Ollama::match(KRunner::RunnerContext &context) {
    const QString term = context.query();

    if (term.endsWith(QStringLiteral("?"))) {
        QString queryText = term.mid(0, term.length() - 1).trimmed();

        // Basic validation before making the API call
        if (queryText.isEmpty()) return;
        if (!context.isValid()) return;
        if (m_ollamaModel.isEmpty()) return;

        // Prepare the JSON payload for the API request
        QJsonObject json;
        json.insert(QStringLiteral("model"), m_ollamaModel);
        json.insert(QStringLiteral("prompt"), queryText);
        json.insert(QStringLiteral("stream"), false);
        json.insert(QStringLiteral("system"), m_ollamaSystem);
        json.insert(QStringLiteral("raw"), m_ollamaRaw);
        json.insert(QStringLiteral("think"), m_ollamaThink);

        QJsonDocument doc(json);

        // Make the API request to Ollama
        QNetworkAccessManager manager;
        QNetworkRequest request;
        QString url = QStringLiteral("http://%1:%2/api/generate").arg(m_ollamaAddress, m_ollamaPort);
        request.setUrl(QUrl(url));
        request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));

        QNetworkReply *reply = manager.post(request, doc.toJson(QJsonDocument::Compact));

        // Use a local event loop to wait for the response with a configurable timeout
        QEventLoop loop;
        connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);

        QTimer timeoutTimer;
        timeoutTimer.setSingleShot(true);
        timeoutTimer.setInterval(m_ollamaTimeout * 1000);
        connect(&timeoutTimer, &QTimer::timeout, &loop, &QEventLoop::quit);
        timeoutTimer.start();

        // Execute the event loop
        loop.exec();

        // Check if we timed out
        bool timedOut = !timeoutTimer.isActive();
        timeoutTimer.stop();

        QString result;
        if (!timedOut && reply->error() == QNetworkReply::NoError) {
            QString response = QString::fromUtf8(reply->readAll());

            QJsonObject responseJson = QJsonDocument::fromJson(response.toUtf8()).object();
            result = responseJson.value(QStringLiteral("response")).toString();

            // Handle streaming responses (concatenate multiple JSON objects)
            if (result.isEmpty()) {
                QString fullResponse;
                QStringList lines = response.split(QStringLiteral("\n"), Qt::SkipEmptyParts);
                for (const QString &line : lines) {
                    QJsonObject lineJson = QJsonDocument::fromJson(line.toUtf8()).object();
                    fullResponse += lineJson.value(QStringLiteral("response")).toString();
                }
                result = fullResponse;
            }
        }

        reply->deleteLater();

        // Create a match with the result and add it to the context
        KRunner::QueryMatch match(this);
        if (timedOut) {
            match.setText(i18n("Request timed out after %1 seconds").arg(m_ollamaTimeout));
        } else if (result.isEmpty()) {
            match.setText(i18n("Error connecting to Ollama, check the address and model are correct"));
        } else {
            match.setText(result);
        }
        match.setMultiLine(true);
        match.setRelevance(1.0);
        match.setActions(m_actions);
        context.addMatch(match);
        return;
    }
}

/// @brief Executes the action associated with a query match, which in this case copies the response text to the clipboard.
/// @param context The runner context containing the user query and other information.
/// @param match The query match containing the response text.
void Ollama::run(const KRunner::RunnerContext &context, const KRunner::QueryMatch &match) {
    Q_UNUSED(context);
    QGuiApplication::clipboard()->setText(match.text());
}

/// @brief Reloads the configuration from the config file.
void Ollama::reloadConfiguration() {
    qDebug() << "reloadConfiguration called";
    auto grp = config();

    m_ollamaModel = grp.readEntry(CONFIG_OLLAMA_MODEL, QString());
    m_ollamaAddress = grp.readEntry(CONFIG_OLLAMA_ADDRESS, QStringLiteral("localhost"));
    m_ollamaPort = grp.readEntry(CONFIG_OLLAMA_PORT, QStringLiteral("11434"));
    m_ollamaSystem = grp.readEntry(CONFIG_OLLAMA_SYSTEM, QString());
    m_ollamaRaw = grp.readEntry(CONFIG_OLLAMA_RAW, false);
    m_ollamaThink = grp.readEntry(CONFIG_OLLAMA_THINK, false);
    m_ollamaTimeout = grp.readEntry(CONFIG_OLLAMA_TIMEOUT, 60);

    qDebug() << "Config loaded - Model:" << m_ollamaModel << "Address:" << m_ollamaAddress << "Port:" << m_ollamaPort
             << "System:" << m_ollamaSystem << "Raw:" << m_ollamaRaw << "Think:" << m_ollamaThink << "Timeout:" << m_ollamaTimeout;
}

/// @brief Destructor for the Ollama class.
Ollama::~Ollama() {
}

#include "Ollama.moc"
