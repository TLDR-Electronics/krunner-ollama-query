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

#ifndef OLLAMACONFIG_H
#define OLLAMACONFIG_H

#include "config_keys.h"
#include "ui_ollama_config.h"
#include <KCModule>

class OllamaConfigForm : public QWidget, public Ui::OllamaConfigUi {
Q_OBJECT

public:
    explicit OllamaConfigForm(QWidget *parent);
};

class OllamaConfig : public KCModule {
Q_OBJECT

public:
    explicit OllamaConfig(QObject *parent, const KPluginMetaData &metaData);

public Q_SLOTS:

    void save() override;

    void load() override;

    void warningHandler();
    void fetchOllamaModels();
    void testConnection();

private:
    OllamaConfigForm *m_ui;
};

#endif