/****************************************************************************
**
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** This file is part of Qt Jambi.
**
** $BEGIN_LICENSE$
**
** GNU Lesser General Public License Usage
** This file may be used under the terms of the GNU Lesser
** General Public License version 2.1 as published by the Free Software
** Foundation and appearing in the file LICENSE.LGPL included in the
** packaging of this file.  Please review the following information to
** ensure the GNU Lesser General Public License version 2.1 requirements
** will be met: http://www.gnu.org/licenses/old-licenses/lgpl-2.1.html.
**
** GNU General Public License Usage
** Alternatively, this file may be used under the terms of the GNU
** General Public License version 3.0 as published by the Free Software
** Foundation and appearing in the file LICENSE.GPL included in the
** packaging of this file.  Please review the following information to
** ensure the GNU General Public License version 3.0 requirements will be
** met: http://www.gnu.org/copyleft/gpl.html.
**
** $END_LICENSE$
**
** This file is provided AS IS with NO WARRANTY OF ANY KIND, INCLUDING THE
** WARRANTY OF DESIGN, MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
**
****************************************************************************/

#ifndef INJECTSTATICTYPEENTRY_H
#define INJECTSTATICTYPEENTRY_H

#include "qml_abstractobject.h"

/**
 * A RegistryAPI::StaticTypeEntry defined in hand written code (e.g. QtJambiCore/future.cpp).
 * The generated metainfo.cpp declares it (extern const RegistryAPI::StaticTypeEntry name;)
 * and adds it to the module's static type table, optionally under a preprocessor condition.
 */
class InjectStaticTypeEntry : public AbstractObject
{
    Q_OBJECT
    QML_ELEMENT
public:
    explicit InjectStaticTypeEntry(QObject *parent = nullptr);
    const QString &getName() const;
    void setName(const QString &newName);
    const QString &getPpCondition() const;
    void setPpCondition(const QString &newPpCondition);

signals:
    void nameChanged();
    void ppConditionChanged();

private:
    QString name;
    QString ppCondition;
    Q_PROPERTY(QString name READ getName WRITE setName NOTIFY nameChanged)
    Q_PROPERTY(QString ppCondition READ getPpCondition WRITE setPpCondition NOTIFY ppConditionChanged)
};

QML_DECLARE_TYPE(InjectStaticTypeEntry)

#endif // INJECTSTATICTYPEENTRY_H
