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

#ifndef UTILS_P_H
#define UTILS_P_H

#include <QtOpcUa/QtOpcUa>
#include <QtJambi/QtJambiAPI>
#include <QtJambi/ContainerAPI>
#include <QtJambi/ContainerCast>

extern template class QListAccess<QOpcUa::UaStatusCode>;
extern template class QListAccess<QOpcUaLocalizedText>;
extern template class QListAccess<QOpcUaQualifiedName>;
extern template class QListAccess<QOpcUaStructureField>;
extern template class QListAccess<QOpcUaDataValue>;
extern template class QListAccess<QOpcUaEnumField>;
extern template class QListAccess<QOpcUaArgument>;
extern template class QListAccess<QOpcUaExpandedNodeId>;
extern template class QListAccess<QOpcUaExtensionObject>;
extern template class QListAccess<QOpcUaAxisInformation>;
extern template class QListAccess<QOpcUaRange>;
extern template class QListAccess<QOpcUaStructureDefinition>;
extern template class QListAccess<QOpcUaComplexNumber>;
extern template class QListAccess<QOpcUaXValue>;
extern template class QListAccess<QOpcUaVariant>;
extern template class QListAccess<QOpcUaDiagnosticInfo>;
extern template class QListAccess<QOpcUaDoubleComplexNumber>;
extern template class QListAccess<QOpcUaEUInformation>;
extern template class QListAccess<QOpcUaEnumDefinition>;

#endif // UTILS_P_H
