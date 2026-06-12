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

#ifndef OLLAMA_H
#define OLLAMA_H

#include <KRunner/AbstractRunner>
#include <KRunner/Action>
#include <KConfigWatcher>

class Ollama : public KRunner::AbstractRunner
{
    Q_OBJECT

public:
    Ollama(QObject *parent, const KPluginMetaData &metaData);
    ~Ollama() override;
    void match(KRunner::RunnerContext &) override;
    void run(const KRunner::RunnerContext &, const KRunner::QueryMatch &) override;
    void reloadConfiguration() override;

private:
    QList<KRunner::Action> m_actions;
    QString m_ollamaModel;
    QString m_ollamaAddress;
    QString m_ollamaPort;
    QString m_ollamaSystem;
    bool m_ollamaRaw;
    bool m_ollamaThink;
    int m_ollamaTimeout;
    KConfigWatcher::Ptr m_configWatcher;
};

#endif
