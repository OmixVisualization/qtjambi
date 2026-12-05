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
    packageName: "io.qt.grpc"
    defaultSuperClass: "QtObject"
    qtLibrary: "QtGrpc"
    module: "qtjambi.grpc"
    description: "Provides an ability to generate Qt-based classes from protobuf specifications used to communicate with gRPC services."
    ObjectType{
        name: "QAbstractGrpcChannel"
    }
    ObjectType{
        name: "QAbstractGrpcClient"
        ExtraIncludes{
            Include{
                fileName: "utils_p.h"
                location: Include.Local
            }
        }
        until: [6, 7]
    }
    ObjectType{
        name: "QAbstractGrpcCredentials"
        until: [6, 5]
    }
    ObjectType{
        name: "QGrpcCallCredentials"
        until: [6, 5]
    }
    ObjectType{
        name: "QGrpcChannelOptions"
        since: 6.6
    }
    ObjectType{
        name: "QGrpcCallOptions"
        since: 6.6
    }
    ObjectType{
        name: "QGrpcSerializationFormat"
        since: 6.8
    }
    ObjectType{
        name: "QGrpcCallReply"
    }
    ObjectType{
        name: "QGrpcChannelCredentials"
        until: [6, 5]
    }
    ObjectType{
        name: "QGrpcHttp2Channel"
    }
    ObjectType{
        name: "QGrpcChannelOptions"
    }
    ObjectType{
        name: "QGrpcCallOptions"
    }
    ObjectType{
        name: "QGrpcInsecureCallCredentials"
        until: [6, 5]
    }
    ObjectType{
        name: "QGrpcInsecureChannelCredentials"
        until: [6, 5]
    }
    ObjectType{
        name: "QGrpcOperation"
        ExtraIncludes{
            Include{
                fileName: "utils_p.h"
                location: Include.Local
            }
        }
        ModifyFunction{
            signature: "read<T>()const"
            Instantiation{
                proxyCall: "qtjambi_QGrpcOperation_read"
                Argument{
                    type: "jobject"
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "T"
                        modifiedJavaType: "java.lang.Object"
                        modifiedJniType: "jobject"
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "%out = %in;"}
                    }
                }
                AddTypeParameter{
                    name: "T"
                }
                AddArgument{
                    name: "clazz"
                    type: "java.lang.Class<T>"
                }
                AddArgument{
                    name: "instantiations"
                    type: "io.qt.core.QMetaType..."
                }
            }
        }
    }
    ObjectType{
        name: "QGrpcSslCredentials"
        until: [6, 5]
    }
    ValueType{
        name: "QGrpcStatus"
    }
    ObjectType{
        name: "QGrpcStream"
        FunctionalType{
            name: "StreamHandler"
        }
        until: [6, 6]
    }
    ObjectType{
        name: "QGrpcUserPasswordCredentials"
        until: [6, 5]
    }
}
