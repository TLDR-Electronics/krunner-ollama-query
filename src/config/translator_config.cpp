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

#include "translator_config.h"
#include "src/language/Language.h"
#include <KSharedConfig>
#include <KConfigGroup>
#include <KPluginFactory>
#include <KRunner/AbstractRunner>
#include <QtDebug>
#include <QtWidgets/QGridLayout>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrl>

K_PLUGIN_CLASS_WITH_JSON(TranslatorConfig, "kcm_krunner_translator.json")

TranslatorConfigForm::TranslatorConfigForm(QWidget *parent) : QWidget(parent) {
    setupUi(this);
}

TranslatorConfig::TranslatorConfig(QObject *parent, const KPluginMetaData &metaData) :
        KCModule(parent, metaData) {
    m_ui = new TranslatorConfigForm(widget());
    QGridLayout *layout = new QGridLayout(widget());
    layout->addWidget(m_ui, 0, 0);

    warningHandler();
    languages.initialize();

    fetchOllamaModels();

    connect(m_ui->primaryLanguage, &QComboBox::currentTextChanged, this, [this]() { setNeedsSave(true); });

    fetchOllamaModels();
}

void TranslatorConfig::fetchOllamaModels() {
    QNetworkAccessManager *manager = new QNetworkAccessManager(this);
    QNetworkRequest request;
    request.setUrl(QUrl(QStringLiteral("http://localhost:11434/api/tags")));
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

            m_ui->primaryLanguage->clear();
            m_ui->primaryLanguage->addItems(modelNames);
        } else {
            m_ui->primaryLanguage->clear();
            m_ui->primaryLanguage->addItem(QStringLiteral("gemma3:1b"));
        }
        reply->deleteLater();
        manager->deleteLater();
    });
}

void TranslatorConfig::load() {
    KCModule::load();

    KSharedConfig::Ptr cfg = KSharedConfig::openConfig(QStringLiteral("krunnerrc"));
    KConfigGroup grp = cfg->group(QStringLiteral("Runners"));
    grp = KConfigGroup(&grp, QStringLiteral("krunner_translator"));

    QString abbrPrimaryLanguage = grp.readEntry(CONFIG_PRIMARY, QStringLiteral("en"));
    QString abbrSecondaryLanguage = grp.readEntry(CONFIG_SECONDARY, QStringLiteral("es"));
    QString textPrimaryLanguage = languages.getCombinedName(abbrPrimaryLanguage);
    QString textSecondaryLanguage = languages.getCombinedName(abbrSecondaryLanguage);
    m_ui->primaryLanguage->setCurrentText(textPrimaryLanguage);
    
    QString savedModel = grp.readEntry(CONFIG_OLLAMA_MODEL, QStringLiteral("gemma3:1b"));
    int modelIndex = m_ui->primaryLanguage->findText(savedModel);
    if (modelIndex >= 0) {
        m_ui->primaryLanguage->setCurrentIndex(modelIndex);
    } else if (m_ui->primaryLanguage->count() > 0) {
        m_ui->primaryLanguage->setCurrentIndex(0);
    }
}

void TranslatorConfig::save() {
    KCModule::save();

    KSharedConfig::Ptr cfg = KSharedConfig::openConfig(QStringLiteral("krunnerrc"));
    KConfigGroup grp = cfg->group(QStringLiteral("Runners"));
    grp = KConfigGroup(&grp, QStringLiteral("krunner_translator"));

    grp.writeEntry(CONFIG_PRIMARY, QStringLiteral("en"));
    grp.writeEntry(CONFIG_OLLAMA_MODEL, m_ui->primaryLanguage->currentText());
}

void TranslatorConfig::warningHandler() {

}

#include "translator_config.moc"
