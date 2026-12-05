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
    packageName: "io.qt.multimedia"
    defaultSuperClass: "QtObject"
    qtLibrary: "QtMultimedia"
    module: "qtjambi.multimedia"
    precompiledHeader: "pch_p.h"
    description: "Classes for audio, video, radio and camera functionality."
    LoadTypeSystem{name: "QtGuiRhi"; since: 6.6}

    InjectCode{
        target: CodeClass.Java
        position: Position.Position4
        Text{content: String.raw`
            loadUtilityLibrary("plugins_multimedia_ffmpegmediaplugin", LibraryRequirementMode.Optional, "android");
            loadUtilityLibrary("plugins_multimedia_androidmediaplugin", LibraryRequirementMode.Optional, "android");`}
    }

    RequiredLibrary{
        name: "QtConcurrent"
        mode: RequiredLibrary.ProvideOnly
        platforms: ["macos", "linux", "android"]
        since: [6,10]
    }
    
    Rejection{
        className: "QMediaRecorder"
        functionName: "platformRecoder"
        since: [6, 3]
    }
    
    Rejection{
        className: "QAudioFrame"
    }
    
    Rejection{
        className: "QAudioDevicePrivate"
    }
    
    Rejection{
        className: "QPlatformVideoSink"
    }
    
    Rejection{
        className: "QPlatformMediaCaptureSession"
    }
    
    Rejection{
        className: "QPlatformMediaRecorder"
    }
    
    NamespaceType{
        name: "QAudio"
        Include{
            fileName: "qaudio.h"
            location: Include.Global
        }
        EnumType{
            name: "Error"
        }

        EnumType{
            name: "Mode"
        }

        EnumType{
            name: "State"
        }

        EnumType{
            name: "Role"
        }

        EnumType{
            name: "VolumeScale"
        }
        until: 6.6
    }

    NamespaceType{
        name: "QtAudio"
        Include{
            fileName: "qtaudio.h"
            location: Include.Global
        }
        EnumType{
            name: "Error"
        }

        EnumType{
            name: "Mode"
        }

        EnumType{
            name: "State"
        }

        EnumType{
            name: "Role"
        }

        EnumType{
            name: "VolumeScale"
        }
        since: [6,7,0]
        until: [6,7,0]
    }

    NamespaceType{
        name: "QAudio"
        javaName: "QtAudio"
        Include{
            fileName: "qaudio.h"
            location: Include.Global
        }
        EnumType{
            name: "Error"
        }

        EnumType{
            name: "Mode"
        }

        EnumType{
            name: "State"
        }

        EnumType{
            name: "Role"
        }

        EnumType{
            name: "VolumeScale"
        }
        since: [6,7,1]
    }

    TypeAliasType{
        name: "QtAudio::Error"
        since: [6,7,1]
    }

    TypeAliasType{
        name: "QtAudio::State"
        since: [6,7,1]
    }

    NamespaceType{
        name: "QtVideo"
        EnumType{
            name: "Rotation"
        }
        since: 6.7
    }
    
    ValueType{
        name: "QVideoFrame"
        EnumType{
            name: "HandleType"
        }

        EnumType{
            name: "MapMode"
        }

        Rejection{
            functionName: "videoBuffer"
        }

        EnumType{
            name: "FieldType"
        }

        EnumType{
            name: "PixelFormat"
        }

        EnumType{
            name: "RotationAngle"
        }

        ValueType{
            name: "PaintOptions"
            EnumType{name: "PaintFlag"}
            since: [6, 2]
        }
        ModifyFunction{
            signature: "operator=(const QVideoFrame &)"
            Delegate{
                name: "set"
                deprecated: true
            }
        }
        ModifyFunction{
            signature: "bits(int) const"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "byte[]"
                }
                NoNullPointer{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        %out = %env->NewByteArray(__qt_this->mappedBytes(%1));
                        %env->SetByteArrayRegion(%out, 0, __qt_this->mappedBytes(%1), reinterpret_cast<const jbyte *>(%in));`}
                }
            }
            since: [6, 2]
        }
        ModifyFunction{
            signature: "bits(int)"
            rename: "buffer"
            ModifyArgument{
                index: 0
                AsBuffer{
                    lengthExpression: "__qt_this->mappedBytes(%1)"
                }
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Dependent
                }
            }
            since: [6, 2]
        }
    }
    
    ValueType{
        name: "QAudioBuffer"
        ExtraIncludes{
            Include{
                fileName: "utils_p.h"
                location: Include.Local
            }
        }

        Rejection{
            className: "StereoFrame"
        }
        Rejection{
            className: "StereoFrameDefault"
        }
        ModifyFunction{
            signature: "constData<T>()const"
            Instantiation{
                Argument{
                    type: "char"
                }
                rename: "dataAsReadOnlyBuffer"
                ModifyArgument{
                    index: 0
                    AsBuffer{
                        lengthExpression: "__qt_this->byteCount()"
                    }
                    DefineOwnership{
                        codeClass: CodeClass.Native
                        ownership: Ownership.Dependent
                    }
                }
            }
        }
        ModifyFunction{
            signature: "data<T>()const"
            Instantiation{
                rename: "dataAsArray"
                Argument{
                    type: "char"
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "byte[]"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            %out = %env->NewByteArray(__qt_this->byteCount());
                            %env->SetByteArrayRegion(%out, 0, __qt_this->byteCount(), reinterpret_cast<const jbyte*>(%in));`}
                    }
                }
            }
        }
        ModifyFunction{
            signature: "data<T>()"
            Instantiation{
                Argument{
                    type: "char"
                }
                rename: "dataAsBuffer"
                ModifyArgument{
                    index: 0
                    AsBuffer{
                        lengthExpression: "__qt_this->byteCount()"
                    }
                    DefineOwnership{
                        codeClass: CodeClass.Native
                        ownership: Ownership.Dependent
                    }
                }
            }
        }
        ModifyFunction{
            signature: "data() const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "constData() const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "data()"
            remove: RemoveFlag.All
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiMultimedia.java"
                quoteAfterLine: "class QAudioBuffer__"
                quoteBeforeLine: "}// class"
            }
        }
    }

    Rejection{
        className: "QAbstractVideoBuffer"
    }
    
    ValueType{
        name: "QAudioFormat"

        EnumType{
            name: "AudioChannelPosition"
            since: [6, 2]
        }

        EnumType{
            name: "ChannelConfig"
            extensible: true
            since: [6, 2]
        }
        EnumType{
            name: "Endian"
        }
        EnumType{
            name: "SampleType"
        }
        EnumType{
            name: "SampleFormat"
        }
        ModifyFunction{
            signature: "channelConfig<Args...>(Args)"
            remove: RemoveFlag.All
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiMultimedia.java"
                quoteAfterLine: "class QAudioFormat__"
                quoteBeforeLine: "}// class"
                since: [6, 2]
            }
        }
        ModifyFunction{
            signature: "normalizedSampleValue(const void*)const"
            ModifyArgument{
                index: 1
                AsBuffer{}
            }
            since: [6, 2]
        }
    }
    
    ValueType{
        name: "QImageEncoderSettings"
    }
    
    ValueType{
        name: "QMediaTimeRange"
        noImplicitConstructors: true
        ValueType{
            name: "Interval"
            since: [6, 2]
        }
        ModifyFunction{
            signature: "operator+=(const QMediaTimeRange &)"
            rename: "add"
        }
        ModifyFunction{
            signature: "operator-=(const QMediaTimeRange &)"
            rename: "subtract"
        }
    }
    
    ObjectType{
        name: "QAudioOutput"
    }
    
    ObjectType{
        name: "QAudioDecoder"
        EnumType{
            name: "Error"
        }
        EnumType{
            name: "State"
        }
        ModifyFunction{
            signature: "setSourceDevice(QIODevice*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    action: ReferenceCount.Ignore
                }
            }
        }
    }
    
    ObjectType{
        name: "QAudioInput"
    }
    
    ObjectType{
        name: "QCamera"
        Rejection{
            functionName: "platformCamera"
            since: [6, 3]
        }
        EnumType{name: "CaptureMode"}
        EnumType{name: "Error"}
        EnumType{name: "LockChangeReason"}
        EnumType{name: "LockStatus"}
        EnumType{name: "LockType"}
        EnumType{name: "State"}
        EnumType{name: "Status"}
        EnumType{name: "Position"}
        EnumType{name: "ExposureMode"}
        EnumType{name: "Feature"}
        EnumType{name: "FlashMode"}
        EnumType{name: "FocusMode"}
        EnumType{name: "WhiteBalanceMode"}
        EnumType{name: "TorchMode"}
        ValueType{name: "FrameRateRange"}
    }
    
    ObjectType{
        name: "QMediaPlayer"
        EnumType{
            name: "Error"
        }
        EnumType{
            name: "Flag"
        }
        EnumType{
            name: "PlaybackState"
        }
        EnumType{
            name: "MediaStatus"
        }
        EnumType{
            name: "State"
        }
        EnumType{
            name: "Loops"
        }
        ModifyFunction{
            signature: "setAudioOutput(QAudioOutput*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcAudioOutput"
                    action: ReferenceCount.Set
                }
            }
            since: [6, 2]
        }
        ModifyFunction{
            signature: "setSourceDevice(QIODevice*,QUrl)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcSourceDevice"
                    action: ReferenceCount.Set
                }
            }
            since: [6, 2]
        }
        ModifyFunction{
            signature: "setVideoOutput(QObject*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcVideoOutput"
                    action: ReferenceCount.Set
                }
            }
            since: [6, 2]
        }
        ModifyFunction{
            signature: "setVideoSink(QVideoSink*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcVideoSink"
                    action: ReferenceCount.Set
                }
            }
            since: [6, 2]
        }
        ModifyFunction{
            signature: "setAudioBufferOutput(QAudioBufferOutput*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcAudioBufferOutput"
                    action: ReferenceCount.Set
                }
            }
            since: [6, 8]
        }
    }
    
    ObjectType{
        name: "QMediaRecorder"
        EnumType{
            name: "Error"
        }
        EnumType{
            name: "State"
        }
        EnumType{
            name: "Status"
        }
        EnumType{
            name: "EncodingMode"
        }
        EnumType{
            name: "Quality"
        }
        EnumType{
            name: "RecorderState"
        }
        ModifyFunction{
            signature: "setOutputDevice(QIODevice*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcOutputDevice"
                    action: ReferenceCount.Set
                }
            }
            since: 6.8
        }
        ExtraIncludes{
            Include{
                fileName: "utils_p.h"
                location: Include.Local
            }
        }
    }
    
    ObjectType{
        name: "QSoundEffect"
        EnumType{
            name: "Loop"
        }
        EnumType{
            name: "Status"
        }
    }
    
    ValueType{
        name: "QCameraFormat"
        EnumType{
            name: "Position"
        }
        since: [6, 2]
    }
    
    ValueType{
        name: "QCameraDevice"
        EnumType{
            name: "Position"
        }
        since: [6, 2]
    }
    
    ValueType{
        name: "QAudioDevice"
        EnumType{name: "Mode"}
        since: [6, 2]
    }
    
    ValueType{
        name: "QMediaFormat"
        ModifyField{
            name: "audio"
            read: false
            write: false
        }
        ModifyField{
            name: "video"
            read: false
            write: false
        }
        ModifyField{
            name: "fmt"
            read: false
            write: false
        }
        EnumType{
            name: "FileFormat"
            RejectEnumValue{
                name: "LastFileFormat"
            }
        }
        EnumType{
            name: "AudioCodec"
            RejectEnumValue{
                name: "LastAudioCodec"
            }
        }
        EnumType{
            name: "VideoCodec"
            RejectEnumValue{
                name: "LastVideoCodec"
            }
        }
        EnumType{name: "ConversionMode"}
        EnumType{name: "ResolveFlags"}
        since: [6, 2]
    }
    
    ObjectType{
        name: "QAudioSink"
        ExtraIncludes{
            Include{
                fileName: "QtJambi/JObjectWrapper"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/QSpan"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/ArrayCast"
                location: Include.Global
            }
            since: [6,11]
        }
        InjectCode{
            target: CodeClass.Native
            position: Position.Beginning
            Text{content: String.raw`
                template<typename T>
                inline auto convertConsumer(JNIEnv* _env, jobject callback){
                    return [callback = JObjectWrapper(_env, callback)](QSpan<T> data){
                        if(JniEnvironmentScope env{nullptr,200}){
                            QTJAMBI_TRY{
                                jobject _data = qtjambi_cast<jobject>(env, env.scope(), std::move(data));
                                Java::Runtime::Consumer::accept(env, callback.object(env), _data);
                            }QTJAMBI_CATCH(const JavaException& exn){
                                exn.report(env);
                            }QTJAMBI_TRY_END
                        }
                    };
                }
                `}
            since: [6,11]
        }
        ModifyFunction{
            signature: "error(Qt::Disambiguated_t)const"
            ModifyArgument{
                index: 1
                RemoveArgument{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "constexpr Qt::Disambiguated_t %out = Qt::Disambiguated;"}
                }
            }
            since: [6,7,0]
            until: [6,7,0]
        }
        ModifyFunction{
            signature: "state(Qt::Disambiguated_t)const"
            ModifyArgument{
                index: 1
                RemoveArgument{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "constexpr Qt::Disambiguated_t %out = Qt::Disambiguated;"}
                }
            }
            since: [6,7,0]
            until: [6,7,0]
        }
        FunctionalType{
            name: "FloatConsumer"
            using: "std::function<void(QSpan<float>)>"
            generate: false
            since: [6,11]
        }
        FunctionalType{
            name: "ByteConsumer"
            using: "std::function<void(QSpan<quint8>)>"
            generate: false
            since: [6,11]
        }
        FunctionalType{
            name: "ShortConsumer"
            using: "std::function<void(QSpan<qint16>)>"
            generate: false
            since: [6,11]
        }
        FunctionalType{
            name: "IntConsumer"
            using: "std::function<void(QSpan<qint32>)>"
            generate: false
            since: [6,11]
        }
        ModifyFunction{
            signature: "start<Callback,true>(Callback&&)"
            Instantiation{
                Argument{
                    type: "std::function<void(QSpan<float>)>"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 1
                    NoNullPointer{}
                    ReplaceType{
                        modifiedType: "io.qt.multimedia.QAudioSink$FloatConsumer"
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertConsumer<float>(%env, %in);"}
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<void(QSpan<quint8>)>"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 1
                    NoNullPointer{}
                    ReplaceType{
                        modifiedType: "io.qt.multimedia.QAudioSink$ByteConsumer"
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertConsumer<quint8>(%env, %in);"}
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<void(QSpan<qint16>)>"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 1
                    NoNullPointer{}
                    ReplaceType{
                        modifiedType: "io.qt.multimedia.QAudioSink$ShortConsumer"
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertConsumer<qint16>(%env, %in);"}
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<void(QSpan<qint32>)>"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 1
                    NoNullPointer{}
                    ReplaceType{
                        modifiedType: "io.qt.multimedia.QAudioSink$IntConsumer"
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertConsumer<qint32>(%env, %in);"}
                    }
                }
            }
            since: [6,11]
        }
        InjectCode{
            target: CodeClass.Java
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiMultimedia.java"
                quoteAfterLine: "class QAudioSink__"
                quoteBeforeLine: "}// class"
            }
            since: [6,11]
        }
        since: [6, 2]
    }
    
    ObjectType{
        name: "QAudioSource"
        ExtraIncludes{
            Include{
                fileName: "QtJambi/JObjectWrapper"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/QSpan"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/ArrayCast"
                location: Include.Global
            }
            since: [6,11]
        }
        InjectCode{
            target: CodeClass.Native
            position: Position.Beginning
            Text{content: String.raw`
                template<typename T>
                inline auto convertConsumer(JNIEnv* _env, jobject callback){
                    return [callback = JObjectWrapper(_env, callback)](QSpan<T> data){
                        if(JniEnvironmentScope env{nullptr,200}){
                            QTJAMBI_TRY{
                                jobject _data = qtjambi_cast<jobject>(env, env.scope(), std::move(data));
                                Java::Runtime::Consumer::accept(env, callback.object(env), _data);
                            }QTJAMBI_CATCH(const JavaException& exn){
                                exn.report(env);
                            }QTJAMBI_TRY_END
                        }
                    };
                }
                `}
            since: [6,11]
        }
        ModifyFunction{
            signature: "error(Qt::Disambiguated_t)const"
            ModifyArgument{
                index: 1
                RemoveArgument{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "constexpr Qt::Disambiguated_t %out = Qt::Disambiguated;"}
                }
            }
            since: [6,7,0]
            until: [6,7,0]
        }
        ModifyFunction{
            signature: "state(Qt::Disambiguated_t)const"
            ModifyArgument{
                index: 1
                RemoveArgument{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "constexpr Qt::Disambiguated_t %out = Qt::Disambiguated;"}
                }
            }
            since: [6,7,0]
            until: [6,7,0]
        }
        FunctionalType{
            name: "FloatConsumer"
            using: "std::function<void(QSpan<const float>)>"
            generate: false
            since: [6,11]
        }
        FunctionalType{
            name: "ByteConsumer"
            using: "std::function<void(QSpan<const quint8>)>"
            generate: false
            since: [6,11]
        }
        FunctionalType{
            name: "ShortConsumer"
            using: "std::function<void(QSpan<const qint16>)>"
            generate: false
            since: [6,11]
        }
        FunctionalType{
            name: "IntConsumer"
            using: "std::function<void(QSpan<const qint32>)>"
            generate: false
            since: [6,11]
        }
        ModifyFunction{
            signature: "start<Callback,true>(Callback&&)"
            Instantiation{
                Argument{
                    type: "std::function<void(QSpan<const float>)>"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 1
                    NoNullPointer{}
                    ReplaceType{
                        modifiedType: "io.qt.multimedia.QAudioSource$FloatConsumer"
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertConsumer<const float>(%env, %in);"}
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<void(QSpan<const quint8>)>"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 1
                    NoNullPointer{}
                    ReplaceType{
                        modifiedType: "io.qt.multimedia.QAudioSource$ByteConsumer"
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertConsumer<const quint8>(%env, %in);"}
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<void(QSpan<const qint16>)>"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 1
                    NoNullPointer{}
                    ReplaceType{
                        modifiedType: "io.qt.multimedia.QAudioSource$ShortConsumer"
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertConsumer<const qint16>(%env, %in);"}
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<void(QSpan<const qint32>)>"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 1
                    NoNullPointer{}
                    ReplaceType{
                        modifiedType: "io.qt.multimedia.QAudioSource$IntConsumer"
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertConsumer<const qint32>(%env, %in);"}
                    }
                }
            }
            since: [6,11]
        }
        InjectCode{
            target: CodeClass.Java
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiMultimedia.java"
                quoteAfterLine: "class QAudioSource__"
                quoteBeforeLine: "}// class"
            }
            since: [6,11]
        }
        since: [6, 2]
    }
    
    ObjectType{
        name: "QImageCapture"
        Rejection{
            functionName: "platformImageCapture"
            since: [6, 3]
        }
        EnumType{
            name: "Error"
        }
        EnumType{
            name: "Quality"
        }
        EnumType{
            name: "FileFormat"
            RejectEnumValue{
                name: "LastFileFormat"
            }
        }
        ModifyFunction{
            signature: "imageAvailable(int,QVideoFrame)"
            ModifyArgument{
                index: 2
                invalidateAfterUse: true
            }
            InjectCode{
                target: CodeClass.Java
                position: Position.Comment
                Text{
                    content: "<p><b>Make sure to dispose frame object at the end of the slot!</b></p>"
                }
            }
        }
        since: [6, 2]
    }

    ObjectType{
        name: "QScreenCapture"
        ModifyFunction{
            signature: "setScreen(QScreen*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcScreen"
                    action: ReferenceCount.Set
                }
            }
        }
        EnumType{name: "Error"}
        since: [6, 5]
    }
    
    ObjectType{
        name: "QMediaCaptureSession"
        ModifyFunction{
            signature: "setNativeVideoSource(QObject*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcNativeVideoSource"
                    action: ReferenceCount.Set
                }
            }
            since: [6,12]
        }
        ModifyFunction{
            signature: "setAudioInput(QAudioInput*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcAudioInput"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "setAudioOutput(QAudioOutput*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcAudioOutput"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "setCamera(QCamera*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcCamera"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "setRecorder(QMediaRecorder*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcRecorder"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "setImageCapture(QImageCapture*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcImageCapture"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "setVideoOutput(QObject*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcVideoOutput"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "setVideoSink(QVideoSink*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcVideoSink"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "setScreenCapture(QScreenCapture*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcScreenCapture"
                    action: ReferenceCount.Set
                }
            }
            since: [6, 5]
        }
        ModifyFunction{
            signature: "setWindowCapture(QWindowCapture*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcWindowCapture"
                    action: ReferenceCount.Set
                }
            }
            since: [6, 6]
        }
        ModifyFunction{
            signature: "setAudioBufferInput(QAudioBufferInput*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcAudioBufferInput"
                    action: ReferenceCount.Set
                }
            }
            since: [6, 8]
        }
        ModifyFunction{
            signature: "setVideoFrameInput(QVideoFrameInput*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcVideoFrameInput"
                    action: ReferenceCount.Set
                }
            }
            since: [6, 8]
        }
        since: [6, 2]
    }
    
    ObjectType{
        name: "QVideoSink"
        ModifyFunction{
            signature: "videoFrameChanged(QVideoFrame)const"
            ModifyArgument{
                index: 1
                invalidateAfterUse: true
            }
            InjectCode{
                target: CodeClass.Java
                position: Position.Comment
                Text{
                    content: "<p><b>Make sure to dispose frame object at the end of the slot!</b></p>"
                }
            }
        }
        ModifyFunction{
            signature: "setRhi(QRhi*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcRhi"
                    action: ReferenceCount.Set
                }
            }
            since: [6, 6]
        }
        since: [6, 2]
    }
    
    ObjectType{
        name: "QWaveDecoder"
        ModifyFunction{
            signature: "setIODevice(QIODevice *)"
            remove: RemoveFlag.All
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcIODevice"
                    action: ReferenceCount.Set
                }
            }
        }
        Rejection{className: "chunk"}
        Rejection{functionName: "peekChunk"}
        since: [6, 2]
    }
    
    ObjectType{
        name: "QMediaDevices"
        since: [6, 2]
    }
    
    ValueType{
        name: "QMediaMetaData"
        EnumType{
            name: "Key"
        }
        Rejection{functionName: "asKeyValueRange"}
        since: [6, 2]
    }
    
    ValueType{
        name: "QVideoFrameFormat"
        EnumType{name: "PixelFormat"}
        EnumType{name: "Direction"}
        EnumType{name: "YCbCrColorSpace"}
        EnumType{
            name: "ColorTransfer"
            since: [6, 4]
        }
        EnumType{
            name: "ColorRange"
            since: [6, 4]
        }
        EnumType{
            name: "ColorSpace"
            since: [6, 4]
        }
        since: [6, 2]
    }

    ObjectType{
        name: "QWindowCapture"
        EnumType{
            name: "Error"
        }
        since: [6, 6]
    }
    ObjectType{
        name: "QCapturableWindow"
        since: [6, 6]
    }
    ObjectType{
        name: "QAudioBufferInput"
        since: 6.8
    }
    ObjectType{
        name: "QAudioBufferOutput"
        since: 6.8
    }
    ObjectType{
        name: "QVideoFrameInput"
        since: 6.8
    }

    ObjectType{
        name: "QPlaybackOptions"
        since: [6,10]
    }

    Rejection{className: "QGStreamerInterface"}
    InterfaceType{
        name: "QGStreamerInterface"
        since: [6,12]
    }

    Rejection{className: "QGStreamerVideoSource"}
    ObjectType{
        name: "QGStreamerVideoSource"
        since: [6,12]
    }
    
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function '*', unmatched parameter type 'QAbstractAudioBuffer*'"}
    SuppressedWarning{text: "WARNING(JavaGenerator) :: No ==/!= operator found for value type QAudioBuffer."}
    SuppressedWarning{
        text: "WARNING(MetaJavaBuilder) :: skipping function 'QVideoFrame::QVideoFrame', unmatched parameter type 'QAbstractVideoBuffer*'"
        since: [6, 2]
    }
    SuppressedWarning{
        text: "WARNING(MetaJavaBuilder) :: skipping function 'QMediaCaptureSession::platformSession', unmatched return type 'QPlatformMediaCaptureSession*'"
        since: [6, 2]
    }
    SuppressedWarning{
        text: "WARNING(MetaJavaBuilder) :: skipping function 'QAudioOutput::handle', unmatched return type 'QPlatformAudioOutput*'"
        since: [6, 2]
    }
    SuppressedWarning{
        text: "WARNING(MetaJavaBuilder) :: skipping function 'QAudioInput::handle', unmatched return type 'QPlatformAudioInput*'"
        since: [6, 2]
    }
    SuppressedWarning{
        text: "WARNING(MetaJavaBuilder) :: skipping function 'QVideoSink::platformVideoSink', unmatched return type 'QPlatformVideoSink*'"
        since: [6, 2]
    }
    SuppressedWarning{
        text: "WARNING(MetaJavaBuilder) :: private virtual function '*' in 'QWaveDecoder'"
        since: [6, 2]
    }
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QCamera::platformCamera', unmatched return type 'QPlatformCamera*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QImageCapture::platformImageCapture', unmatched return type 'QPlatformImageCapture*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QMediaRecorder::platformRecoder', unmatched return type 'QPlatformMediaRecorder*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: visibility of function '*' modified in class '*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: hiding of function '*' in class '*'"}
}
