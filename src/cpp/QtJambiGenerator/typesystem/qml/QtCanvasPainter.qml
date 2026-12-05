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
    packageName: "io.qt.canvaspainter"
    defaultSuperClass: "QtObject"
    qtLibrary: "QtCanvasPainter"
    module: "qtjambi.canvaspainter"
    description: "Provides classes for Qt Canvas Painter application development."
    LoadTypeSystem{name: "QtQuick"}
    RequiredPackage{
        name: "io.qt.qml"
    }
    RequiredLibrary{
        name: "QtQml"
    }
    ValueType{
        name: "QCanvasBrush"
        isPolymorphicBase: true
        polymorphicIdExpression: "%1->type() == QCanvasBrush::BrushType::Invalid"
        Rejection{enumName: "BrushType"}
        Rejection{functionName: "type"}
        Rejection{fieldName: "baseData"}
        until: [6, 11]
    }
    ValueType{
        name: "QCanvasBoxShadow"
        polymorphicIdExpression: "%1->type() == QCanvasBrush::BrushType::BoxShadow"
        Rejection{
            functionName: "type"
        }
        until: [6, 11]
    }
    ValueType{
        name: "QCanvasCustomBrush"
        polymorphicIdExpression: "%1->type() >= QCanvasBrush::BrushType::Custom"
        Rejection{
            functionName: "type"
        }
        until: [6, 11]
    }
    ObjectType{
        name: "QCanvasGradient"
        Rejection{fieldName: "m_stops"}
        Rejection{fieldName: "m_type"}
        Rejection{fieldName: "m_imageId"}
        Rejection{fieldName: "m_imageY"}
        Rejection{fieldName: "m_data"}
        Rejection{fieldName: "m_cachedBrush"}
        Rejection{functionName: "type"}
        polymorphicIdExpression: "false"
        until: [6, 11]
    }
    ValueType{
        name: "QCanvasGridPattern"
        polymorphicIdExpression: "%1->type() == QCanvasBrush::BrushType::GridPattern"
        Rejection{
            functionName: "type"
        }
        until: [6, 11]
    }
    ValueType{
        name: "QCanvasImagePattern"
        polymorphicIdExpression: "%1->type() == QCanvasBrush::BrushType::ImagePattern"
        Rejection{
            functionName: "type"
        }
        until: [6, 11]
    }
    ValueType{
        name: "QCanvasBoxGradient"
        polymorphicIdExpression: "%1->type() == QCanvasBrush::BrushType::BoxGradient"
        Rejection{
            functionName: "type"
        }
        until: [6, 11]
    }
    ValueType{
        name: "QCanvasLinearGradient"
        polymorphicIdExpression: "%1->type() == QCanvasBrush::BrushType::LinearGradient"
        Rejection{
            functionName: "type"
        }
        until: [6, 11]
    }
    ValueType{
        name: "QCanvasRadialGradient"
        polymorphicIdExpression: "%1->type() == QCanvasBrush::BrushType::RadialGradient"
        Rejection{
            functionName: "type"
        }
        until: [6, 11]
    }
    ValueType{
        name: "QCanvasConicalGradient"
        polymorphicIdExpression: "%1->type() == QCanvasBrush::BrushType::ConicalGradient"
        Rejection{
            functionName: "type"
        }
        until: [6, 11]
    }
    ObjectType{
        name: "QCanvasBrush"
        EnumType{
            name: "BrushType"
            extensible: true
        }
        Rejection{fieldName: "baseData"}
        since: [6, 12]
    }
    ObjectType{
        name: "QCanvasBoxShadow"
        ModifyFunction{
            signature: "operator QCanvasBrush()const"
            rename: "asBrush"
        }
        since: [6, 12]
    }
    ObjectType{
        name: "QCanvasCustomBrush"
        ModifyFunction{
            signature: "operator QCanvasBrush()const"
            rename: "asBrush"
        }
        since: [6, 12]
    }
    ObjectType{
        name: "QCanvasGradient"
        ModifyFunction{
            signature: "QCanvasGradient()"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QCanvasGradient(QCanvasGradient)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QCanvasGradient(QCanvasBrush::BrushType)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "~QCanvasGradient()"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator QCanvasBrush()const"
            rename: "asBrush"
        }
        Rejection{fieldName: "m_stops"}
        Rejection{fieldName: "m_type"}
        Rejection{fieldName: "m_imageId"}
        Rejection{fieldName: "m_imageY"}
        Rejection{fieldName: "m_data"}
        Rejection{fieldName: "m_cachedBrush"}
        since: [6, 12]
    }
    ObjectType{
        name: "QCanvasGridPattern"
        ModifyFunction{
            signature: "operator QCanvasBrush()const"
            rename: "asBrush"
        }
        since: [6, 12]
    }
    ObjectType{
        name: "QCanvasImagePattern"
        ModifyFunction{
            signature: "operator QCanvasBrush()const"
            rename: "asBrush"
        }
        since: [6, 12]
    }
    ObjectType{
        name: "QCanvasBoxGradient"
        ModifyFunction{
            signature: "operator QCanvasBrush()const"
            rename: "asBrush"
        }
        since: [6, 12]
    }
    ObjectType{
        name: "QCanvasLinearGradient"
        ModifyFunction{
            signature: "operator QCanvasBrush()const"
            rename: "asBrush"
        }
        since: [6, 12]
    }
    ObjectType{
        name: "QCanvasRadialGradient"
        ModifyFunction{
            signature: "operator QCanvasBrush()const"
            rename: "asBrush"
        }
        since: [6, 12]
    }
    ObjectType{
        name: "QCanvasConicalGradient"
        ModifyFunction{
            signature: "operator QCanvasBrush()const"
            rename: "asBrush"
        }
        since: [6, 12]
    }
    ValueType{
        name: "QCanvasOffscreenCanvas"
        EnumType{
            name: "Flag"
        }
    }
    ObjectType{
        name: "QCanvasPainter"
        EnumType{
            name: "PathWinding"
        }
        EnumType{
            name: "PathConnection"
        }
        EnumType{
            name: "LineCap"
        }
        EnumType{
            name: "LineJoin"
        }
        EnumType{
            name: "TextAlign"
        }
        EnumType{
            name: "TextBaseline"
        }
        EnumType{
            name: "TextDirection"
        }
        EnumType{
            name: "CompositeOperation"
        }
        EnumType{
            name: "WrapMode"
        }
        EnumType{
            name: "ImageFlag"
        }
        EnumType{
            name: "RenderHint"
        }
        ModifyFunction{
            signature: "addImage(QRhiTexture*,QCanvasPainter::ImageFlags)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    action: ReferenceCount.Ignore
                }
            }
        }
        InjectCode{
            target: CodeClass.Java
            Text{content: "Object __rcRhi;"}
        }
    }
    ObjectType{
        name: "QCanvasPainterFactory"
        InjectCode{
            target: CodeClass.Java
            Text{content: "private Object __rcRhi;"}
        }
        ModifyFunction{
            signature: "sharedInstance(QRhi*)"
            InjectCode{
                target: CodeClass.Java
                position: Position.End
                ArgumentMap{
                    index: 1
                    metaName: "rhi"
                }
                Text{content: String.raw`
                    if(__qt_return_value!=null){
                        __qt_return_value.__rcRhi = rhi;
                    }`}
            }
        }
        ModifyFunction{
            signature: "painter()"
            InjectCode{
                target: CodeClass.Java
                position: Position.End
                Text{content: String.raw`
                    if(__qt_return_value!=null){
                        __qt_return_value.__rcRhi = __rcRhi;
                    }`}
            }
        }
        ModifyFunction{
            signature: "create(QRhi*)"
            ModifyArgument{
                index: "return"
                DefineOwnership{
                    codeClass: CodeClass.Shell
                    ownership: Ownership.Cpp
                }
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Java
                }
            }
            InjectCode{
                target: CodeClass.Java
                position: Position.End
                ArgumentMap{
                    index: 1
                    metaName: "rhi"
                }
                Text{content: String.raw`
                    if(__qt_return_value!=null){
                        __qt_return_value.__rcRhi = rhi;
                    }`}
            }
        }
    }
    ObjectType{
        name: "QCanvasPainterItem"
        ModifyFunction{
            signature: "createRenderer()"
            ModifyArgument{
                index: "return"
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Ignore
                }
            }
        }
        ModifyFunction{
            signature: "createItemRenderer()const"
            ModifyArgument{
                index: "return"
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
    CodeTemplate{
        name: "canvaspainter.GrabCallback"
        Text{content: String.raw`
/**
 * <p>Callback receiving the image of an offscreen canvas grabbed by <code>grabCanvas</code>.</p>
 * <p>Java counterpart of the functor prototype <code>void(const QImage&amp;)</code>.
 * Depending on the graphics backend the callback is invoked before <code>grabCanvas</code> returns or later.
 * The given image is a copy of the readback data and remains valid after the callback returns.</p>
 * @serial exclude
 */
public interface GrabCallback extends java.util.function.@StrictNonNull Consumer<io.qt.gui.@NonNull QImage>, java.io.Serializable{
}`}
    }
    CodeTemplate{
        name: "canvaspainter.convertGrabCallback"
        Text{content: String.raw`
// Wraps a Java GrabCallback into a functor of prototype void(const QImage&).
inline auto convertGrabCallback(JNIEnv* _env, jobject _callback){
    return [callback = JObjectWrapper(_env, _callback)](const QImage& image){
                    if(JniEnvironment env{200}){
                        QTJAMBI_TRY{
                            // The image references the readback data which is released after the callback returns.
                            // Therefore, Java receives a deep copy.
                            jobject _image = qtjambi_cast<jobject>(env, image.copy());
                            Java::Runtime::Consumer::accept(env, callback.object(env), _image);
                        }QTJAMBI_CATCH(const JavaException& exn){
                            exn.report(env);
                        }QTJAMBI_TRY_END
                    }
                };
}`}
    }
    ObjectType{
        name: "QCanvasPainterItemRenderer"
        ExtraIncludes{
            Include{
                fileName: "QtJambi/JavaAPI"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/JObjectWrapper"
                location: Include.Global
            }
        }
        InjectCode{
            target: CodeClass.Native
            position: Position.Beginning
            InsertTemplate{name: "canvaspainter.convertGrabCallback"}
        }
        FunctionalType{
            name: "GrabCallback"
            using: "std::function<void(const QImage&)>"
            generate: false
        }
        InjectCode{
            target: CodeClass.Java
            InsertTemplate{name: "canvaspainter.GrabCallback"}
        }
        ModifyFunction{
            signature: "grabCanvas(const QCanvasOffscreenCanvas&,std::function<void(const QImage&)>)"
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "io.qt.canvaspainter.QCanvasPainterItemRenderer.@StrictNonNull GrabCallback"
                }
                NoNullPointer{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "auto %out = convertGrabCallback(%env, %in);"}
                }
            }
            until: [6, 11]
        }
        ModifyFunction{
            signature: "grabCanvas<Functor>(const QCanvasOffscreenCanvas&,const QtPrivate::ContextTypeForFunctor::ContextType<Functor>*,Functor&&)"
            since: [6, 12]
            Instantiation{
                Argument{
                    type: "std::function<void(const QImage&)>"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 3
                    NoNullPointer{}
                    AsSlot{
                        targetType: "io.qt.canvaspainter.QCanvasPainterItemRenderer$GrabCallback"
                        contextParameter: 2
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertGrabCallback(%env, %in);"}
                    }
                }
            }
        }
    }
    ObjectType{
        name: "QCanvasPainterWidget"
        ExtraIncludes{
            Include{
                fileName: "QtJambi/JavaAPI"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/JObjectWrapper"
                location: Include.Global
            }
        }
        InjectCode{
            target: CodeClass.Native
            position: Position.Beginning
            InsertTemplate{name: "canvaspainter.convertGrabCallback"}
        }
        FunctionalType{
            name: "GrabCallback"
            using: "std::function<void(const QImage&)>"
            generate: false
        }
        InjectCode{
            target: CodeClass.Java
            InsertTemplate{name: "canvaspainter.GrabCallback"}
        }
        ModifyFunction{
            signature: "grabCanvas(const QCanvasOffscreenCanvas&,std::function<void(const QImage&)>)"
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "io.qt.canvaspainter.QCanvasPainterWidget.@StrictNonNull GrabCallback"
                }
                NoNullPointer{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "auto %out = convertGrabCallback(%env, %in);"}
                }
            }
            threadAffinity: true
            until: [6, 11]
        }
        ModifyFunction{
            signature: "grabCanvas<Functor>(const QCanvasOffscreenCanvas&,const QtPrivate::ContextTypeForFunctor::ContextType<Functor>*,Functor&&)"
            since: [6, 12]
            threadAffinity: true
            Instantiation{
                Argument{
                    type: "std::function<void(const QImage&)>"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 3
                    NoNullPointer{}
                    AsSlot{
                        targetType: "io.qt.canvaspainter.QCanvasPainterWidget$GrabCallback"
                        contextParameter: 2
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertGrabCallback(%env, %in);"}
                    }
                }
            }
        }
    }
    ValueType{
        name: "QCanvasPath"
    }
    ValueType{
        name: "QCanvasGradientStop"
    }
    ValueType{
        name: "QCanvasImage"
    }
    ObjectType{
        name: "QCanvasRhiPaintDriver"
        EnumType{
            name: "BeginPaintFlag"
        }
        EnumType{
            name: "EndPaintFlag"
        }
        ExtraIncludes{
            Include{
                fileName: "QtJambi/JavaAPI"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/JObjectWrapper"
                location: Include.Global
            }
        }
        InjectCode{
            target: CodeClass.Native
            position: Position.Beginning
            InsertTemplate{name: "canvaspainter.convertGrabCallback"}
        }
        FunctionalType{
            name: "GrabCallback"
            using: "std::function<void(const QImage&)>"
            generate: false
        }
        InjectCode{
            target: CodeClass.Java
            InsertTemplate{name: "canvaspainter.GrabCallback"}
        }
        ModifyFunction{
            signature: "grabCanvas(const QCanvasOffscreenCanvas&,std::function<void(const QImage&)>)"
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "io.qt.canvaspainter.QCanvasRhiPaintDriver.@StrictNonNull GrabCallback"
                }
                NoNullPointer{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "auto %out = convertGrabCallback(%env, %in);"}
                }
            }
            until: [6, 11]
        }
        ModifyFunction{
            signature: "grabCanvas<Functor>(const QCanvasOffscreenCanvas&,const QtPrivate::ContextTypeForFunctor::ContextType<Functor>*,Functor&&)"
            since: [6, 12]
            Instantiation{
                Argument{
                    type: "std::function<void(const QImage&)>"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 3
                    NoNullPointer{}
                    AsSlot{
                        targetType: "io.qt.canvaspainter.QCanvasRhiPaintDriver$GrabCallback"
                        contextParameter: 2
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertGrabCallback(%env, %in);"}
                    }
                }
            }
        }
    }
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Final class 'QCanvasGradient' set to non-final, as it is extended by other classes"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QCanvasPainter::setStencilClip(const QVectorPath&) -> void', unmatched parameter type 'const QVectorPath&'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Class 'QCanvas*' has equals operators but no qHash() function. Hashcode of objects will consistently be 0."}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: template baseclass 'QtPrivate::ContextTypeForFunctor::ContextType<Functor>' of '' is not known"}
}
