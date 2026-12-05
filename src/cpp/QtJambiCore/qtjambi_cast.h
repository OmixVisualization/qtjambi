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

#ifndef QTJAMBICORE_CAST_H
#define QTJAMBICORE_CAST_H

#include "global.h"
#include <QtJambi/Cast>

namespace QtJambiPrivate {
template<bool forward,
         typename JniType,
         template<typename T> class NativeType, bool is_pointer, bool is_const, bool is_reference, bool is_rvalue,
         typename T, typename... Args>
struct qtjambi_jobject_template1_cast;

template<bool forward,
         typename EnumType,
         template<typename K, typename T> class NativeType, bool is_pointer, bool is_const, bool is_reference, bool is_rvalue,
         typename K, typename T, typename... Args>
struct qtjambi_enum_container2_cast;

template<bool forward,
         typename ArithmeticType,
         template<typename K, typename T> class NativeType, bool is_pointer, bool is_const, bool is_reference, bool is_rvalue,
         typename K, typename T, typename... Args>
struct qtjambi_arithmetic_container2_cast;

#ifdef QCBORSTREAMREADER_H
template<bool forward,
         bool is_pointer, bool is_const, bool is_reference, bool is_rvalue,
         typename T, typename... Args>
struct qtjambi_jobject_template1_cast<forward,
                                      jobject,
                                      QCborStreamReader::StringResult, is_pointer, is_const, is_reference, is_rvalue,
                                      T, Args...>{
    typedef QCborStreamReader::StringResult<T> NativeType;
    typedef std::conditional_t<is_const, std::add_const_t<NativeType>, NativeType> NativeType_c;
    typedef std::conditional_t<is_reference, std::conditional_t<is_rvalue, std::add_rvalue_reference_t<NativeType_c>, std::add_lvalue_reference_t<NativeType_c>>, NativeType_c> NativeType_cr;
    typedef std::conditional_t<is_pointer, std::add_pointer_t<NativeType_c>, NativeType_cr> NativeType_in;
    typedef std::conditional_t<is_pointer, std::add_pointer_t<NativeType_c>, NativeType_cr> NativeType_out;
    typedef std::conditional_t<forward, NativeType_in, jobject> In;
    typedef std::conditional_t<forward, jobject, NativeType_out> Out;

    static Out cast(In in, Args... args){
        auto env = cast_var_args<Args...>::env(args...);
        if constexpr(forward){
            Q_STATIC_ASSERT_X(cast_var_args<Args...>::hasJNIEnv, "Cannot cast to jobject without JNIEnv.");
            if constexpr (std::is_same_v<QVariant, T>){
                if constexpr(is_pointer){
                    if constexpr(cast_var_args<Args...>::hasScope)
                        return QtJambiAPI::convertNativeToJavaObjectAsWrapperAndInvalidateAfterUse(env, cast_var_args<Args...>::scope(args...), in, typeid(NativeType));
                    else
                        return QtJambiAPI::convertNativeToJavaObjectAsWrapper(env, in, typeid(NativeType));
                }else if constexpr(is_reference && !is_rvalue && !is_const && cast_var_args<Args...>::hasScope){
                    return QtJambiAPI::convertNativeToJavaObjectAsWrapperAndInvalidateAfterUse(env, cast_var_args<Args...>::scope(args...), &in, typeid(NativeType));
                }else{
                    std::unique_ptr<NativeType> ptr;
                    if constexpr(is_rvalue && !is_const)
                        ptr = std::make_unique<NativeType>(std::move(in));
                    else
                        ptr = std::make_unique<NativeType>(in);
                    jobject out = QtJambiAPI::convertNativeToJavaOwnedObjectAsWrapper(env, ptr.get(), typeid(NativeType));
                    if(out)
                        (void)ptr.release();
                    return out;
                }
            }else{
                NativeType_c& _in = deref_ptr<is_pointer, NativeType_c>::deref(in);
                if constexpr((is_reference || is_pointer) && !is_rvalue && !is_const && cast_var_args<Args...>::hasScope){
#ifdef QTJAMBIAPI_SMARTPOINTER_H
                    std::shared_ptr<QCborStreamReader::StringResult<QVariant>> ptr = std::make_shared<QCborStreamReader::StringResult<QVariant>>();
                    ptr->data = _in.data;
                    ptr->status = _in.status;
                    cast_var_args<Args...>::scope(args...).addFinalAction([ptr, out = &_in](){
                        out->status = ptr->status;
                        out->data = ptr->data.value<T>();
                    });
                    return QtJambiAPI::convertSmartPointerToJavaObject(env, ptr);
#else
                    Q_STATIC_ASSERT_X(!cast_var_args<Args...>::hasJNIEnv, "Cannot cast without including <QtJambi/SmartPointerCast>");
#endif
                }else{
                    std::unique_ptr<QCborStreamReader::StringResult<QVariant>> ptr = std::make_unique<QCborStreamReader::StringResult<QVariant>>();
                    ptr->data = _in.data;
                    ptr->status = _in.status;
                    jobject out = QtJambiAPI::convertNativeToJavaOwnedObjectAsWrapper(env, ptr.get(), typeid(QCborStreamReader::StringResult<QVariant>));
                    if(out)
                        (void)ptr.release();
                    return out;
                }
            }
        }else{
            if constexpr(is_pointer){
                if(!in)
                    return nullptr;
            }
            QCborStreamReader::StringResult<QVariant>* result = nullptr;
            if(!QtJambiAPI::convertJavaToNative(env, in, &result, typeid(QCborStreamReader::StringResult<QVariant>))){
                JavaException::raiseIllegalArgumentException(env, QStringLiteral("Cannot cast object of type %1 to %2").arg(in ? QtJambiAPI::getObjectClassName(env, in) : QStringLiteral("null"), QLatin1String(QtJambiAPI::typeName(typeid(NativeType)))) QTJAMBI_STACKTRACEINFO );
            }
            if constexpr (std::is_same_v<QVariant, T>){
                if(!result)
                    return pointer_ref_or_clone_decider<is_pointer, is_const, is_reference, NativeType, Args...>::convert(QCborStreamReader::StringResult<QVariant>(), args...);
                return pointer_ref_or_clone_decider<is_pointer, is_const, is_reference, NativeType, Args...>::convert(result, args...);
            }else{
                if constexpr((is_reference || is_pointer) && !is_rvalue && !is_const && cast_var_args<Args...>::hasScope){
                    QCborStreamReader::StringResult<T>* tresult = new QCborStreamReader::StringResult<T>;
                    if(result){
                        tresult->status = result->status;
                        tresult->data = result->data.value<T>();
                        cast_var_args<Args...>::scope(args...).addFinalAction([tresult, result](){
                            result->status = tresult->status;
                            result->data = tresult->data;
                            delete tresult;
                        });
                    }
                    if constexpr(is_pointer){
                        return tresult;
                    }else{
                        return *tresult;
                    }
                }else{
                    QCborStreamReader::StringResult<T> tresult;
                    if(result){
                        tresult.status = result->status;
                        tresult.data = result->data.value<T>();
                    }
                    return pointer_ref_or_clone_decider<is_pointer, is_const, is_reference, NativeType, Args...>::convert(std::move(tresult), args...);
                }
            }
        }
    }
};
#endif // QCBORSTREAMREADER_H

#ifdef QURL_H
template<bool forward,
         bool is_pointer, bool is_const, bool is_reference, bool is_rvalue, typename... Args>
struct qtjambi_jobject_template2_cast<forward,
                                      jobject,
                                      QUrlTwoFlags, is_pointer, is_const, is_reference, is_rvalue,
                                      QUrl::UrlFormattingOption, QUrl::ComponentFormattingOption, Args...>{
    typedef QUrl::FormattingOptions NativeType;
    typedef std::conditional_t<is_const, std::add_const_t<NativeType>, NativeType> NativeType_c;
    typedef std::conditional_t<is_reference, std::conditional_t<is_rvalue, std::add_rvalue_reference_t<NativeType_c>, std::add_lvalue_reference_t<NativeType_c>>, NativeType_c> NativeType_cr;
    typedef std::conditional_t<is_pointer, std::add_pointer_t<NativeType_c>, NativeType_cr> NativeType_in;
    typedef std::conditional_t<is_pointer, std::add_pointer_t<NativeType_c>, NativeType_cr> NativeType_out;
    typedef std::conditional_t<forward, NativeType_in, jobject> In;
    typedef std::conditional_t<forward, jobject, NativeType_out> Out;

    static Out cast(In in, Args... args){
        auto env = cast_var_args<Args...>::env(args...);
        if constexpr(forward){
            Q_STATIC_ASSERT_X(cast_var_args<Args...>::hasJNIEnv, "Cannot cast to jobject without JNIEnv.");
            NativeType_c& _in = deref_ptr<is_pointer, NativeType_c>::deref(in);
            return QtJambiAPI::convertNativeToJavaObjectAsCopy(env, &_in, typeid(QUrl::FormattingOptions));
        }else{
            if constexpr(is_pointer || is_reference){
                Q_STATIC_ASSERT_X(!is_reference || cast_var_args<Args...>::hasScope, "Cannot cast to QUrl::FormattingOptions& without scope");
                Q_STATIC_ASSERT_X(!is_pointer || cast_var_args<Args...>::hasScope, "Cannot cast to QUrl::FormattingOptions* without scope");
                NativeType* result = new NativeType(0);
                if(!QtJambiAPI::convertJavaToNative(env, in, result, typeid(NativeType))){
                    delete result;
                    JavaException::raiseIllegalArgumentException(env, QStringLiteral("Cannot cast object of type %1 to %2").arg(in ? QtJambiAPI::getObjectClassName(env, in) : QStringLiteral("null")).arg(QLatin1String(QtJambiAPI::typeName(typeid(NativeType)))) QTJAMBI_STACKTRACEINFO );
                }
                if constexpr(is_const){
                    cast_var_args<Args...>::scope(args...).addDeletion(result);
                }else{
#if defined(QTJAMBI_JOBJECTWRAPPER_H)
                    cast_var_args<Args...>::scope(args...).addFinalAction([result, wrapper = JObjectWrapper(env, in)](){
                        if(JniEnvironment env{128}){
                            jobject o = wrapper.object(env);
                            QtJambiAPI::setFlagsValue(env, o, jint(int(*result)));
                        }
                        delete result;
                    });
#else
                    cast_var_args<Args...>::scope(args...).addFinalAction([result, env, in](){
                        QtJambiAPI::setFlagsValue(env, in, jint(int(*result)));
                        delete result;
                    });
#endif //defined(QTJAMBI_JOBJECTWRAPPER_H)
                }

                if constexpr(is_pointer){
                    return result;
                }else{
                    return qtjambi_deref_value<NativeType, is_default_constructible_v<NativeType>, is_copy_constructible_v<NativeType>, is_const, is_reference>::deref(env, result);
                }
            }else{
                NativeType result;
                if(!QtJambiAPI::convertJavaToNative(env, in, &result, typeid(NativeType))){
                    JavaException::raiseIllegalArgumentException(env, QStringLiteral("Cannot cast object of type %1 to QUrl::FormattingOptions").arg(in ? QtJambiAPI::getObjectClassName(env, in) : QStringLiteral("null")) QTJAMBI_STACKTRACEINFO );
                }
                return result;
            }
        }
    }
};

template<bool forward, typename ArithmeticType,
         bool is_pointer, bool is_const, bool is_reference, bool is_rvalue, typename... Args>
struct qtjambi_arithmetic_container2_cast<forward,
                                          ArithmeticType,
                                          QUrlTwoFlags, is_pointer, is_const, is_reference, is_rvalue, QUrl::UrlFormattingOption, QUrl::ComponentFormattingOption, Args...>{
    typedef QUrl::FormattingOptions NativeType;
    typedef std::conditional_t<is_const, std::add_const_t<NativeType>, NativeType> NativeType_c;
    typedef std::conditional_t<is_reference, std::conditional_t<is_rvalue, std::add_rvalue_reference_t<NativeType_c>, std::add_lvalue_reference_t<NativeType_c>>, NativeType_c> NativeType_cr;
    typedef std::conditional_t<is_pointer, std::add_pointer_t<NativeType_c>, NativeType_cr> NativeType_in;
    typedef std::conditional_t<is_pointer, std::add_pointer_t<NativeType_c>, NativeType_cr> NativeType_out;
    typedef std::conditional_t<forward, NativeType_in, ArithmeticType> In;
    typedef std::conditional_t<forward, ArithmeticType, NativeType_out> Out;

    static Out cast(In in, Args... args){
        Q_STATIC_ASSERT(unuseArgs(sizeof(args)...));
        if constexpr(forward){
            if constexpr(is_pointer){
                return ArithmeticType(*in);
            }else{
                return ArithmeticType(in);
            }
        }else{
            Q_STATIC_ASSERT_X(!is_reference || cast_var_args<Args...>::hasScope, "Cannot cast to QUrl::FormattingOptions reference without scope");
            Q_STATIC_ASSERT_X(!is_pointer || cast_var_args<Args...>::hasScope, "Cannot cast to QUrl::FormattingOptions pointer without scope");
            if constexpr(is_pointer || is_reference){
                QUrl::FormattingOptions* result = new QUrl::FormattingOptions(int(in));
                cast_var_args<Args...>::scope(args...).addDeletion(result);
                if constexpr(is_pointer){
                    return result;
                }else{
                    return *result;
                }
            }else{
                return QUrl::FormattingOptions(int(in));
            }
        }
    }
};

template<bool forward, typename EnumType,
         bool is_pointer, bool is_const, bool is_reference, bool is_rvalue, typename... Args>
struct qtjambi_enum_container2_cast<forward,
                                    EnumType,
                                    QUrlTwoFlags, is_pointer, is_const, is_reference, is_rvalue, QUrl::UrlFormattingOption, QUrl::ComponentFormattingOption, Args...>{
    typedef QUrl::FormattingOptions NativeType;
    typedef std::conditional_t<is_const, std::add_const_t<NativeType>, NativeType> NativeType_c;
    typedef std::conditional_t<is_reference, std::conditional_t<is_rvalue, std::add_rvalue_reference_t<NativeType_c>, std::add_lvalue_reference_t<NativeType_c>>, NativeType_c> NativeType_cr;
    typedef std::conditional_t<is_pointer, std::add_pointer_t<NativeType_c>, NativeType_cr> NativeType_in;
    typedef NativeType_cr NativeType_out;
    typedef std::conditional_t<forward, NativeType_in, EnumType> In;
    typedef std::conditional_t<forward, EnumType, NativeType_out> Out;

    static Out cast(In in, Args... args){
        Q_STATIC_ASSERT(unuseArgs(sizeof(args)...));
        if constexpr(forward){
            return EnumType(int(deref_ptr<is_pointer,const NativeType>::deref(in)));
        }else{
            if constexpr(is_pointer || is_reference){
                Q_STATIC_ASSERT_X(cast_var_args<Args...>::hasScope, "Cannot cast to QUrl::FormattingOptions*");
                NativeType* result = new NativeType(in);
                cast_var_args<Args...>::scope(args...).addDeletion(result);
                if constexpr(is_pointer){
                    return result;
                }else{
                    auto env = cast_var_args<Args...>::env(args...);
                    return qtjambi_deref_value<NativeType, is_default_constructible_v<NativeType>, is_copy_constructible_v<NativeType>, is_const, is_reference>::deref(env, result);
                }
            }else{
                return NativeType(int(in));
            }
        }
    }
};
#endif // QURL_H

} // namespace QtJambiPrivate

#ifdef QVARIANT_H
extern template QTJAMBICORE_EXPORT QList<QVariant> qtjambi_cast<QList<QVariant>,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBICORE_EXPORT const QList<QVariant>& qtjambi_cast<const QList<QVariant>&,jobject&>(JNIEnv *, QtJambiScope&, jobject&);
#endif
#ifdef QSTRING_H
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jcoreobject,QString>(JNIEnv *, QString&&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jcoreobject,QString&>(JNIEnv *, QString&);
extern template QTJAMBICORE_EXPORT QString& qtjambi_cast<QString&,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBICORE_EXPORT QStringList qtjambi_cast<QStringList,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBICORE_EXPORT const QStringList& qtjambi_cast<const QStringList&,jobject&>(JNIEnv *, QtJambiScope&, jobject&);
extern template QTJAMBICORE_EXPORT QStringList& qtjambi_cast<QStringList&,jobject&>(JNIEnv *, QtJambiScope&, jobject&);
#endif
#ifdef QBYTEARRAY_H
extern template QTJAMBICORE_EXPORT const QByteArray& qtjambi_cast<const QByteArray&,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBICORE_EXPORT QList<QByteArray> qtjambi_cast<QList<QByteArray>,jobject&>(JNIEnv *, jobject&);
#endif
#ifdef QBYTEARRAYVIEW_H
extern template QTJAMBICORE_EXPORT QByteArrayView qtjambi_cast<QByteArrayView,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QByteArrayView>(JNIEnv *, QByteArrayView&&);
#endif
#ifdef QSTRINGVIEW_H
extern template QTJAMBICORE_EXPORT QStringView qtjambi_cast<QStringView,jstring&>(JNIEnv *, QtJambiScope&, jstring&);
extern template QTJAMBICORE_EXPORT jstring qtjambi_cast<jstring,QStringView&>(JNIEnv *, QStringView&);
#endif
#ifdef QANYSTRINGVIEW_H
extern template QTJAMBICORE_EXPORT QAnyStringView qtjambi_cast<QAnyStringView,jstring&>(JNIEnv *, QtJambiScope&, jstring&);
extern template QTJAMBICORE_EXPORT jstring qtjambi_cast<jstring,const QAnyStringView&>(JNIEnv *, const QAnyStringView&);
#endif
#ifdef QOBJECT_H
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QList<QObject*>>(JNIEnv *, QList<QObject*>&&);
#endif
#ifdef QCOREEVENT_H
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QEvent*&>(JNIEnv *, QEvent*&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QTimerEvent*&>(JNIEnv *, QTimerEvent*&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QChildEvent*&>(JNIEnv *, QChildEvent*&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QEvent*&>(JNIEnv *, const QEvent*&);
extern template QTJAMBICORE_EXPORT QEvent* qtjambi_cast<QEvent*,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBICORE_EXPORT QEvent::Type qtjambi_cast<QEvent::Type,jobject&>(JNIEnv *, jobject&);
#endif
#ifdef QOBJECTDEFS_H
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QMetaMethod&>(JNIEnv *, const QMetaMethod&);
#endif
#ifdef QRECT_H
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QRect>(JNIEnv *, QRect&&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QRect&>(JNIEnv *, const QRect&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QRectF>(JNIEnv *, QRectF&&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QRectF&>(JNIEnv *, const QRectF&);
extern template QTJAMBICORE_EXPORT const QRect& qtjambi_cast<const QRect&,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBICORE_EXPORT QRect qtjambi_cast<QRect,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBICORE_EXPORT const QRectF& qtjambi_cast<const QRectF&,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBICORE_EXPORT QRectF qtjambi_cast<QRectF,jobject&>(JNIEnv *, jobject&);
#endif
#ifdef QSIZE_H
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QSize>(JNIEnv *, QSize&&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QSize&>(JNIEnv *, const QSize&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QSizeF>(JNIEnv *, QSizeF&&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QSizeF&>(JNIEnv *, const QSizeF&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QList<QSize>>(JNIEnv *, QList<QSize>&&);
extern template QTJAMBICORE_EXPORT const QSize& qtjambi_cast<const QSize&,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBICORE_EXPORT QSize qtjambi_cast<QSize,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBICORE_EXPORT QSizeF qtjambi_cast<QSizeF,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBICORE_EXPORT const QSizeF& qtjambi_cast<const QSizeF&,jobject&>(JNIEnv *, jobject&);
#endif
#ifdef QPOINT_H
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QPoint>(JNIEnv *, QPoint&&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QPoint&>(JNIEnv *, const QPoint&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QPointF>(JNIEnv *, QPointF&&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QPointF&>(JNIEnv *, const QPointF&);
extern template QTJAMBICORE_EXPORT const QList<QPointF>& qtjambi_cast<const QList<QPointF>&,jobject&>(JNIEnv *, QtJambiScope&, jobject&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QList<QPointF>>(JNIEnv *, QList<QPointF>&&);
extern template QTJAMBICORE_EXPORT const QList<QPoint>& qtjambi_cast<const QList<QPoint>&,jobject&>(JNIEnv *, QtJambiScope&, jobject&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QPoint*&>(JNIEnv *, QPoint*&);
extern template QTJAMBICORE_EXPORT const QPoint& qtjambi_cast<const QPoint&,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBICORE_EXPORT QPoint qtjambi_cast<QPoint,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBICORE_EXPORT const QPointF& qtjambi_cast<const QPointF&,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBICORE_EXPORT QPointF qtjambi_cast<QPointF,jobject&>(JNIEnv *, jobject&);
#endif
#ifdef QURL_H
extern template QTJAMBICORE_EXPORT const QUrl& qtjambi_cast<const QUrl&,jobject&>(JNIEnv *, jobject&);
#endif
#ifdef QABSTRACTITEMMODEL_H
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QAbstractItemModel*&>(JNIEnv *, QAbstractItemModel*&);
extern template QTJAMBICORE_EXPORT QAbstractItemModel* qtjambi_cast<QAbstractItemModel*,jobject&>(JNIEnv *, jobject&);
#endif
#ifdef QMARGINS_H
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QMargins>(JNIEnv *, QMargins&&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QMarginsF>(JNIEnv *, QMarginsF&&);
#endif
#ifdef QPROPERTY_H
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QBindable<int>>(JNIEnv *, QBindable<int>&&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QBindable<bool>>(JNIEnv *, QBindable<bool>&&);
#ifdef QSTRING_H
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QBindable<QString>>(JNIEnv *, QBindable<QString>&&);
#endif
#ifdef QBYTEARRAY_H
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QBindable<QByteArray>>(JNIEnv *, QBindable<QByteArray>&&);
#endif
#ifdef QOBJECT_H
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QBindable<QObject*>>(JNIEnv *, QBindable<QObject*>&&);
#endif
#endif
#ifdef QVARIANT_H
extern template QTJAMBICORE_EXPORT QMap<qint32,QVariant> qtjambi_cast<QMap<qint32,QVariant>,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QMap<qint32,QVariant>>(JNIEnv *, QMap<qint32,QVariant>&&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QMap<qint32,QVariant>&>(JNIEnv *, const QMap<qint32,QVariant>&);
#ifdef QSTRING_H
extern template QTJAMBICORE_EXPORT QMap<QString,QVariant> qtjambi_cast<QMap<QString,QVariant>,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QMultiMap<QString,QVariant>&>(JNIEnv *, const QMultiMap<QString,QVariant>&);
extern template QTJAMBICORE_EXPORT const QHash<QString,QVariant>& qtjambi_cast<const QHash<QString,QVariant>&,jobject&>(JNIEnv *, QtJambiScope&, jobject&);
#endif
#endif
#ifdef QBYTEARRAY_H
extern template QTJAMBICORE_EXPORT QHash<qint32,QByteArray> qtjambi_cast<QHash<qint32,QByteArray>,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QHash<qint32,QByteArray>>(JNIEnv *, QHash<qint32,QByteArray>&&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QMultiMap<QByteArray,QByteArray>>(JNIEnv *, QMultiMap<QByteArray,QByteArray>&&);
#endif
#ifdef QDATETIME_H
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QDateTime>(JNIEnv *, QDateTime&&);
extern template QTJAMBICORE_EXPORT const QDateTime& qtjambi_cast<const QDateTime&,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBICORE_EXPORT QDateTime qtjambi_cast<QDateTime,jobject&>(JNIEnv *, jobject&);
#endif
#ifdef QIODEVICEBASE_H
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QIODeviceBase::OpenMode&>(JNIEnv *, QIODeviceBase::OpenMode&);
#endif
#ifdef QIODEVICE_H
extern template QTJAMBICORE_EXPORT QIODevice* qtjambi_cast<QIODevice*,jobject&>(JNIEnv *, jobject&);
#endif
#ifdef QITEMSELECTIONMODEL_H
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QItemSelection&>(JNIEnv *, const QItemSelection&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QItemSelectionModel*&>(JNIEnv *, QItemSelectionModel*&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QItemSelectionModel::SelectionFlags&>(JNIEnv *, QItemSelectionModel::SelectionFlags&);
extern template QTJAMBICORE_EXPORT QItemSelectionModel::SelectionFlags qtjambi_cast<QItemSelectionModel::SelectionFlags,jobject&>(JNIEnv *, jobject&);
#endif
#ifdef QLIST_H
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QList<int>>(JNIEnv *, QList<int>&&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QList<int>&>(JNIEnv *, const QList<int>&);
extern template QTJAMBICORE_EXPORT const QList<int>& qtjambi_cast<const QList<int>&,jobject&>(JNIEnv *, QtJambiScope&, jobject&);
extern template QTJAMBICORE_EXPORT QList<int>& qtjambi_cast<QList<int>&,jobject&>(JNIEnv *, QtJambiScope&, jobject&);
extern template QTJAMBICORE_EXPORT const QList<qreal>& qtjambi_cast<const QList<qreal>&,jobject&>(JNIEnv *, QtJambiScope&, jobject&);
extern template QTJAMBICORE_EXPORT const QList<quint32>& qtjambi_cast<const QList<quint32>&,jobject&>(JNIEnv *, QtJambiScope&, jobject&);
#endif
#ifdef QLOCALE_H
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QLocale>(JNIEnv *, QLocale&&);
extern template QTJAMBICORE_EXPORT const QLocale& qtjambi_cast<const QLocale&,jobject&>(JNIEnv *, jobject&);
#endif
#ifdef QMETATYPE_H
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QMetaType>(JNIEnv *, QMetaType&&);
#endif
#ifdef QMIMEDATA_H
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QMimeData*&>(JNIEnv *, QMimeData*&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QMimeData*&>(JNIEnv *, const QMimeData*&);
extern template QTJAMBICORE_EXPORT QMimeData* qtjambi_cast<QMimeData*,jobject&>(JNIEnv *, jobject&);
#endif
#ifdef QNAMESPACE_H
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,Qt::InputMethodQuery&>(JNIEnv *, Qt::InputMethodQuery&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,Qt::ItemSelectionMode&>(JNIEnv *, Qt::ItemSelectionMode&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,Qt::DropAction&>(JNIEnv *, Qt::DropAction&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,Qt::DropActions&>(JNIEnv *, Qt::DropActions&);
extern template QTJAMBICORE_EXPORT Qt::DropActions qtjambi_cast<Qt::DropActions,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBICORE_EXPORT Qt::ItemFlags qtjambi_cast<Qt::ItemFlags,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,Qt::KeyboardModifiers&>(JNIEnv *, Qt::KeyboardModifiers&);
extern template QTJAMBICORE_EXPORT Qt::KeyboardModifiers qtjambi_cast<Qt::KeyboardModifiers,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,Qt::MatchFlags&>(JNIEnv *, Qt::MatchFlags&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,Qt::Orientation&>(JNIEnv *, Qt::Orientation&);
extern template QTJAMBICORE_EXPORT Qt::Orientation qtjambi_cast<Qt::Orientation,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBICORE_EXPORT Qt::Orientations qtjambi_cast<Qt::Orientations,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,Qt::SortOrder&>(JNIEnv *, Qt::SortOrder&);
extern template QTJAMBICORE_EXPORT Qt::WindowFlags qtjambi_cast<Qt::WindowFlags,jobject&>(JNIEnv *, jobject&);
#endif
#ifdef QREGULAREXPRESSION_H
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QRegularExpression>(JNIEnv *, QRegularExpression&&);
#endif
#if defined(QMAP_H) && defined(QSTRING_H) && defined(QVARIANT_H)
extern template QTJAMBICORE_EXPORT const QMap<QString,QVariant>& qtjambi_cast<const QMap<QString,QVariant>&,jobject&>(JNIEnv *, QtJambiScope&, jobject&);
extern template QTJAMBICORE_EXPORT QMap<QString,QVariant>& qtjambi_cast<QMap<QString,QVariant>&,jobject&>(JNIEnv *, QtJambiScope&, jobject&);
#endif
extern template QTJAMBICORE_EXPORT const char* qtjambi_cast<const char*,jstring&>(JNIEnv *, QtJambiScope&, jstring&);
extern template QTJAMBICORE_EXPORT jstring qtjambi_cast<jstring,const char*&>(JNIEnv *, const char*&);
#ifdef QTJAMBI_CAST_FUTURE_H
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QPromise<QVariant>&>(JNIEnv *, QPromise<QVariant>&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QPromise<void>&>(JNIEnv *, QPromise<void>&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QFuture<QVariant>>(JNIEnv *, QFuture<QVariant>&&);
extern template QTJAMBICORE_EXPORT const QFuture<void>& qtjambi_cast<const QFuture<void>&,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QFuture<void>>(JNIEnv *, QFuture<void>&&);
#ifdef QTJAMBI_JOBJECTWRAPPER_H
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QFuture<JObjectWrapper>>(JNIEnv *, QFuture<JObjectWrapper>&&);
#endif
#endif
#ifdef QTJAMBI_CAST_MODEL_H
extern template QTJAMBICORE_EXPORT QList<QModelIndex> qtjambi_cast<QList<QModelIndex>,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QList<QModelIndex>>(JNIEnv *, QList<QModelIndex>&&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QList<QModelIndex>&>(JNIEnv *, const QList<QModelIndex>&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QModelIndex&>(JNIEnv *, QtJambiScope&, const QModelIndex&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QModelRoleDataSpan>(JNIEnv *, QModelRoleDataSpan&&);
#endif
#ifdef QTJAMBI_CAST_TIME_H
extern template QTJAMBICORE_EXPORT std::chrono::milliseconds qtjambi_cast<std::chrono::milliseconds,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,std::chrono::milliseconds>(JNIEnv *, std::chrono::milliseconds&&);
#endif

#endif // QTJAMBICORE_CAST_H
