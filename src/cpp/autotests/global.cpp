/****************************************************************************
**
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
** Copyright (C) 1992-2009 Nokia. All rights reserved.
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
**
** $END_LICENSE$
**
** This file is provided AS IS with NO WARRANTY OF ANY KIND, INCLUDING THE
** WARRANTY OF DESIGN, MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
**
****************************************************************************/

#include "global.h"

#include <QtCore/QDebug>
#include <QtCore/QtCore>
#include <QtGui/QtGui>
#if QT_CONFIG(vulkan) && __has_include(<vulkan/vulkan.h>)
#include <QtGui/QVulkanInstance>
#endif
#ifndef QTJAMBI_NO_QUICK
#include <QtQuick/QQuickItem>
#endif
#ifndef QTJAMBI_NO_WIDGETS
#include <QtWidgets/QtWidgets>
#endif
#include <QtJambi/QtJambiAPI>
#include <QtJambi/registryapi.h>
#include "general.h"
#include <QtJambi/ModelCast>
#include <QtJambi/FutureCast>
#include <QtJambi/ArrayCast>
#include <QtJambi/EnumCast>
#include <QtJambi/ArithmeticCast>
#include <QtJambi/SmartPointerCast>
#include <QtJambi/Template1Cast>
#include <QtJambi/Template2Cast>
#include <QtJambi/Template3Cast>
#include <QtJambi/Template4Cast>
#include <QtJambi/Template5Cast>
#include <QtJambi/ContainerCast>
#include <QtJambi/StringAPI>
#include <QtJambi/BufferAPI>
#include <QtJambiQml/Cast>
#include <QtJambiWidgets/Cast>
#include <QtJambi/QList>
#include <QtJambi/QVariantList>
#include <QtJambi/QObjectList>
#include <QtJambi/QStringList>
#include <QtJambi/QByteArrayList>
#include <QtJambi/QPair>
#include <QtJambi/QSet>
#include <QtJambi/QMap>
#include <QtJambi/QHash>
#include <QtJambi/QMultiMap>
#include <QtJambi/QMultiHash>
#include <cstdlib>
#include <cstdarg>
#include <cstdio>
#include <atomic>
#include <thread>
#include <vector>
#if defined(Q_OS_WIN)
#include <QtCore/qt_windows.h>
#elif defined(Q_OS_UNIX)
#include <signal.h>
#include <unistd.h>
#endif

QT_WARNING_DISABLE_DEPRECATED
QT_WARNING_DISABLE_GCC("-Wdeprecated-declarations")

class UnknownKey{
public:
    UnknownKey(int){}
};

//bool operator <(const UnknownKey&,const UnknownKey&){return false;}
//bool operator ==(const UnknownKey&,const UnknownKey&){return false;}
uint qHash(const UnknownKey&){return 0;}

class UnknownClass{
public:
    UnknownClass(int){}
};
bool operator ==(const UnknownClass&,const UnknownClass&){return false;}
//bool operator <(const UnknownClass&,const UnknownClass&){return false;}
uint qHash(const UnknownClass&){return 0;}
#if QT_VERSION < QT_VERSION_CHECK(6, 8, 0)
uint qHash(const QMap<QString,int>&){return 0;}
#endif

#ifndef QTJAMBI_NO_WIDGETS
class CalendarWidgetAccessor: public QCalendarWidget {
public:
    void paintCellAccess(QPainter *p) {
        paintCell(p, QRect(), QDate::currentDate());
    }
};
void General::callPaintCell(QCalendarWidget *w, QPainter *painter) {
    QPainter localPainter;
    if (!painter)
        painter = &localPainter;

    static_cast<CalendarWidgetAccessor *>(w)->paintCellAccess(painter);
}

void General::callPaintCellNull(QCalendarWidget *w) {
    static_cast<CalendarWidgetAccessor *>(w)->paintCellAccess(nullptr);
}
#endif

bool General::canVulkan(){
#if QT_CONFIG(vulkan)
    return true;
#else
    return false;
#endif
}

bool General::hasVulkanInstance(QWindow* window){
#if QT_CONFIG(vulkan)
    return window->vulkanInstance();
#else
    Q_UNUSED(window)
    return false;
#endif
}

bool General::canCreateVulkanInstance(){
#if QT_CONFIG(vulkan) && __has_include(<vulkan/vulkan.h>)
    QVulkanInstance inst;
    return inst.create();
#else
    return false;
#endif
}

class Runner : public QThread{
public: void runMe(){run();}
};

#ifdef Q_OS_MAC
QByteArray StringSysctlByName(const char* name);
#endif

QString General::stringSysctlByName(const char* name){
    Q_UNUSED(name)
#ifdef Q_OS_MAC
    return QString::fromUtf8(StringSysctlByName(name));
#else
    return {};
#endif
}

void General::run(QThread* runnable){
    if(runnable)static_cast<Runner*>(runnable)->runMe();
}

void General::run(QRunnable* runnable){
    if(runnable)runnable->run();
}

void General::std_terminate(){
    std::terminate();
}

void General::std_exit(int i){
    std::exit(i);
}

void General::std_abort(){
    std::abort();
}

// ends the process at once, without exit handlers, static destructors and DLL detach code (which can hang)
void General::c_kill(){
#if defined(Q_OS_WIN)
    TerminateProcess(GetCurrentProcess(), 1);
#elif defined(Q_OS_UNIX)
    kill(getpid(), SIGKILL);
#endif
}

void General::c_exit(int i){
    exit(i);
}

void General::c_abort(){
    abort();
}

void General::badAccess(){
    // deliberately invalid address; explicitly truncated on 32-bit targets (0xFEBABE00, still invalid)
    qintptr p = qintptr(quintptr(0x00CAFEBABE00ULL));
    QMutex* mutex = reinterpret_cast<QMutex*>(p);
    mutex->lock();
    mutex->unlock();
}

void General::uncaughtException(){
    throw "General::uncaughtException";
}

void General::badVirtual(){
    // deliberately invalid address; explicitly truncated on 32-bit targets (0xFEBABE00, still invalid)
    qintptr p = qintptr(quintptr(0x00CAFEBABE00ULL));
    QObject* object = reinterpret_cast<QObject*>(p);
    QEvent event(QEvent::Enter);
    object->event(&event);
}

void General::qtjambi_jni_test(JNIEnv * env, jobject object){
    jclass cls = env->FindClass("Ljava/lang/String;");
    jobject null = nullptr;
    bool isInstance1 = env->IsInstanceOf(null, cls);
    bool isInstance2 = env->IsInstanceOf(object, cls);
    jfieldID mtd = env->GetFieldID(cls, "value", "[B");
    jobject l = env->GetObjectField(object, mtd);
    printf("isInstance1=%i\n", isInstance1);
    printf("isInstance2=%i\n", isInstance2);
    printf("result=%p\n", l);
}

// Arguments of the last call of a void test function, checked by TestQFunctionPointer.
// Integers are recorded as qint64, characters and objects as QString.
QVariantList& lastFunctionArguments(){
    static QVariantList arguments;
    return arguments;
}

template<typename... Args>
void recordArguments(const Args&... args){
    QVariantList arguments{QVariant::fromValue(args)...};
    qInfo() << "args:" << arguments;
    lastFunctionArguments() = std::move(arguments);
}

QVariantList FunctionalTest::lastArguments(){
    QVariantList result;
    result.swap(lastFunctionArguments());
    return result;
}

QString formatVariadic(const char* format, va_list args){
    va_list copy;
    va_copy(copy, args);
    int length = vsnprintf(nullptr, 0, format, copy);
    va_end(copy);
    if(length<=0)
        return {};
    QByteArray buffer(length, '\0');
    vsnprintf(buffer.data(), size_t(length)+1, format, args);
    return QString::fromUtf8(buffer);
}

void fun0(){
    recordArguments(QStringLiteral("Hello World!"));
}

void fun1(int i){
    recordArguments(qint64(i));
}

void fun2(bool b){
    recordArguments(b);
}

void fun3(double d){
    recordArguments(d);
}

void fun4(float f){
    recordArguments(f);
}

void fun5(QChar c){
    recordArguments(QString(c));
}

void fun6(QString strg){
    recordArguments(strg);
}

void fun7(const QString& strg){
    recordArguments(strg);
}

void fun8(QObject* obj){
    recordArguments(obj ? obj->objectName() : QStringLiteral("null"));
}

void fun9(std::nullptr_t n){
    recordArguments(n==nullptr ? QStringLiteral("null") : QStringLiteral("not null"));
}

void fun10(JNIEnv* env){
    recordArguments(qint64(quintptr(env)));
}

void fun11(char c, int i){
    recordArguments(qint64(c), qint64(i));
}

void fun12(char c, bool b){
    recordArguments(qint64(c), b);
}

void fun13(int i, double d){
    recordArguments(qint64(i), d);
}

void fun14(long long j, float f){
    recordArguments(qint64(j), f);
}

void fun15(char c, QChar ch){
    recordArguments(qint64(c), QString(ch));
}

void fun16(char c, QString strg){
    recordArguments(qint64(c), strg);
}

void fun17(char c, const QString& strg){
    recordArguments(qint64(c), strg);
}

void fun18(char c, QObject* obj){
    recordArguments(qint64(c), obj ? obj->objectName() : QStringLiteral("null"));
}

void fun19(char c, std::nullptr_t n){
    recordArguments(qint64(c), n==nullptr ? QStringLiteral("null") : QStringLiteral("not null"));
}

void fun20(char c, JNIEnv* env){
    recordArguments(qint64(c), qint64(quintptr(env)));
}

int fun21(int i){
    return i;
}

bool fun22(bool b){
    return b;
}

double fun23(double d){
    return d;
}

float fun24(float f){
    return f;
}

QChar fun25(QChar c){
    return c;
}

QString fun26(QString strg){
    return strg;
}

QString fun27(const QString& strg){
    return strg;
}

QObject* fun28(QObject* obj){
    return obj;
}

QColor fun29(){
    return QColor(Qt::darkBlue);
}

QList<QVariant> fun30(QString s, QObject* o, qint64 j, qint16 i16, double d, const QColor& color, const QStringList& list, QRectF rect, QFont font){
    return {QVariant::fromValue(s),
                QVariant::fromValue(o),
                QVariant::fromValue(j),
                QVariant::fromValue(i16),
                QVariant::fromValue(d),
                QVariant::fromValue(color),
                QVariant::fromValue(list),
                QVariant::fromValue(rect),
                QVariant::fromValue(font)};
}

Qt::AlignmentFlag fun31(Qt::AlignmentFlag flag){
    return flag;
}

Qt::Alignment fun32(Qt::Alignment flag){
    return flag;
}

QDir fun33(const QDir& dir){
    return dir;
}

QVariant fun34(const QVariant& value){
    return value;
}

char16_t fun35(char16_t value){
    return value;
}

wchar_t fun36(wchar_t value){
    return value;
}

void fun37(char c, short s, int i, long long j, Qt::GlobalColor col, Qt::Alignment flag){
    recordArguments(qint64(c), qint64(s), qint64(i), qint64(j), qint64(col), qint64(int(flag)));
}

void fun38(const QDir& arg){
    recordArguments(arg.path());
}

void fun39(const QColor& arg){
    recordArguments(arg.name(QColor::HexArgb));
}

void fun40(QColor& arg){
    recordArguments(arg.name(QColor::HexArgb));
    arg = QColor(Qt::darkMagenta);
}

void fun41(const QRect& arg){
    recordArguments(arg);
}

void fun42(QRect arg){
    recordArguments(arg);
}

void fun43(QDir arg){
    recordArguments(arg.path());
}

QRect fun44(){
    qInfo() << "here I am";
    return QRect(8,2,4,9);
}

Qt::Alignment fun45(){
    qInfo() << "here I am";
    return Qt::Alignment(Qt::AlignVCenter | Qt::AlignJustify);
}

void fun46(QMap<QString,QRect> arg){
    recordArguments(qint64(arg.size()), arg.value(QStringLiteral("Rect1")));
}

void fun47(const QMap<QString,QRect>& arg){
    recordArguments(qint64(arg.size()), arg.value(QStringLiteral("Rect1")));
}

void fun48(QString& strg){
    recordArguments(strg);
    strg = QLatin1String("Test");
}

void fun49(int* array, int size){
    for(int i=0; i<size; ++i){
        qInfo() << "array[" << i << "] = " << array[i];
        array[i] = i;
    }
}

void fun50(QRectF* array, int size){
    for(int i=0; i<size; ++i){
        qInfo() << "array[" << i << "] = " << array[i];
        array[i] = QRectF(0,0,i+1,i*2+1);
    }
}

void fun51(const char* format,...){
    va_list args;
    va_start(args, format);
    QString text = formatVariadic(format, args);
    va_end(args);
    recordArguments(text);
}

typedef void (*Runnable)();

Runnable fun52(Runnable runnable){
    if(runnable)
        runnable();
    return runnable;
}

typedef void (*UnknownFunction1)(int);

void fun53(UnknownFunction1 function){
    if(function)
        function(987654321);
}

typedef qlonglong(*UnknownFunction2)(double, int, const QColor&, Qt::Alignment);

qlonglong fun54(UnknownFunction2 function){
    if(function)
        return function(9.12345, 10, Qt::blue, Qt::AlignLeft | Qt::AlignTop);
    return 0;
}

typedef UnknownFunction1(*UnknownFunction3)(UnknownFunction2 f2);

UnknownFunction1 fun55(UnknownFunction3 function){
    if(function)
        return function([](double d, int i, const QColor& c, Qt::Alignment a) -> qlonglong{
            return qlonglong((i + int(c.rgba()) + int(a)) * d);
        });
    return nullptr;
}

// more floating point arguments than registers; the weights detect a wrong order
double fun56(double a1, double a2, double a3, double a4, double a5, double a6, double a7, double a8, double a9, double a10){
    return a1*1 + a2*2 + a3*3 + a4*4 + a5*5 + a6*6 + a7*7 + a8*8 + a9*9 + a10*10;
}

// more integer arguments than registers, mixed 32/64 bit
qint64 fun57(int a1, qint64 a2, int a3, qint64 a4, int a5, qint64 a6, int a7, qint64 a8, int a9){
    return qint64(a1)*1 + a2*2 + qint64(a3)*3 + a4*4 + qint64(a5)*5 + a6*6 + qint64(a7)*7 + a8*8 + qint64(a9)*9;
}

// interleaved integer and floating point arguments beyond the registers of both classes
double fun58(int a1, double a2, int a3, float a4, qint64 a5, double a6, short a7, float a8, int a9, double a10,
             int a11, double a12, int a13, double a14, int a15, double a16, int a17, double a18, int a19, double a20){
    return a1*1 + a2*2 + a3*3 + double(a4)*4 + double(a5)*5 + a6*6 + a7*7 + double(a8)*8 + a9*9 + a10*10
           + a11*11 + a12*12 + a13*13 + a14*14 + a15*15 + a16*16 + a17*17 + a18*18 + a19*19 + a20*20;
}

// 16 byte floating point struct returned (SysV: xmm0/xmm1, arm64: d0/d1, Win64: hidden result)
QPointF fun59(double x, double y){
    return QPointF(x, y);
}

// 32 byte floating point struct by value and returned (arm64: HFA in d0-d3)
QRectF fun60(QRectF r){
    return r.translated(1, 2);
}

// 8 byte integer struct by value and returned
QPoint fun61(QPoint p){
    return p*2;
}

QSize fun62(QSize a, QSize b){
    return a + b;
}

// struct after the integer registers are used up
QRect fun63(int a, int b, int c, int d, int e, int f, QRect r){
    return r.translated(a + b + c, d + e + f);
}

// floating point struct after the floating point registers are used up
QRectF fun64(double a, double b, double c, double d, double e, double f, double g, double h, QRectF r){
    return r.translated(a + b + c + d, e + f + g + h);
}

QLineF fun65(QPointF a, QPointF b){
    return QLineF(a, b);
}

// class with non-trivial copy constructor (MSVC: pointer to a temporary copy) by value and returned
QMap<QString,QRect> fun66(QMap<QString,QRect> map){
    map.insert(QStringLiteral("Added"), QRect(1,2,3,4));
    return map;
}

QString fun67(QString a, int i, const QString& b){
    return a + QString::number(i) + b;
}

// variadic arguments with default argument promotion (float, short, char)
QString fun68(const char* format, ...){
    va_list args;
    va_start(args, format);
    QString text = formatVariadic(format, args);
    va_end(args);
    return text;
}

// callbacks (closures)
typedef double(*CallbackDoubleFloat)(double, float);
double fun69(CallbackDoubleFloat function){
    return function ? function(1.25, 2.5f) : -1;
}

typedef float(*CallbackFloat)(float);
float fun70(CallbackFloat function){
    return function ? function(3.5f) : -1;
}

typedef QRectF(*CallbackRectF)(QRectF);
QRectF fun71(CallbackRectF function){
    return function ? function(QRectF(1,2,3,4)) : QRectF();
}

typedef QPointF(*CallbackPointF)(QPointF, QPoint);
QPointF fun72(CallbackPointF function){
    return function ? function(QPointF(0.5, 1.5), QPoint(3, 4)) : QPointF();
}

typedef QString(*CallbackString)(QString, const QString&);
QString fun73(CallbackString function){
    return function ? function(QStringLiteral("abc"), QStringLiteral("def")) : QString();
}

typedef QMap<QString,QRect>(*CallbackMap)(QMap<QString,QRect>);
QMap<QString,QRect> fun74(CallbackMap function){
    QMap<QString,QRect> map;
    map.insert(QStringLiteral("Rect1"), QRect(6,6,2,1));
    return function ? function(map) : QMap<QString,QRect>();
}

typedef double(*CallbackMixed)(int, double, int, float, qint64, double, short, float, int, double,
                                int, double, int, double, int, double, int, double, int, double);
double fun75(CallbackMixed function){
    return function ? function(1, 1.5, 2, 2.5f, 3, 3.5, 4, 4.5f, 5, 5.5, 6, 6.5, 7, 7.5, 8, 8.5, 9, 9.5, 10, 10.5) : -1;
}

typedef qint64(*CallbackIntegers)(int, qint64, int, qint64, int, qint64, int, qint64, int);
qint64 fun76(CallbackIntegers function){
    return function ? function(1, 2000000000000LL, 3, 4000000000000LL, 5, 6000000000000LL, 7, 8000000000000LL, 9) : -1;
}

typedef int(*CallbackInt)(int);
// calls the callback from native threads (not attached to the JVM before)
qint64 fun77(CallbackInt function, int threadCount){
    if(!function)
        return -1;
    std::atomic<qint64> sum{0};
    std::vector<std::thread> threads;
    for(int i=0; i<threadCount; ++i){
        threads.emplace_back([function, i, &sum](){
            sum += function(i+1);
        });
    }
    for(std::thread& thread : threads)
        thread.join();
    return sum;
}

int fun78(CallbackInt function){
    return function ? function(5) : -1;
}

// address of a callback
qint64 fun79(Runnable function){
    return qint64(quintptr(function));
}

// Natives of io.qt.autotests.FunctionPointerNatives: function pointers created by QFunctionPointer.of()
// used from C++ (std::function, stored function pointers)
namespace{
std::function<int(int)>& storedStdFunction(){
    static std::function<int(int)> function;
    return function;
}
QFunctionPointer gStoredFunctionPointer = nullptr;
}

extern "C" Q_DECL_EXPORT jint JNICALL Java_io_qt_autotests_FunctionPointerNatives_callAsStdFunction(JNIEnv *env, jclass, jobject functionPointer, jint value){
    try{
        std::function<int(int)> function = qtjambi_cast<std::function<int(int)>>(env, functionPointer);
        return function ? function(value) : -1;
    }catch(const JavaException& exn){
        exn.raiseInJava(env);
    }
    return 0;
}

extern "C" Q_DECL_EXPORT jdouble JNICALL Java_io_qt_autotests_FunctionPointerNatives_callAsDoubleStdFunction(JNIEnv *env, jclass, jobject functionPointer, jdouble value){
    try{
        std::function<double(double)> function = qtjambi_cast<std::function<double(double)>>(env, functionPointer);
        return function ? function(value) : -1;
    }catch(const JavaException& exn){
        exn.raiseInJava(env);
    }
    return 0;
}

extern "C" Q_DECL_EXPORT void JNICALL Java_io_qt_autotests_FunctionPointerNatives_storeStdFunction(JNIEnv *env, jclass, jobject functionPointer){
    try{
        storedStdFunction() = qtjambi_cast<std::function<int(int)>>(env, functionPointer);
    }catch(const JavaException& exn){
        exn.raiseInJava(env);
    }
}

extern "C" Q_DECL_EXPORT jint JNICALL Java_io_qt_autotests_FunctionPointerNatives_callStoredStdFunction(JNIEnv *, jclass, jint value){
    return storedStdFunction() ? storedStdFunction()(value) : -1;
}

extern "C" Q_DECL_EXPORT void JNICALL Java_io_qt_autotests_FunctionPointerNatives_clearStoredStdFunction(JNIEnv *, jclass){
    storedStdFunction() = nullptr;
}

extern "C" Q_DECL_EXPORT jobject JNICALL Java_io_qt_autotests_FunctionPointerNatives_stdFunctionRoundTrip(JNIEnv *env, jclass, jobject functionPointer){
    try{
        std::function<int(int)> function = qtjambi_cast<std::function<int(int)>>(env, functionPointer);
        return qtjambi_cast<jobject>(env, function);
    }catch(const JavaException& exn){
        exn.raiseInJava(env);
    }
    return nullptr;
}

extern "C" Q_DECL_EXPORT void JNICALL Java_io_qt_autotests_FunctionPointerNatives_storeFunctionPointer(JNIEnv *env, jclass, jobject functionPointer){
    try{
        QFunctionPointer* ptr = functionPointer ? QtJambiAPI::convertJavaInterfaceToNative<QFunctionPointer>(env, functionPointer) : nullptr;
        gStoredFunctionPointer = ptr ? *ptr : nullptr;
    }catch(const JavaException& exn){
        exn.raiseInJava(env);
    }
}

extern "C" Q_DECL_EXPORT jint JNICALL Java_io_qt_autotests_FunctionPointerNatives_callStoredFunctionPointer(JNIEnv *, jclass, jint value){
    return gStoredFunctionPointer ? reinterpret_cast<int(*)(int)>(gStoredFunctionPointer)(value) : -1;
}

extern "C" Q_DECL_EXPORT jobject JNICALL Java_io_qt_autotests_FunctionPointerNatives_storedFunctionPointerOwner(JNIEnv *env, jclass){
    return QtJambiAPI::findJavaClosureOwner(env, gStoredFunctionPointer);
}

extern "C" Q_DECL_EXPORT void JNICALL Java_io_qt_autotests_FunctionPointerNatives_clearStoredFunctionPointer(JNIEnv *, jclass){
    gStoredFunctionPointer = nullptr;
}

// calls the stored function pointer on another thread while the test disposes it
extern "C" Q_DECL_EXPORT jint JNICALL Java_io_qt_autotests_FunctionPointerNatives_callStoredFunctionPointerRepeatedly(JNIEnv *, jclass, jint count){
    QFunctionPointer fp = gStoredFunctionPointer;
    if(!fp)
        return -1;
    jint sum = 0;
    std::thread thread([fp, count, &sum](){
        for(jint i=0; i<count; ++i)
            sum += reinterpret_cast<int(*)(int)>(fp)(1);
    });
    thread.join();
    return sum;
}

QFunctionPointer FunctionalTest::getFunction(int id){
    static QFunctionPointer functionPointers[] = {
        reinterpret_cast<QFunctionPointer>(&fun0),
        reinterpret_cast<QFunctionPointer>(&fun1),
        reinterpret_cast<QFunctionPointer>(&fun2),
        reinterpret_cast<QFunctionPointer>(&fun3),
        reinterpret_cast<QFunctionPointer>(&fun4),
        reinterpret_cast<QFunctionPointer>(&fun5),
        reinterpret_cast<QFunctionPointer>(&fun6),
        reinterpret_cast<QFunctionPointer>(&fun7),
        reinterpret_cast<QFunctionPointer>(&fun8),
        reinterpret_cast<QFunctionPointer>(&fun9),
        reinterpret_cast<QFunctionPointer>(&fun10),
        reinterpret_cast<QFunctionPointer>(&fun11),
        reinterpret_cast<QFunctionPointer>(&fun12),
        reinterpret_cast<QFunctionPointer>(&fun13),
        reinterpret_cast<QFunctionPointer>(&fun14),
        reinterpret_cast<QFunctionPointer>(&fun15),
        reinterpret_cast<QFunctionPointer>(&fun16),
        reinterpret_cast<QFunctionPointer>(&fun17),
        reinterpret_cast<QFunctionPointer>(&fun18),
        reinterpret_cast<QFunctionPointer>(&fun19),
        reinterpret_cast<QFunctionPointer>(&fun20),
        reinterpret_cast<QFunctionPointer>(&fun21),
        reinterpret_cast<QFunctionPointer>(&fun22),
        reinterpret_cast<QFunctionPointer>(&fun23),
        reinterpret_cast<QFunctionPointer>(&fun24),
        reinterpret_cast<QFunctionPointer>(&fun25),
        reinterpret_cast<QFunctionPointer>(&fun26),
        reinterpret_cast<QFunctionPointer>(&fun27),
        reinterpret_cast<QFunctionPointer>(&fun28),
        reinterpret_cast<QFunctionPointer>(&fun29),
        reinterpret_cast<QFunctionPointer>(&fun30),
        reinterpret_cast<QFunctionPointer>(&fun31),
        reinterpret_cast<QFunctionPointer>(&fun32),
        reinterpret_cast<QFunctionPointer>(&fun33),
        reinterpret_cast<QFunctionPointer>(&fun34),
        reinterpret_cast<QFunctionPointer>(&fun35),
        reinterpret_cast<QFunctionPointer>(&fun36),
        reinterpret_cast<QFunctionPointer>(&fun37),
        reinterpret_cast<QFunctionPointer>(&fun38),
        reinterpret_cast<QFunctionPointer>(&fun39),
        reinterpret_cast<QFunctionPointer>(&fun40),
        reinterpret_cast<QFunctionPointer>(&fun41),
        reinterpret_cast<QFunctionPointer>(&fun42),
        reinterpret_cast<QFunctionPointer>(&fun43),
        reinterpret_cast<QFunctionPointer>(&fun44),
        reinterpret_cast<QFunctionPointer>(&fun45),
        reinterpret_cast<QFunctionPointer>(&fun46),
        reinterpret_cast<QFunctionPointer>(&fun47),
        reinterpret_cast<QFunctionPointer>(&fun48),
        reinterpret_cast<QFunctionPointer>(&fun49),
        reinterpret_cast<QFunctionPointer>(&fun50),
        reinterpret_cast<QFunctionPointer>(&fun51),
        reinterpret_cast<QFunctionPointer>(&fun52),
        reinterpret_cast<QFunctionPointer>(&fun53),
        reinterpret_cast<QFunctionPointer>(&fun54),
        reinterpret_cast<QFunctionPointer>(&fun55),
        reinterpret_cast<QFunctionPointer>(&fun56),
        reinterpret_cast<QFunctionPointer>(&fun57),
        reinterpret_cast<QFunctionPointer>(&fun58),
        reinterpret_cast<QFunctionPointer>(&fun59),
        reinterpret_cast<QFunctionPointer>(&fun60),
        reinterpret_cast<QFunctionPointer>(&fun61),
        reinterpret_cast<QFunctionPointer>(&fun62),
        reinterpret_cast<QFunctionPointer>(&fun63),
        reinterpret_cast<QFunctionPointer>(&fun64),
        reinterpret_cast<QFunctionPointer>(&fun65),
        reinterpret_cast<QFunctionPointer>(&fun66),
        reinterpret_cast<QFunctionPointer>(&fun67),
        reinterpret_cast<QFunctionPointer>(&fun68),
        reinterpret_cast<QFunctionPointer>(&fun69),
        reinterpret_cast<QFunctionPointer>(&fun70),
        reinterpret_cast<QFunctionPointer>(&fun71),
        reinterpret_cast<QFunctionPointer>(&fun72),
        reinterpret_cast<QFunctionPointer>(&fun73),
        reinterpret_cast<QFunctionPointer>(&fun74),
        reinterpret_cast<QFunctionPointer>(&fun75),
        reinterpret_cast<QFunctionPointer>(&fun76),
        reinterpret_cast<QFunctionPointer>(&fun77),
        reinterpret_cast<QFunctionPointer>(&fun78),
        reinterpret_cast<QFunctionPointer>(&fun79)
    };
    // number of entries, not bytes
    if(id>=0 && id<int(sizeof(functionPointers)/sizeof(functionPointers[0]))){
        return functionPointers[id];
    }
    return nullptr;
}
