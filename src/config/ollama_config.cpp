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

#include "ollama_config.h"
#include <KSharedConfig>
#include <KConfigGroup>
#include <KPluginFactory>
#include <QtDebug>
#include <QtWidgets/QGridLayout>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrl>

K_PLUGIN_CLASS_WITH_JSON(OllamaConfig, "kcm_krunner_ollama.json")

OllamaConfigForm::OllamaConfigForm(QWidget *parent) : QWidget(parent) {
    setupUi(this);
}

OllamaConfig::OllamaConfig(QObject *parent, const KPluginMetaData &metaData) :
        KCModule(parent, metaData) {
    m_ui = new OllamaConfigForm(widget());
    QGridLayout *layout = new QGridLayout(widget());
    layout->addWidget(m_ui, 0, 0);

    warningHandler();

    fetchOllamaModels();

    connect(m_ui->ollamaModels, &QComboBox::currentTextChanged, this, [this]() { setNeedsSave(true); });
    connect(m_ui->ollamaAddress, &QLineEdit::textChanged, this, [this]() { setNeedsSave(true); });
    connect(m_ui->ollamaPort, &QLineEdit::textChanged, this, [this]() { setNeedsSave(true); });
}

void OllamaConfig::fetchOllamaModels() {
    QNetworkAccessManager *manager = new QNetworkAccessManager(this);
    QNetworkRequest request;
    QString address = m_ui->ollamaAddress->text();
    QString port = m_ui->ollamaPort->text();
    QString url = QStringLiteral("http://%1:%2/api/tags").arg(address, port);
    request.setUrl(QUrl(url));
    QNetworkReply *reply = manager->get(request);

    connect(reply, &QNetworkReply::finished, this, [this, reply, manager]() {
        if (reply->error() == QNetworkReply::NoError) {
            QByteArray data = reply->readAll();
            QJsonDocument doc = QJsonDocument::fromJson(data);
            QJsonObject json = doc.object();
            QJsonArray models = json.value(QStringLiteral("models")).toArray();

            QStringList modelNames;
            for (const QJsonValue &model : models) {
                modelNames.append(model.toObject().value(QStringLiteral("name")).toString());
            }

            if (modelNames.isEmpty()) {
                modelNames.append(QStringLiteral("gemma3:1b"));
            }

            m_ui->ollamaModels->clear();
            m_ui->ollamaModels->addItems(modelNames);
        } else {
            m_ui->ollamaModels->clear();
            m_ui->ollamaModels->addItem(QStringLiteral("gemma3:1b"));
        }
        reply->deleteLater();
        manager->deleteLater();
    });
}

void OllamaConfig::load() {
    KCModule::load();

    KSharedConfig::Ptr cfg = KSharedConfig::openConfig(QStringLiteral("krunnerrc"));
    KConfigGroup grp = cfg->group(QStringLiteral("Runners"));
    grp = KConfigGroup(&grp, QStringLiteral("krunner_ollama"));
    
    QString savedModel = grp.readEntry(CONFIG_OLLAMA_MODEL, QStringLiteral("gemma3:270m"));
    int modelIndex = m_ui->ollamaModels->findText(savedModel);
    if (modelIndex >= 0) {
        m_ui->ollamaModels->setCurrentIndex(modelIndex);
    } else if (m_ui->ollamaModels->count() > 0) {
        m_ui->ollamaModels->setCurrentIndex(0);
    }

    QString savedAddress = grp.readEntry(CONFIG_OLLAMA_ADDRESS, QStringLiteral("localhost"));
    m_ui->ollamaAddress->setText(savedAddress);

    QString savedPort = grp.readEntry(CONFIG_OLLAMA_PORT, QStringLiteral("11434"));
    m_ui->ollamaPort->setText(savedPort);
}

void OllamaConfig::save() {
    KCModule::save();

    KSharedConfig::Ptr cfg = KSharedConfig::openConfig(QStringLiteral("krunnerrc"));
    KConfigGroup grp = cfg->group(QStringLiteral("Runners"));
    grp = KConfigGroup(&grp, QStringLiteral("krunner_ollama"));
    
    qDebug() << "Saving config - Model:" << m_ui->ollamaModels->currentText() 
             << "Address:" << m_ui->ollamaAddress->text() 
             << "Port:" << m_ui->ollamaPort->text();
    
    grp.writeEntry(CONFIG_OLLAMA_MODEL, m_ui->ollamaModels->currentText(), KConfigBase::Notify);
    grp.writeEntry(CONFIG_OLLAMA_ADDRESS, m_ui->ollamaAddress->text(), KConfigBase::Notify);
    grp.writeEntry(CONFIG_OLLAMA_PORT, m_ui->ollamaPort->text(), KConfigBase::Notify);
    
    qDebug() << "Config written, syncing...";
    cfg->sync();
    qDebug() << "Config synced";
}

void OllamaConfig::warningHandler() {

}

#include "ollama_config.moc"
