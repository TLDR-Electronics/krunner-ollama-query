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
#include <QCheckBox>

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
    connect(m_ui->ollamaSystem, &QLineEdit::textChanged, this, [this]() { setNeedsSave(true); });
    connect(m_ui->ollamaRaw, &QCheckBox::checkStateChanged, this, [this]() { setNeedsSave(true); });
    connect(m_ui->ollamaThink, &QCheckBox::checkStateChanged, this, [this]() { setNeedsSave(true); });
    connect(m_ui->ollamaTimeout, &QSpinBox::valueChanged, this, [this]() { setNeedsSave(true); });
    connect(m_ui->ollamaConnect, &QPushButton::clicked, this, &OllamaConfig::testConnection);
}

/// @brief Fetches the list of available Ollama models from the API and populates the model selection combo box.
/// @details This function makes an HTTP GET request to the Ollama API to retrieve the list of available models.
///          It then parses the JSON response and populates the model selection combo box with the model names.
///          - If the API is not available or no models are available, the combo box will be left empty.
///          - If available, the function also restores the previously saved model selection
///          - If the saved model is not available, the first model in the list will be selected.
void OllamaConfig::fetchOllamaModels() {

    // Store the saved model before fetching (empty if not set yet)
    KSharedConfig::Ptr cfg = KSharedConfig::openConfig(QStringLiteral("krunnerrc"));
    KConfigGroup grp = cfg->group(QStringLiteral("Runners"));
    grp = KConfigGroup(&grp, QStringLiteral("krunner_ollama"));
    QString savedModel = grp.readEntry(CONFIG_OLLAMA_MODEL, QString());

    QNetworkAccessManager *manager = new QNetworkAccessManager(this);
    QNetworkRequest request;
    QString address = m_ui->ollamaAddress->text();
    QString port = m_ui->ollamaPort->text();
    QString url = QStringLiteral("http://%1:%2/api/tags").arg(address, port);
    request.setUrl(QUrl(url));

    QNetworkReply *reply = manager->get(request);

    // Connect the finished signal to a lambda function
    connect(reply, &QNetworkReply::finished, this, [this, reply, manager, savedModel]() {

        // Check for network errors
        if (reply->error() == QNetworkReply::NoError) {
            // No errors, process the response
            QByteArray data = reply->readAll();
            QJsonDocument doc = QJsonDocument::fromJson(data);
            QJsonObject json = doc.object();
            QJsonArray models = json.value(QStringLiteral("models")).toArray();

            QStringList modelNames;
            for (const QJsonValue &model : models) {
                modelNames.append(model.toObject().value(QStringLiteral("name")).toString());
            }

            m_ui->ollamaModels->clear();
            m_ui->ollamaModels->addItems(modelNames);

        } else {
            // Ollama API not available - leave empty
            m_ui->ollamaModels->clear();
        }

        // Apply the saved model selection after populating the list
        int modelIndex = m_ui->ollamaModels->findText(savedModel);
        if (modelIndex >= 0) {
            // Saved model is available, select it
            m_ui->ollamaModels->setCurrentIndex(modelIndex);
        } else if (m_ui->ollamaModels->count() > 0) {
            // Saved model not available, select the first model if available
            m_ui->ollamaModels->setCurrentIndex(0);
        }

        reply->deleteLater();
        manager->deleteLater();
    });
}

/// @brief Loads the configuration from the config file and updates the UI.
void OllamaConfig::load() {
    KCModule::load();

    KSharedConfig::Ptr cfg = KSharedConfig::openConfig(QStringLiteral("krunnerrc"));
    KConfigGroup grp = cfg->group(QStringLiteral("Runners"));
    grp = KConfigGroup(&grp, QStringLiteral("krunner_ollama"));

    // Model selection is handled in fetchOllamaModels after the list is populated.
    if (m_ui->ollamaModels->count() > 0) {
        // If the list is already populated, set the saved model if available
        if (grp.hasKey(CONFIG_OLLAMA_MODEL)) {

            // Saved model exists, try to set it
            QString savedModel = grp.readEntry(CONFIG_OLLAMA_MODEL);

            int modelIndex = m_ui->ollamaModels->findText(savedModel);

            if (modelIndex >= 0) {
                // Saved model is available, select it
                m_ui->ollamaModels->setCurrentIndex(modelIndex);
            }
        }
        // else: no saved model, leave at index 0 (first available)
    }

    // Load and set the address (string)
    QString savedAddress = grp.readEntry(CONFIG_OLLAMA_ADDRESS, QStringLiteral("localhost"));
    m_ui->ollamaAddress->setText(savedAddress);

    // Load and set the port (string)
    QString savedPort = grp.readEntry(CONFIG_OLLAMA_PORT, QStringLiteral("11434"));
    m_ui->ollamaPort->setText(savedPort);

    // Load and set the system message (string)
    QString savedSystem = grp.readEntry(CONFIG_OLLAMA_SYSTEM, QString());
    m_ui->ollamaSystem->setText(savedSystem);

    // Load and set the raw checkbox (bool)
    bool savedRaw = grp.readEntry(CONFIG_OLLAMA_RAW, false);
    m_ui->ollamaRaw->setChecked(savedRaw);

    // Load and set the think checkbox (bool)
    bool savedThink = grp.readEntry(CONFIG_OLLAMA_THINK, false);
    m_ui->ollamaThink->setChecked(savedThink);

    // Load and set the timeout (int, seconds)
    int savedTimeout = grp.readEntry(CONFIG_OLLAMA_TIMEOUT, 60);
    m_ui->ollamaTimeout->setValue(savedTimeout);
}

/// @brief Saves the current configuration from the UI to the config file.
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
    grp.writeEntry(CONFIG_OLLAMA_SYSTEM, m_ui->ollamaSystem->text(), KConfigBase::Notify);
    grp.writeEntry(CONFIG_OLLAMA_RAW, m_ui->ollamaRaw->isChecked(), KConfigBase::Notify);
    grp.writeEntry(CONFIG_OLLAMA_THINK, m_ui->ollamaThink->isChecked(), KConfigBase::Notify);
    grp.writeEntry(CONFIG_OLLAMA_TIMEOUT, m_ui->ollamaTimeout->value(), KConfigBase::Notify);

    qDebug() << "Config written, syncing...";
    cfg->sync();
    qDebug() << "Config synced";
}

void OllamaConfig::warningHandler() {

}

/// @brief Tests the connection to Ollama and updates the connection status label.
/// @details This function is called when the "Connect/Refresh" button is clicked.
///          It attempts to connect to the Ollama API at the configured address and port.
///          The connection status label is updated to reflect the result:
///          - Red text if no Ollama service is found at the address/port
///          - Orange text if Ollama is connected but no models are available
///          - Green text if Ollama is connected and models are available
void OllamaConfig::testConnection() {
    m_ui->connectionStatus->setText(QStringLiteral("Connecting..."));
    m_ui->connectionStatus->setStyleSheet(QString());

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

            if (models.isEmpty()) {
                m_ui->connectionStatus->setText(QStringLiteral("Connected to Ollama, but no models found. Please pull a model using 'ollama pull <model>'"));
                m_ui->connectionStatus->setStyleSheet(QStringLiteral("color: orange;"));
            } else {
                int modelCount = models.size();
                m_ui->connectionStatus->setText(QStringLiteral("Connected to Ollama. Found %1 model(s).").arg(modelCount));
                m_ui->connectionStatus->setStyleSheet(QStringLiteral("color: green;"));
                
                // Refresh the models dropdown
                QStringList modelNames;
                for (const QJsonValue &model : models) {
                    modelNames.append(model.toObject().value(QStringLiteral("name")).toString());
                }
                
                QString currentModel = m_ui->ollamaModels->currentText();
                m_ui->ollamaModels->clear();
                m_ui->ollamaModels->addItems(modelNames);
                
                int modelIndex = m_ui->ollamaModels->findText(currentModel);
                if (modelIndex >= 0) {
                    m_ui->ollamaModels->setCurrentIndex(modelIndex);
                } else if (m_ui->ollamaModels->count() > 0) {
                    m_ui->ollamaModels->setCurrentIndex(0);
                }
            }
        } else {
            m_ui->connectionStatus->setText(QStringLiteral("Could not connect to Ollama at %1:%2. Please check the address and port.").arg(m_ui->ollamaAddress->text(), m_ui->ollamaPort->text()));
            m_ui->connectionStatus->setStyleSheet(QStringLiteral("color: red;"));
            m_ui->ollamaModels->clear();
        }

        reply->deleteLater();
        manager->deleteLater();
    });
}

#include "ollama_config.moc"
