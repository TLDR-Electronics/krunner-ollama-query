/******************************************************************************
 *  Copyright (C) 2013 – 2018 by David Baum <david.baum@naraesk.eu>           *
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

#include "Translator.h"
#include "config/config_keys.h"
#include "Parser.h"
#include <src/TranslateShellProcess.h>
#include <KLocalizedString>
#include <QGuiApplication>
#include <QtNetwork/QNetworkReply>
#include <QClipboard>
#include <KConfig>
#include <KConfigGroup>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrl>

K_PLUGIN_CLASS_WITH_JSON(Translator, "plasma-runner-translator.json")

Translator::Translator(QObject *parent, const KPluginMetaData &metaData)
        : KRunner::AbstractRunner(parent, metaData) {
    KRunner::Action copy(QStringLiteral("copy"),
                         QStringLiteral("edit-copy"),
                         QStringLiteral("Copy to Clipboard"));
    KRunner::Action play(QStringLiteral("play"),
                         QStringLiteral("media-playback-start"),
                         QStringLiteral("Play audio"));
    actions = {copy, play};
    addSyntax(KRunner::RunnerSyntax(QString::fromLatin1("%1:q:").arg(i18n("?")),
                                     i18n("Ask ollama a question (e.g. 'what is the capital of France?')")));
    languages.initialize();
    parser.setRepository(&languages);
}

void Translator::match(KRunner::RunnerContext &context) {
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
        request.setUrl(QUrl(QStringLiteral("http://localhost:11434/api/generate")));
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
        match.setRelevance(1.0);
        match.setActions(actions);
        context.addMatch(match);
        return;
    }
}

void Translator::run(const KRunner::RunnerContext &context, const KRunner::QueryMatch &match) {
    Q_UNUSED(context);
    QGuiApplication::clipboard()->setText(match.text());
    if (match.selectedAction() && match.selectedAction().id() == QLatin1String("play")) {
        TranslateShellProcess process;
        process.play(match.text());
    }
}

void Translator::reloadConfiguration() {
    auto grp = config();

    m_ollamaModel = grp.readEntry(CONFIG_OLLAMA_MODEL, QStringLiteral("gemma3:1b"));

}

Translator::~Translator() {
}

#include "Translator.moc"
