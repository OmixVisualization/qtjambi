/****************************************************************************
**
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** This file is part of QtJambi.
**
** $BEGIN_LICENSE$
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
** $END_LICENSE$
**
** This file is provided AS IS with NO WARRANTY OF ANY KIND, INCLUDING THE
** WARRANTY OF DESIGN, MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
**
****************************************************************************/

import QtJambiGenerator 1.0

TypeSystem{
    packageName: "io.qt.sql"
    defaultSuperClass: "QtObject"
    qtLibrary: "QtSql"
    module: "qtjambi.sql"
    description: "Classes for database integration using SQL."

    Rejection{
        className: "QSqlDriverCreator"
    }

    // QSqlRelationalDelegate is part of package io.qt.sql
    // but its native bindings are located in library QtJambiSqlWidgets depending on QtWidgets.
    NativeLibrary{
        targetName: "QtJambiSqlWidgets"
        unless: "QTJAMBI_NO_WIDGETS"
        RequiredPackage{
            name: "io.qt.widgets"
        }

        ObjectType{
            name: "QSqlRelationalDelegate"
            ModifyFunction{
                signature: "createEditor(QWidget *,QStyleOptionViewItem,QModelIndex)const"
                threadAffinity: true
                ModifyArgument{
                    index: 1
                    threadAffinity: true
                }
                ModifyArgument{
                    index: 0
                    DefineOwnership{
                        codeClass: CodeClass.Shell
                        ownership: Ownership.Cpp
                    }
                    DefineOwnership{
                        codeClass: CodeClass.Native
                        ownership: Ownership.Java
                    }
                }
            }
            ModifyFunction{
                signature: "setEditorData(QWidget*,QModelIndex)const"
                threadAffinity: true
                ModifyArgument{
                    index: 1
                    threadAffinity: true
                    ReferenceCount{
                        action: ReferenceCount.Ignore
                    }
                }
            }
            ModifyFunction{
                signature: "setModelData(QWidget*,QAbstractItemModel*,QModelIndex)const"
                threadAffinity: true
                ModifyArgument{
                    index: 2
                    threadAffinity: true
                }
                ModifyArgument{
                    index: 1
                    threadAffinity: true
                    ReferenceCount{
                        action: ReferenceCount.Ignore
                    }
                }
            }
        }
    }
    
    Rejection{
        className: "QSqlError::Unused"
    }
    
    NamespaceType{
        name: "QSql"
        Include{
            fileName: "qtsqlglobal.h"
            location: Include.Global
        }

        EnumType{
            name: "Location"
        }

        EnumType{
            name: "ParamTypeFlag"
        }

        EnumType{
            name: "TableType"
        }

        EnumType{
            name: "NumericalPrecisionPolicy"
        }
    }
    
    ObjectType{
        name: "QSqlDriverPlugin"
        ModifyFunction{
            signature: "create(QString)"
            ModifyArgument{
                index: 0
                DefineOwnership{
                    codeClass: CodeClass.Shell
                    ownership: Ownership.Cpp
                }
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Java
                }
            }
        }
        ExtraIncludes{
            Include{
                fileName: "QtJambiSql/hashes.h"
                location: Include.Global
            }
        }
    }

    ObjectType{
        name: "QSqlDatabaseDefaultConnectionName"
        forceFriendly: true
        ModifyFunction{
            signature: "QSqlDatabaseDefaultConnectionName()"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QSqlDatabaseDefaultConnectionName(QSqlDatabaseDefaultConnectionName)"
            remove: RemoveFlag.All
        }
        since: [6,10]
    }
    
    ValueType{
        name: "QSqlDatabase"
        ExtraIncludes{
            Include{
                fileName: "QSqlQuery"
                location: Include.Global
            }
            Include{
                fileName: "QSqlError"
                location: Include.Global
            }
            Include{
                fileName: "QSqlIndex"
                location: Include.Global
            }
            Include{
                fileName: "QSqlRecord"
                location: Include.Global
            }
            Include{
                fileName: "QStringList"
                location: Include.Global
            }
            Include{
                fileName: "QSize"
                location: Include.Global
            }
        }
        InjectCode{
            target: CodeClass.Java
            Text{content: String`
public static java.lang.@NonNull String defaultConnection() {
    return QSqlDatabaseDefaultConnectionName.defaultConnection;
}`
            }
            since: [6,10]
        }
        ModifyFunction{
            signature: "registerSqlDriver(QString, QSqlDriverCreatorBase *)"
            ModifyArgument{
                index: 2
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Cpp
                }
            }
        }
        ModifyFunction{
            signature: "addDatabase(QSqlDriver*,QString)"
            ModifyArgument{
                index: 1
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Cpp
                }
            }
        }
        ModifyFunction{
            signature: "contains(QString)"
            ModifyArgument{
                index: 1
                ReplaceDefaultExpression{
                    expression: "defaultConnection()"
                }
            }
        }
        ModifyFunction{
            signature: "addDatabase(QString,QString)"
            ModifyArgument{
                index: 2
                ReplaceDefaultExpression{
                    expression: "defaultConnection()"
                }
            }
        }
        ModifyFunction{
            signature: "addDatabase(QSqlDriver *,QString)"
            ModifyArgument{
                index: 2
                ReplaceDefaultExpression{
                    expression: "defaultConnection()"
                }
            }
        }
        ModifyFunction{
            signature: "database(QString,bool)"
            ModifyArgument{
                index: 1
                ReplaceDefaultExpression{
                    expression: "defaultConnection()"
                }
            }
        }
    }
    
    ValueType{
        name: "QSqlQuery"

        EnumType{
            name: "BatchExecutionMode"
        }
        ExtraIncludes{
            Include{
                fileName: "QSqlError"
                location: Include.Global
            }
            Include{
                fileName: "QSqlRecord"
                location: Include.Global
            }
            Include{
                fileName: "QStringList"
                location: Include.Global
            }
            Include{
                fileName: "QSize"
                location: Include.Global
            }
        }
    }
    
    ValueType{
        name: "QSqlRecord"
        ExtraIncludes{
            Include{
                fileName: "QSqlField"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "append(QSqlField)"
            access: Modification.NonFinal
        }
    }
    
    ValueType{
        name: "QSqlError"

        EnumType{
            name: "ErrorType"
        }
    }
    
    ValueType{
        name: "QSqlIndex"
    }
    
    ValueType{
        name: "QSqlRelation"
    }
    
    ValueType{
        name: "QSqlField"

        EnumType{
            name: "RequiredStatus"
        }
    }
    
    ObjectType{
        name: "QSqlDriver"
        EnumType{
            name: "DbmsType"
        }

        EnumType{
            name: "DriverFeature"
        }

        EnumType{
            name: "IdentifierType"
        }

        EnumType{
            name: "StatementType"
        }

        EnumType{
            name: "NotificationSource"
        }
        ExtraIncludes{
            Include{
                fileName: "QSqlQuery"
                location: Include.Global
            }
            Include{
                fileName: "QSqlError"
                location: Include.Global
            }
            Include{
                fileName: "QSqlIndex"
                location: Include.Global
            }
            Include{
                fileName: "QSqlRecord"
                location: Include.Global
            }
            Include{
                fileName: "QStringList"
                location: Include.Global
            }
            Include{
                fileName: "QSize"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "createResult()const"
            ModifyArgument{
                index: 0
                DefineOwnership{
                    codeClass: CodeClass.Shell
                    ownership: Ownership.Cpp
                }
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Java
                }
            }
        }
    }
    
    ObjectType{
        name: "QSqlQueryModel"
        ModifyFunction{
            signature: "record()const"
            access: Modification.NonFinal
        }
        ModifyFunction{
            signature: "query(Qt::Disambiguated_t)const"
            ModifyArgument{
                index: 1
                RemoveArgument{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "constexpr Qt::Disambiguated_t %out = Qt::Disambiguated;"}
                }
            }
            since: [6,5]
        }
        ModifyFunction{
            signature: "record(int)const"
            access: Modification.NonFinal
        }
        ExtraIncludes{
            Include{
                fileName: "QSqlError"
                location: Include.Global
            }
            Include{
                fileName: "QSqlQuery"
                location: Include.Global
            }
            Include{
                fileName: "QSqlRecord"
                location: Include.Global
            }
            Include{
                fileName: "QStringList"
                location: Include.Global
            }
            Include{
                fileName: "QSize"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/JavaAPI"
                location: Include.Global
            }
        }

    }
    
    ObjectType{
        name: "QSqlRelationalTableModel"
        EnumType{
            name: "JoinMode"
        }
        ExtraIncludes{
            Include{
                fileName: "QStringList"
                location: Include.Global
            }
            Include{
                fileName: "QSize"
                location: Include.Global
            }
        }
    }
    
    ObjectType{
        name: "QSqlResult"
        EnumType{
            name: "BindingSyntax"
        }
        EnumType{
            name: "VirtualHookOperation"
        }
        ExtraIncludes{
            Include{
                fileName: "QSqlError"
                location: Include.Global
            }
            Include{
                fileName: "QSqlQuery"
                location: Include.Global
            }
            Include{
                fileName: "QSqlRecord"
                location: Include.Global
            }
            Include{
                fileName: "QStringList"
                location: Include.Global
            }
            Include{
                fileName: "QSize"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "virtual_hook(int,void*)"
            Remove{
            }
        }

        ModifyFunction{
            signature: "boundValues()const"
            ModifyArgument{
                index: 0
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Dependent
                }
            }
            until: 6.5
        }
        ModifyFunction{
            signature: "boundValues(Qt::Disambiguated_t)const"
            remove: RemoveFlag.All
            since: 6.6
        }
        ModifyFunction{
            signature: "boundValues(Qt::Disambiguated_t)"
            ModifyArgument{
                index: 0
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Dependent
                }
            }
            ModifyArgument{
                index: 1
                RemoveArgument{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "constexpr Qt::Disambiguated_t %out = Qt::Disambiguated;"}
                }
            }
            since: 6.6
        }
    }
    
    ObjectType{
        name: "QSqlTableModel"

        EnumType{
            name: "EditStrategy"
        }
        ExtraIncludes{
            Include{
                fileName: "QSqlIndex"
                location: Include.Global
            }
            Include{
                fileName: "QStringList"
                location: Include.Global
            }
            Include{
                fileName: "QSize"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "setQuery(QSqlQuery)"
            remove: RemoveFlag.All
            until: [6,4]
        }
    }
    
    ObjectType{
        name: "QSqlDriverCreatorBase"
        ExtraIncludes{
            Include{
                fileName: "QSqlDriver"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "createObject()const"
            ModifyArgument{
                index: 0
                DefineOwnership{
                    codeClass: CodeClass.Shell
                    ownership: Ownership.Cpp
                }
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Java
                }
            }
        }
    }
    
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: visibility of function '*' modified in class '*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: hiding of function '*' in class '*'"}
    SuppressedWarning{text: "WARNING(JavaGenerator) :: No ==/!= operator found for value type QSql*."}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature 'QSqlDatabaseDefaultConnectionName(*)' for function modification in 'QSqlDatabaseDefaultConnectionName' not found. Possible candidates: *"}
}
