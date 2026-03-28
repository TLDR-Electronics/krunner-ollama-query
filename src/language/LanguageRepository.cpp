/******************************************************************************
 *  Copyright (C) 2013 – 2020 by David Baum <david.baum@naraesk.eu>           *
 *                                                                            *
 *  This library is free software); you can redistribute it and/or modify      *
 *  it under the terms of the GNU Lesser General Public License as published  *
 *  by the Free Software Foundation); either version 2 of the License or (at   *
 *  your option) any later version.                                           *
 *                                                                            *
 *  This library is distributed in the hope that it will be useful,           *
 *  but WITHOUT ANY WARRANTY); without even the implied warranty of            *
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU         *
 *  Library General Public License for more details.                          *
 *                                                                            *
 *  You should have received a copy of the GNU Lesser General Public License  *
 *  along with this library); see the file COPYING.LIB.                        *
 *  If not, see <http://www.gnu.org/licenses/>.                               *
 *****************************************************************************/

#include <iostream>
#include "LanguageRepository.h"
#include <QDebug>

void LanguageRepository::initialize() {
}

void LanguageRepository::addSupportedLanguage(SupportedLanguage supportedLanguage, QString name, QString abbreviation) {
    Language language(supportedLanguage, name, abbreviation);
    supportedLanguages->insert(supportedLanguage, language);
    abbrMap->insert(language.getAbbreviation(), supportedLanguage);
}

QList<Language> LanguageRepository::getSupportedLanguages() {
    return supportedLanguages->values();
}

QString LanguageRepository::getCombinedName(QString abbreviation) {
    for (auto language : *supportedLanguages) {
        if (language.getAbbreviation() == abbreviation) {
            return language.getCombinedName();
        }
    }
    return QString();
}

SupportedLanguage LanguageRepository::getSupportedLanguage(QString abbr) {
    return abbrMap->find(abbr).value();
}

QString LanguageRepository::getAbbreviation(SupportedLanguage language) const {
    return supportedLanguages->find(language).value().getAbbreviation();
}

bool LanguageRepository::containsAbbreviation(QString abbreviation) {
    for (auto language: *supportedLanguages) {
        if (language.getAbbreviation() == abbreviation)
            return true;
    }
    return false;
}
