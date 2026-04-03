/******************************************************************************
 *  Copyright (C) 2013 – 2020 by David Baum <david.baum@naraesk.eu>           *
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

#include "OllamaTest.h"

/// @brief Test case for querying the Ollama API to ensure it returns expected results.
void OllamaTest::ollamaQueryTest() {
    QNetworkAccessManager manager;
    QNetworkRequest request;
    request.setUrl(QUrl(QStringLiteral("http://localhost:11434/api/generate")));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));

    QJsonObject json;
    json.insert(QStringLiteral("model"), QStringLiteral("gemma3:270m"));
    json.insert(QStringLiteral("prompt"), QStringLiteral("What is the capital of France, give me the city name only in the reply"));
    json.insert(QStringLiteral("stream"), false);
    QJsonDocument doc(json);

    QEventLoop loop;
    QNetworkReply *reply = manager.post(request, doc.toJson(QJsonDocument::Compact));
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();

    QVERIFY2(reply->error() == QNetworkReply::NoError, qPrintable(QStringLiteral("Ollama request failed: ") + reply->errorString()));

    QString response = QString::fromUtf8(reply->readAll());
    reply->deleteLater();

    QJsonObject responseJson = QJsonDocument::fromJson(response.toUtf8()).object();
    QString result = responseJson.value(QStringLiteral("response")).toString();

    QVERIFY2(!result.isEmpty(), "Ollama response was empty");
    QVERIFY2(result.contains(QStringLiteral("Paris"), Qt::CaseInsensitive), qPrintable(QStringLiteral("Response does not contain 'Paris': ") + result));
}

QTEST_MAIN(OllamaTest)