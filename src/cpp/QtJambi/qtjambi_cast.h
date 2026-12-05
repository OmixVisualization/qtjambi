/****************************************************************************
**
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** This file is part of Qt Jambi.
**
** ** $BEGIN_LICENSE$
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

#ifndef QTJAMBI_CONVERT_H
#define QTJAMBI_CONVERT_H
#define QTJAMBI_CONTAINERACCESS_H

#include "qtjambi_cast_object.h"

extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,const bool&>(JNIEnv *, const bool&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,const qint8&>(JNIEnv *, const qint8&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,const qint16&>(JNIEnv *, const qint16&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,const qint32&>(JNIEnv *, const qint32&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,const qint64&>(JNIEnv *, const qint64&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,const double&>(JNIEnv *, const double&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,const float&>(JNIEnv *, const float&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,const QChar&>(JNIEnv *, const QChar&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,const QObject*&>(JNIEnv *, const QObject*&);

extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,bool&>(JNIEnv *, bool&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,qint32&>(JNIEnv *, qint32&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,qint64&>(JNIEnv *, qint64&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,double&>(JNIEnv *, double&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,float&>(JNIEnv *, float&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,QChar&>(JNIEnv *, QChar&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,QObject*&>(JNIEnv *, QObject*&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,QObject* const&>(JNIEnv *, QObject* const&);

extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,bool>(JNIEnv *, bool&&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,qint16>(JNIEnv *, qint16&&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,qint32>(JNIEnv *, qint32&&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,qint64>(JNIEnv *, qint64&&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,double>(JNIEnv *, double&&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,float>(JNIEnv *, float&&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,QObject*>(JNIEnv *, QObject*&&);

#ifdef QVARIANT_H
extern template QTJAMBI_EXPORT QVariant qtjambi_cast<QVariant,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,QVariant>(JNIEnv *, QVariant&&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,QVariant&>(JNIEnv *, QVariant&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,const QVariant&>(JNIEnv *, const QVariant&);

extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,QList<QVariant>>(JNIEnv *, QList<QVariant>&&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,const QList<QVariant>&>(JNIEnv *, const QList<QVariant>&);
#endif

#ifdef QSTRING_H
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,const QString&>(JNIEnv *, const QString&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,QString&>(JNIEnv *, QString&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,QString>(JNIEnv *, QString&&);
extern template QTJAMBI_EXPORT QString qtjambi_cast<QString,jstring&>(JNIEnv *, jstring&);
extern template QTJAMBI_EXPORT jstring qtjambi_cast<jstring,QString>(JNIEnv *, QString&&);
extern template QTJAMBI_EXPORT jstring qtjambi_cast<jstring,QString&>(JNIEnv *, QString&);
extern template QTJAMBI_EXPORT jstring qtjambi_cast<jstring,const QString&>(JNIEnv *, const QString&);
extern template QTJAMBI_EXPORT QString qtjambi_cast<QString,jobject&>(JNIEnv *, jobject&);

extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,QStringList>(JNIEnv *, QStringList&&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,const QStringList&>(JNIEnv *, const QStringList&);
#endif

#ifdef QBYTEARRAY_H
extern template QTJAMBI_EXPORT QByteArray qtjambi_cast<QByteArray,jstring&>(JNIEnv *, jstring&);

extern template QTJAMBI_EXPORT QByteArray qtjambi_cast<QByteArray,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,QByteArray>(JNIEnv *, QByteArray&&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,QByteArray&>(JNIEnv *, QByteArray&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,const QByteArray&>(JNIEnv *, const QByteArray&);

extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,QList<QByteArray>>(JNIEnv *, QList<QByteArray>&&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,const QList<QByteArray>&>(JNIEnv *, const QList<QByteArray>&);
#endif

#ifdef QLATIN1STRINGVIEW_H
extern template QTJAMBI_EXPORT jstring qtjambi_cast<jstring,QLatin1StringView>(JNIEnv *, QLatin1StringView&&);
#endif

#ifdef QOBJECT_H
extern template QTJAMBI_EXPORT QObject* qtjambi_cast<QObject*,jobject&>(JNIEnv *, jobject&);
#endif

#ifdef QOBJECTDEFS_H
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,const QMetaObject*&>(JNIEnv *, const QMetaObject*&);
extern template QTJAMBI_EXPORT const QMetaObject* qtjambi_cast<const QMetaObject*,jobject&>(JNIEnv *, jobject&);
#endif

#ifdef QURL_H
extern template QTJAMBI_EXPORT QUrl qtjambi_cast<QUrl,jobject&>(JNIEnv *, jobject&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,QUrl>(JNIEnv *, QUrl&&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,QUrl&>(JNIEnv *, QUrl&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,const QUrl&>(JNIEnv *, const QUrl&);
#endif

#ifdef QVARIANT_H

#ifdef QSTRING_H
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,QMap<QString,QVariant>>(JNIEnv *, QMap<QString,QVariant>&&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,const QMap<QString,QVariant>&>(JNIEnv *, const QMap<QString,QVariant>&);

extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,QHash<QString,QVariant>>(JNIEnv *, QHash<QString,QVariant>&&);
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,const QHash<QString,QVariant>&>(JNIEnv *, const QHash<QString,QVariant>&);
#endif
#endif

#ifdef QIODEVICE_H
extern template QTJAMBI_EXPORT jobject qtjambi_cast<jobject,QIODevice*&>(JNIEnv *, QIODevice*&);
#endif


namespace QtJambiPrivate {

template<class O, class T, typename... Args>
struct qtjambi_nojni_plain_cast{
    typedef std::remove_reference_t<O> O_noref;
    typedef std::remove_reference_t<T> T_noref;
    typedef std::remove_cv_t<O_noref> O_noconst;
    typedef std::remove_cv_t<T_noref> T_noconst;
    static constexpr bool is_same = std::is_same_v<O_noref, T_noref>;
    static constexpr bool is_O_arithmetic = std::is_arithmetic_v<O_noconst>;
    static constexpr bool is_O_enum = std::is_enum_v<O_noconst>;

    static O cast(T in, Args... args){
        Q_STATIC_ASSERT(unuseArgs(sizeof(args)...));
        if constexpr(is_same){
            return in;
        }else if constexpr(is_O_arithmetic || is_O_enum){
            return static_cast<O>(in);
        }else if constexpr(std::is_same_v<T_noconst,QtJambiNativeID>){
            if constexpr(std::is_pointer_v<O>){
                return QtJambiAPI::objectFromNativeId<std::remove_pointer_t<O>>(in);
            }else if constexpr(std::is_reference_v<O>){
                if constexpr(std::is_const_v<O_noref>
                              && is_default_constructible_v<O_noconst>){
                    return QtJambiAPI::valueReferenceFromNativeId<O_noconst>(in);
                }else{
                    auto env = cast_var_args<Args...>::env(args...);
                    return QtJambiAPI::objectReferenceFromNativeId<O_noconst>(env, in);
                }
            }else{
                return QtJambiAPI::valueFromNativeId<O_noconst>(in);
            }
        }else{
            Q_STATIC_ASSERT_X(is_same, "Cannot cast types");
            throw;
        }
    }
};

template<typename O, typename T, typename I, bool fixSize, typename... Args>
struct qtjambi_array_cast;

template<class O, class T, class I, typename... Args>
static constexpr auto qtjambi_cast_array() {
    constexpr bool fixSize = std::is_same_v<I,void> ? true : !(std::is_reference_v<I> || std::is_pointer_v<I>) || std::is_const_v<I>;
    QTJAMBI_CAST_INCLUDE_CHECK(QtJambi/ArrayCast, is_complete_v<qtjambi_array_cast<O, std::remove_reference_t<T>, I, fixSize, Args...>>);
    return qtjambi_array_cast<O, std::remove_reference_t<T>, I, fixSize, Args...>{};
}

template<bool forward,
         typename EnumType,
         typename NativeType, bool is_pointer, bool is_const, bool is_reference, bool is_rvalue, typename... Args>
struct qtjambi_enum_cast;

template<bool forward,
         typename EnumType,
         typename NativeType, bool is_pointer, bool is_const, bool is_reference, bool is_rvalue, typename... Args>
static constexpr auto qtjambi_cast_enum() {
    QTJAMBI_CAST_INCLUDE_CHECK(QtJambi/EnumCast, is_complete_v<qtjambi_enum_cast<forward, EnumType, NativeType, is_pointer, is_const, is_reference, is_rvalue, Args...>>);
    return qtjambi_enum_cast<forward, EnumType, NativeType, is_pointer, is_const, is_reference, is_rvalue, Args...>{};
}

template<bool forward,
         typename ArithmeticType,
         typename NativeType, bool is_pointer, bool is_const, bool is_reference, bool is_rvalue, typename... Args>
struct qtjambi_arithmetic_cast;

template<bool forward,
         typename ArithmeticType,
         typename NativeType, bool is_pointer, bool is_const, bool is_reference, bool is_rvalue, typename... Args>
static constexpr auto qtjambi_cast_arithmetic() {
    QTJAMBI_CAST_INCLUDE_CHECK(QtJambi/ArithmeticCast, is_complete_v<qtjambi_arithmetic_cast<forward, ArithmeticType, NativeType, is_pointer, is_const, is_reference, is_rvalue, Args...>>);
    return qtjambi_arithmetic_cast<forward, ArithmeticType, NativeType, is_pointer, is_const, is_reference, is_rvalue, Args...>{};
}

template<class O, class T_in, typename... Args>
static constexpr auto qtjambi_cast_all() {
    constexpr bool is_rvalue = !((std::is_array_v<std::remove_reference_t<T_in>> || std::is_reference_v<T_in> || std::is_pointer_v<std::decay_t<T_in>>) && !std::is_rvalue_reference_v<T_in>);
    typedef std::conditional_t<std::is_array_v<std::remove_reference_t<T_in>>, std::decay_t<T_in>, T_in> T;
    if constexpr(is_jni_object_type_v<O>){
        return qtjambi_jobject_cast<true,
                                    typename qtjambi_cast_types<O>::T_noconst,
                                    std::remove_cv_t<std::remove_pointer_t<typename qtjambi_cast_types<T>::T_noconst>>,
                                    std::is_pointer_v<typename qtjambi_cast_types<T>::T_noref>,
                                    std::is_const_v<std::conditional_t<std::is_pointer_v<typename qtjambi_cast_types<T>::T_noref>, std::remove_pointer_t<typename qtjambi_cast_types<T>::T_noref>, typename qtjambi_cast_types<T>::T_noref>>,
                                    (std::is_reference_v<T> || is_rvalue) && !std::is_pointer_v<typename qtjambi_cast_types<T>::T_noref>, is_rvalue, Args...>{};
    }else if constexpr(is_jni_object_type_v<typename qtjambi_cast_types<T>::T_noconst>){
        return qtjambi_jobject_cast<false,
                                    typename qtjambi_cast_types<T>::T_noconst,
                                    std::remove_cv_t<std::remove_pointer_t<typename qtjambi_cast_types<O>::T_noconst>>,
                                    std::is_pointer_v<typename qtjambi_cast_types<O>::T_noref>,
                                    std::is_const_v<std::conditional_t<std::is_pointer_v<typename qtjambi_cast_types<O>::T_noref>, std::remove_pointer_t<typename qtjambi_cast_types<O>::T_noref>, typename qtjambi_cast_types<O>::T_noref>>,
                                    std::is_reference_v<O> && !std::is_pointer_v<typename qtjambi_cast_types<O>::T_noref>, false, Args...>{};

    }else if constexpr(std::is_arithmetic_v<O>
                         || std::is_same_v<O,QChar>
                         || std::is_same_v<O,QLatin1Char>){
        return qtjambi_cast_arithmetic<true,
                                       O,
                                       std::remove_cv_t<std::remove_pointer_t<typename qtjambi_cast_types<T>::T_noconst>>,
                                       std::is_pointer_v<typename qtjambi_cast_types<T>::T_noref>,
                                       std::is_const_v<std::conditional_t<std::is_pointer_v<typename qtjambi_cast_types<T>::T_noref>, std::remove_pointer_t<typename qtjambi_cast_types<T>::T_noref>, typename qtjambi_cast_types<T>::T_noref>>,
                                       (std::is_reference_v<T> || is_rvalue) && !std::is_pointer_v<typename qtjambi_cast_types<T>::T_noref>, is_rvalue, Args...>();

    }else if constexpr(std::is_arithmetic_v<typename qtjambi_cast_types<T>::T_noconst>
                         || std::is_same_v<typename qtjambi_cast_types<T>::T_noconst,QChar>
                         || std::is_same_v<typename qtjambi_cast_types<T>::T_noconst,QLatin1Char>){
        return qtjambi_cast_arithmetic<false,
                                       typename qtjambi_cast_types<T>::T_noconst,
                                       std::remove_cv_t<std::remove_pointer_t<typename qtjambi_cast_types<O>::T_noconst>>,
                                       std::is_pointer_v<typename qtjambi_cast_types<O>::T_noref>,
                                       std::is_const_v<std::conditional_t<std::is_pointer_v<typename qtjambi_cast_types<O>::T_noref>, std::remove_pointer_t<typename qtjambi_cast_types<O>::T_noref>, typename qtjambi_cast_types<O>::T_noref>>,
                                       std::is_reference_v<O> && !std::is_pointer_v<typename qtjambi_cast_types<O>::T_noref>, false, Args...>();

    }else if constexpr(std::is_enum_v<O>){
        return qtjambi_cast_enum<true,
                                 O,
                                 std::remove_cv_t<std::remove_pointer_t<typename qtjambi_cast_types<T>::T_noconst>>,
                                 std::is_pointer_v<typename qtjambi_cast_types<T>::T_noref>,
                                 std::is_const_v<std::conditional_t<std::is_pointer_v<typename qtjambi_cast_types<T>::T_noref>, std::remove_pointer_t<typename qtjambi_cast_types<T>::T_noref>, typename qtjambi_cast_types<T>::T_noref>>,
                                 (std::is_reference_v<T> || is_rvalue) && !std::is_pointer_v<typename qtjambi_cast_types<T>::T_noref>, is_rvalue, Args...>();

    }else if constexpr(std::is_enum_v<typename qtjambi_cast_types<T>::T_plain> && !std::is_same_v<typename qtjambi_cast_types<T>::T_plain,QtJambiNativeID>){
        return qtjambi_cast_enum<false,
                                 typename qtjambi_cast_types<T>::T_noconst,
                                 std::remove_cv_t<std::remove_pointer_t<typename qtjambi_cast_types<O>::T_noconst>>,
                                 std::is_pointer_v<typename qtjambi_cast_types<O>::T_noref>,
                                 std::is_const_v<std::conditional_t<std::is_pointer_v<typename qtjambi_cast_types<O>::T_noref>, std::remove_pointer_t<typename qtjambi_cast_types<O>::T_noref>, typename qtjambi_cast_types<O>::T_noref>>,
                                 std::is_reference_v<O> && !std::is_pointer_v<typename qtjambi_cast_types<O>::T_noref>, false, Args...>();

    }else{
        return qtjambi_nojni_plain_cast<O,T, Args...>{};
    }
}

template<typename Iterator, typename... Args>
struct qtjambi_associative_iterator_cast;

template<typename Iterator, typename... Args>
struct qtjambi_sequential_iterator_cast;

template<class T, typename... Args>
static constexpr auto qtjambi_cast_iterator() {
    if constexpr(supports_key_v<T>){
        QTJAMBI_CAST_INCLUDE_CHECK(QtJambi/IteratorCast, is_complete_v<qtjambi_associative_iterator_cast<T, Args...>>);
        return qtjambi_associative_iterator_cast<T, Args...>{};
    }else{
        QTJAMBI_CAST_INCLUDE_CHECK(QtJambi/IteratorCast, is_complete_v<qtjambi_sequential_iterator_cast<T, Args...>>);
        return qtjambi_sequential_iterator_cast<T, Args...>{};
    }
}

template<typename...Args>
struct iterator_arg_test : std::false_type{
};

template<class ID, class Iter, typename...Args>
struct iterator_arg_test<ID,Iter,Args...> : std::is_same<QtJambiNativeID,std::remove_cv_t<std::remove_reference_t<ID>>>{
};

template<typename...Args>
struct int_arg_test : std::false_type{
};

template<class I, typename...Args>
struct int_arg_test<I,Args...> : std::is_integral<std::remove_reference_t<I>>{
};

template<class O, class T, typename... Args>
static constexpr auto qtjambi_cast_args() {
    using O_noref = std::remove_reference_t<O>;
    using T_noref = std::remove_reference_t<T>;
    if constexpr(int_arg_test<Args...>::value){
        return qtjambi_cast_array<O, T_noref, Args...>();
    }else if constexpr(std::is_pointer_v<O> && is_jni_array_type_v<T_noref>){
        return qtjambi_cast_array<O,T_noref,void,Args...>();
    }else if constexpr(std::is_array_v<T_noref> && (is_jni_array_type_v<O> || std::is_same_v<O, jobject> || std::is_same_v<O, jcoreobject>)){
        return qtjambi_cast_array<O,T,void,Args...>();
    }else if constexpr(std::is_array_v<O_noref> && std::extent_v<O_noref> > 0 && (is_jni_array_type_v<T_noref>
                                                                                    || std::is_same_v<T_noref, jstring>
                                                                                    || std::is_same_v<T_noref, jobject>)){
        return qtjambi_cast_array<O,T,void,Args...>();
    }else if constexpr(std::is_same_v<O, jobject> && iterator_arg_test<T,Args...>::value){
        return qtjambi_cast_iterator<Args...>();
    }else{
        return qtjambi_cast_all<O, T, Args...>();
    }
}

template<class O, typename... Args>
struct qtjambi_cast_impl : decltype(qtjambi_cast_args<O, Args...>()){};

} // namespace QtJambiPrivate

#endif // QTJAMBI_CONVERT_H
