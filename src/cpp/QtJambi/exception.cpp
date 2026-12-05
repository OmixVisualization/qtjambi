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

#include "pch_p.h"

class JavaExceptionPrivate : public QSharedData{
public:
    JavaExceptionPrivate() = default;
    JavaExceptionPrivate(const JavaExceptionPrivate& copy) = delete;
    JavaExceptionPrivate(JavaExceptionPrivate&& copy) = delete;
    JavaExceptionPrivate(JNIEnv *env, jthrowable obj)
        : QSharedData(), m_throwable(env, obj), m_what(){}
    static void clearException(JNIEnv *env, JavaException& exn){
        exn.p->m_throwable.clear(env);
        exn.p->m_what.clear();
        exn.p = nullptr;
    }
private:
    JObjectWrapper m_throwable;
    QByteArray m_what;
    friend JavaException;
};

JavaException::JavaException() Q_DECL_NOEXCEPT
    : QException(), p(){}

JavaException::JavaException(JNIEnv *env, jthrowable obj)
    : QException(), p(env->IsSameObject(obj, nullptr) ? nullptr : new JavaExceptionPrivate(env, obj)){
    update(env);
#if defined(Q_OS_ANDROID)
    static bool preprint = qgetenv("QTJAMBI_PREPRINT_EXCEPTIONS")=="true";
    if(preprint){
        fprintf(stderr, "JavaException about to throw: %s", what());
        env->Throw(obj);
        env->ExceptionDescribe();
        env->ExceptionClear();
    }
#endif
}

void JavaException::update(JNIEnv *env)
{
    try{
        if(env){
            if(jthrowable t = throwable(env)){
                jstring msg = Java::Runtime::Throwable::tryGetMessage(env, t);
                if(env->ExceptionCheck()){
                    env->ExceptionDescribe();
                    env->ExceptionClear();
                }
                int length = msg ? env->GetStringUTFLength(msg) : 0;
                if(env->ExceptionCheck()){
                    env->ExceptionDescribe();
                    env->ExceptionClear();
                }
                if(length<=0){
                    msg = Java::Runtime::Class::tryGetName(env, env->GetObjectClass(t));
                    if(env->ExceptionCheck()){
                        env->ExceptionDescribe();
                        env->ExceptionClear();
                    }
                    length = msg ? env->GetStringUTFLength(msg) : 0;
                    if(env->ExceptionCheck()){
                        env->ExceptionDescribe();
                        env->ExceptionClear();
                    }
                }
                if(length>0){
                    p->m_what.fill(0, length+1);
                    env->GetStringUTFRegion(msg, 0, length, p->m_what.data());
                    if(env->ExceptionCheck()){
                        env->ExceptionDescribe();
                        env->ExceptionClear();
                    }
                }else{
                    p->m_what.clear();
                }
                //report(env);
            }else if(p){
                p = nullptr;
            }
        }
    }catch(...){}
}

JavaException::JavaException(const JavaException& copy) Q_DECL_NOEXCEPT
    : QException(copy), p(copy.p) {}

JavaException::JavaException(JavaException&& copy) Q_DECL_NOEXCEPT
    : QException(std::move(copy)), p(std::move(copy.p)) {}

JavaException::~JavaException() Q_DECL_NOEXCEPT {}

char const* JavaException::what() const Q_DECL_NOEXCEPT
{
    return !p || p->m_what.isEmpty() ? "Unknown exception" : p->m_what.data();
}

void JavaException::raiseInJava(JNIEnv* env) const {
    if(p){
        if(jthrowable tw = p->m_throwable.typedObject<jthrowable>(env)){
            jint r = env->Throw(tw);
            Q_ASSERT(r==0);
        }
    }
}

JavaException* JavaException::clone() const{
    return new JavaException(*this);
}

void JavaException::addSuppressed(JNIEnv* env, const JavaException& exn) const{
    if(exn){
        try{
            if(!*this){
                JavaException& _this = *const_cast<JavaException*>(this);
                _this = exn;
            }else{
                Java::Runtime::Throwable::addSuppressed(env, throwable(env), exn.throwable(env));
            }
        }catch(const JavaException& _exn){ exn.report(env); _exn.report(env); }catch(...){}
    }
}

void JavaException::report(JNIEnv* env) const{
    if(*this){
        JniLocalFrame __jniLocalFrame(env, 200);
        try{
            Java::QtJambi::ExceptionUtility::reportException(env, nullptr, throwable(env));
        }catch(const JavaException& exn){
            printf("QtJambi: exception pending at ExceptionUtility.reportException(...): %s\n", exn.what());
            printf("QtJambi: exception pending in native code: %s\n", what());
        }catch(...){
            printf("QtJambi: exception pending in native code: %s\n", what());
        }
    }
}

JavaException& JavaException::operator =(const JavaException& other) Q_DECL_NOEXCEPT {
    QException::operator=(static_cast<const QException&>(other));
    p = other.p;
    return *this;
}

JavaException& JavaException::operator =(JavaException&& other) Q_DECL_NOEXCEPT {
    QException::operator=(std::move(static_cast<QException&&>(other)));
    p = std::move(other.p);
    return *this;
}

JavaException::operator bool() const Q_DECL_NOEXCEPT {
    return p && p->m_throwable;
}

bool JavaException::operator !() const Q_DECL_NOEXCEPT {
    return !(p && p->m_throwable);
}

jthrowable JavaException::throwable(JNIEnv* env) const{
    return p ? p->m_throwable.typedObject<jthrowable>(env) : nullptr;
}

bool JavaException::isInstanceOf(JNIEnv* env, jclass exceptionType) const{
    return p && p->m_throwable && p->m_throwable.isInstanceOf(env, exceptionType);
}

void JavaException::raise() const{
    if(*this){
#if defined(Q_OS_ANDROID)
        if(JniEnvironment env{200}){
            throw JavaException(env, throwable(env));
        }
#endif
        JavaException e = *this;
        throw e;
    }
}

#ifdef QTJAMBI_STACKTRACE
#define QTJAMBI_STACKTRACEINFO_DECL_RAISE(env) env, methodName, fileName, lineNumber
#define QTJAMBI_STACKTRACEINFO_DECL_USE(env, t) env, t, methodName, fileName, lineNumber
#else
#define QTJAMBI_STACKTRACEINFO_DECL_RAISE(env)
#define QTJAMBI_STACKTRACEINFO_DECL_USE(env, t) env, t
#endif

#ifdef QTJAMBI_STACKTRACE
void JavaException::raise(JNIEnv* env, const char *methodName, const char *fileName, int lineNumber) const {
    if(*this){
        jthrowable t = throwable(env);
        jstring jmethodName = methodName ? env->NewStringUTF(methodName) : nullptr;
        jstring jfileName = fileName ? env->NewStringUTF(fileName) : nullptr;
        try{
            Java::QtJambi::ExceptionUtility::extendStackTrace(env, t, jmethodName, jfileName, lineNumber);
        }catch(const JavaException& exn){ exn.report(env); }
        throw JavaException(env, t);
    }
}
#endif

#ifdef QTJAMBI_STACKTRACE
void JavaException::check(JNIEnv* env){
    if(Q_UNLIKELY(env->ExceptionCheck())){
        jthrowable t = env->ExceptionOccurred();
        env->ExceptionClear();
        if(t){
            throw JavaException(env, t);
        }
    }
}
#endif

void JavaException::check(JNIEnv* env QTJAMBI_STACKTRACEINFO_DECL ){
    if(Q_UNLIKELY(env->ExceptionCheck())){
        jthrowable t = env->ExceptionOccurred();
        env->ExceptionClear();
        if(t){
            JavaException jexn(env, t);
            jexn.raise(QTJAMBI_STACKTRACEINFO_DECL_RAISE(env));
        }
    }
}

void JavaException::raiseNullPointerException(JNIEnv* env, QAnyStringView message QTJAMBI_STACKTRACEINFO_DECL ){
    JavaException::raise<Java::Runtime::NullPointerException>(QTJAMBI_STACKTRACEINFO_DECL_USE(env, message));
}

void JavaException::raiseIllegalArgumentException(JNIEnv* env, QAnyStringView message QTJAMBI_STACKTRACEINFO_DECL ){
    JavaException::raise<Java::Runtime::IllegalArgumentException>(QTJAMBI_STACKTRACEINFO_DECL_USE(env, message));
}

void JavaException::raiseQNoImplementationException(JNIEnv* env, QAnyStringView message QTJAMBI_STACKTRACEINFO_DECL ){
    JavaException::raise<Java::QtJambi::QNoImplementationException>(QTJAMBI_STACKTRACEINFO_DECL_USE(env, message));
}

void JavaException::raiseError(JNIEnv* env, QAnyStringView message QTJAMBI_STACKTRACEINFO_DECL ){
    JavaException::raise<Java::Runtime::Error>(QTJAMBI_STACKTRACEINFO_DECL_USE(env, message));
}

void JavaException::raiseRuntimeException(JNIEnv* env, QAnyStringView message QTJAMBI_STACKTRACEINFO_DECL ){
    JavaException::raise<Java::Runtime::RuntimeException>(QTJAMBI_STACKTRACEINFO_DECL_USE(env, message));
}

void JavaException::raiseUnsupportedOperationException(JNIEnv* env, QAnyStringView message QTJAMBI_STACKTRACEINFO_DECL ){
    JavaException::raise<Java::Runtime::UnsupportedOperationException>(QTJAMBI_STACKTRACEINFO_DECL_USE(env, message));
}

void JavaException::raiseNoSuchElementException(JNIEnv* env, QAnyStringView message QTJAMBI_STACKTRACEINFO_DECL ){
    JavaException::raise<Java::Runtime::NoSuchElementException>(QTJAMBI_STACKTRACEINFO_DECL_USE(env, message));
}

void JavaException::raiseIndexOutOfBoundsException(JNIEnv* env, QAnyStringView message QTJAMBI_STACKTRACEINFO_DECL ){
    JavaException::raise<Java::Runtime::IndexOutOfBoundsException>(QTJAMBI_STACKTRACEINFO_DECL_USE(env, message));
}

void JavaException::raiseQThreadAffinityException(JNIEnv* env, QAnyStringView message QTJAMBI_STACKTRACEINFO_DECL , jobject t1, QThread* t2, QThread* t3){
    jstring jmessage = qtjambi_cast<jstring>(env, message);
    JavaException::check(env);
    jthrowable t = Java::QtJambi::QThreadAffinityException::newInstance(env,jmessage, t1,
                                                          qtjambi_cast<jobject>(env, t2),
                                                          qtjambi_cast<jobject>(env, t3)
                                        );
    JavaException jexn(env, t);
    jexn.raise(QTJAMBI_STACKTRACEINFO_DECL_RAISE(env));
    throw jexn;
}

JNIEnv *currentJNIEnvironment(bool& requiresDetach, JniEnvironmentFlags flags = JniEnvironmentFlag::Default);

struct ExceptionContainer{
    std::thread::id thread_id;
    JavaException exn;
    const char* methodName;
    ExceptionContainer() : thread_id(std::this_thread::get_id()), exn(), methodName(nullptr) {}
    ~ExceptionContainer(){
        if(exn){
            bool requiresDetach = false;
            JNIEnv *env = currentJNIEnvironment(requiresDetach, JniEnvironmentFlags(JniEnvironmentFlag::NoInitializeJavaThread));
            if(Q_LIKELY(env)){
                JniLocalFrame frame(env, 200);
                try{
                    jstring msg = methodName ? env->NewStringUTF(methodName) : nullptr;
                    Java::QtJambi::ExceptionUtility::reportException(env, msg, exn.throwable(env));
                }catch(const JavaException& _exn){
                    if(methodName){
                        printf("An exception occured in %s: %s\n", methodName, exn.what());
                    }else{
                        printf("An exception occured: %s\n", exn.what());
                    }
                    printf("An exception occured in ExceptionUtility.reportException(...): %s\n", _exn.what());
                }
                JavaExceptionPrivate::clearException(env, exn);
            }else if(methodName){
                std::ostringstream oss;
                oss << thread_id;
                std::string thread_id_str = oss.str();
                qCWarning(DebugAPI::internalCategory, "An exception occured in thread %s in %s: %s", thread_id_str.c_str(), methodName, exn.what());
            }else{
                std::ostringstream oss;
                oss << thread_id;
                std::string thread_id_str = oss.str();
                qCWarning(DebugAPI::internalCategory, "An exception occured in thread %s: %s", thread_id_str.c_str(), exn.what());
            }
            if(requiresDetach)
                EventDispatcherCheck::detach(env);
        }
    }
    // QThreadStorage is needed because thread_local is deleted after JNI's thread detach and thus cannot treat java exceptions
    static QThreadStorage<ExceptionContainer> exception;
};
QThreadStorage<ExceptionContainer> ExceptionContainer::exception;

struct ExceptionHandler{
    enum State : quint8{
        None = 0x0,
        Blocking = 0x1,
        Reraise = 0x2,
        Keep = 0x4,
        Done = 0x8
    };
    ExceptionHandler() : env(nullptr), blocking(false), reraise(false), hasException(false) {
    }
    JNIEnv *env;
    uint blocking : 1;
    uint reraise : 1;
    uint keep : 1;
    uint hasException : 1;
    static thread_local ExceptionHandler instance;
};

thread_local ExceptionHandler ExceptionHandler::instance;

QtJambiExceptionHandler::QtJambiExceptionHandler()
    : data(0)
{
    ExceptionHandler& exceptionHandler = ExceptionHandler::instance;
    if(exceptionHandler.blocking){
        data |= ExceptionHandler::Blocking;
    }
    if(exceptionHandler.reraise){
        data |= ExceptionHandler::Reraise;
    }
    if(exceptionHandler.keep){
        data |= ExceptionHandler::Keep;
    }
    exceptionHandler.blocking = false;
}

QtJambiExceptionHandler::~QtJambiExceptionHandler(){
    ExceptionHandler& exceptionHandler = ExceptionHandler::instance;
    exceptionHandler.blocking = (data & ExceptionHandler::Blocking);
}

void QtJambiExceptionHandler::handle(JNIEnv *env, const JavaException& exn, const char* methodName){
    if(data){
        bool requiresDetach = false;
        ExceptionHandler& exceptionHandler = ExceptionHandler::instance;
        exceptionHandler.hasException = true;
        ExceptionContainer& exceptionContainer = ExceptionContainer::exception.localData();
        if(exceptionContainer.exn){
            if(!env){
                env = currentJNIEnvironment(requiresDetach);
                if(!env){
                    if(methodName){
                        qCWarning(DebugAPI::internalCategory, "An exception occured in %s: %s", methodName, exn.what());
                    }else{
                        qCWarning(DebugAPI::internalCategory, "An exception occured: %s", exn.what());
                    }
                    return;
                }else{
                    JniLocalFrame __jniLocalFrame(env, 200);
                    exceptionContainer.exn.addSuppressed(env, exn);
                }
            }else{
                exceptionContainer.exn.addSuppressed(env, exn);
            }
        }else{
            exceptionContainer.exn = exn;
            exceptionContainer.methodName = methodName;
        }
        if(requiresDetach)
            EventDispatcherCheck::detach(env);
    }else if(exn){
        throw JavaException(exn);//JavaException(env, exn.object());
    }
}

QtJambiExceptionInhibitor::QtJambiExceptionInhibitor()
    : data(0)
{
    ExceptionHandler& exceptionHandler = ExceptionHandler::instance;
    if(exceptionHandler.blocking){
        data |= ExceptionHandler::Blocking;
    }
    if(exceptionHandler.reraise){
        data |= ExceptionHandler::Reraise;
    }
    if(exceptionHandler.keep){
        data |= ExceptionHandler::Keep;
    }
    exceptionHandler.blocking = false;
}

QtJambiExceptionInhibitor::~QtJambiExceptionInhibitor(){
    ExceptionHandler& exceptionHandler = ExceptionHandler::instance;
    exceptionHandler.blocking = (data & ExceptionHandler::Blocking);
}

void QtJambiExceptionInhibitor::handle(JNIEnv *env, const JavaException& exn, const char* methodName){
    bool requiresDetach = false;
    if(!(data & ExceptionHandler::Blocking) || (data & ExceptionHandler::Reraise)){
        ExceptionHandler& exceptionHandler = ExceptionHandler::instance;
        exceptionHandler.hasException = true;
        ExceptionContainer& exceptionContainer = ExceptionContainer::exception.localData();
        if(exceptionContainer.exn){
            if(!env){
                env = currentJNIEnvironment(requiresDetach);
                if(!env){
                    if(methodName){
                        qCWarning(DebugAPI::internalCategory, "An exception occured in %s: %s", methodName, exn.what());
                    }else{
                        qCWarning(DebugAPI::internalCategory, "An exception occured: %s", exn.what());
                    }
                    return;
                }else{
                    JniLocalFrame __jniLocalFrame(env, 200);
                    exceptionContainer.exn.addSuppressed(env, exn);
                }
            }else{
                exceptionContainer.exn.addSuppressed(env, exn);
            }
        }else{
            exceptionContainer.exn = exn;
            exceptionContainer.methodName = methodName;
        }
    }else{
        if(!env){
            env = currentJNIEnvironment(requiresDetach);
            if(!env){
                if(methodName){
                    qCWarning(DebugAPI::internalCategory, "An exception occured in %s: %s", methodName, exn.what());
                }else{
                    qCWarning(DebugAPI::internalCategory, "An exception occured: %s", exn.what());
                }
                return;
            }
        }
        JniLocalFrame __jniLocalFrame(env, 200);
        try{
            jstring msg = methodName ? env->NewStringUTF(methodName) : nullptr;
            Java::QtJambi::ExceptionUtility::reportException(env, msg, exn.throwable(env));
        }catch(const JavaException& _exn){
            if(methodName){
                printf("An exception occured in %s: %s\n", methodName, exn.what());
            }else{
                printf("An exception occured: %s\n", exn.what());
            }
            printf("An exception occured in ExceptionUtility.reportException(...): %s\n", _exn.what());
        }
    }
    if(requiresDetach)
        EventDispatcherCheck::detach(env);
}

void exceptionRelease(JNIEnv *env){
    bool requiresDetach = false;
    ExceptionHandler& exceptionHandler = ExceptionHandler::instance;
    if(exceptionHandler.hasException && !exceptionHandler.keep){
        ExceptionContainer& exceptionContainer = ExceptionContainer::exception.localData();
        JavaException exn = exceptionContainer.exn;
        exceptionHandler.hasException = false;
        exceptionContainer.exn = JavaException();
        if(exceptionHandler.reraise/*(data & ExceptionHandler::Reraise)*/){
            exceptionContainer.methodName = nullptr;
            if(exn)
                throw exn;
        }else{
            const char* methodName = exceptionContainer.methodName;
            exceptionContainer.methodName = nullptr;
            if(!env){
                env = currentJNIEnvironment(requiresDetach);
                if(!env){
                    if(methodName){
                        qCWarning(DebugAPI::internalCategory, "An exception occured in %s: %s", methodName, exn.what());
                    }else{
                        qCWarning(DebugAPI::internalCategory, "An exception occured: %s", exn.what());
                    }
                    return;
                }
            }
            JniLocalFrame __jniLocalFrame(env, 200);
            try{
                jstring msg = methodName ? env->NewStringUTF(methodName) : nullptr;
                Java::QtJambi::ExceptionUtility::reportException(env, msg, exn.throwable(env));
            }catch(const JavaException& _exn){
                if(methodName){
                    printf("An exception occured in %s: %s\n", methodName, exn.what());
                }else{
                    printf("An exception occured: %s\n", exn.what());
                }
                printf("An exception occured in ExceptionUtility.reportException(...): %s\n", _exn.what());
            }
        }
    }
    if(requiresDetach)
        EventDispatcherCheck::detach(env);
}

QtJambiExceptionBlocker::QtJambiExceptionBlocker()
    : data(0)
{
    ExceptionHandler& exceptionHandler = ExceptionHandler::instance;
    if(exceptionHandler.blocking){
        data |= ExceptionHandler::Blocking;
    }
    //if(exceptionHandler.reraise){
    //    data |= ExceptionHandler::Reraise;
    //}
    //exceptionHandler.reraise = false;
    exceptionHandler.blocking = true;
}

QtJambiExceptionBlocker::~QtJambiExceptionBlocker(){
    ExceptionHandler& exceptionHandler = ExceptionHandler::instance;
    exceptionHandler.blocking = (data & ExceptionHandler::Blocking);
    exceptionHandler.reraise = (data & ExceptionHandler::Reraise);
    exceptionHandler.keep = (data & ExceptionHandler::Keep);
}

void QtJambiExceptionBlocker::release(JNIEnv *env){
    exceptionRelease(env);
}

QtJambiExceptionNonRaisingBlocker::QtJambiExceptionNonRaisingBlocker()
    : data(0)
{
    ExceptionHandler& exceptionHandler = ExceptionHandler::instance;
    if(exceptionHandler.blocking){
        data |= ExceptionHandler::Blocking;
    }
    if(exceptionHandler.reraise){
        data |= ExceptionHandler::Reraise;
        data |= ExceptionHandler::Keep;
        exceptionHandler.reraise = false;
        exceptionHandler.keep = true;
    }
    exceptionHandler.blocking = true;
}

QtJambiExceptionNonRaisingBlocker::~QtJambiExceptionNonRaisingBlocker(){
    ExceptionHandler& exceptionHandler = ExceptionHandler::instance;
    exceptionHandler.blocking = (data & ExceptionHandler::Blocking);
    exceptionHandler.reraise = (data & ExceptionHandler::Reraise);
    exceptionHandler.keep = false;
}

void QtJambiExceptionNonRaisingBlocker::release(JNIEnv *env){
    exceptionRelease(env);
}

QtJambiExceptionRaiser::QtJambiExceptionRaiser()
    : data(0) {
    ExceptionHandler& exceptionHandler = ExceptionHandler::instance;
    data = exceptionHandler.reraise;
    exceptionHandler.reraise = true;
}

QtJambiExceptionRaiser::~QtJambiExceptionRaiser(){
    ExceptionHandler::instance.reraise = data;
}

void QtJambiExceptionRaiser::raise(JNIEnv *){
    ExceptionHandler& exceptionHandler = ExceptionHandler::instance;
    if(exceptionHandler.hasException){
        ExceptionContainer& exceptionContainer = ExceptionContainer::exception.localData();
        JavaException exn = exceptionContainer.exn;
        exceptionHandler.hasException = false;
        exceptionContainer.exn = JavaException();
        if(exn)
            throw exn;
    }
}

QtJambiExceptionUnraiser::QtJambiExceptionUnraiser()
    : data(0) {
    ExceptionHandler& exceptionHandler = ExceptionHandler::instance;
    data = exceptionHandler.reraise;
    exceptionHandler.reraise = false;
    exceptionHandler.keep = (data & ExceptionHandler::Keep);
}

QtJambiExceptionUnraiser::~QtJambiExceptionUnraiser(){
    ExceptionHandler& exceptionHandler = ExceptionHandler::instance;
    exceptionHandler.reraise = (data & ExceptionHandler::Reraise);
    exceptionHandler.keep = false;
}

bool useFastEnvForOverrides(JNIEnv *env = nullptr){
    static ResettableBoolFlag b(env, "io.qt.experimental.fast-jni-for-overrides");
    return b;
}

JNIEnv* threadLocalEnvironment(bool& requiresDetach, ExceptionHandler& exceptionHandler){
    if(useFastEnvForOverrides()){
        if(!exceptionHandler.env)
            exceptionHandler.env = currentJNIEnvironment(requiresDetach);
        return exceptionHandler.env;
    }else{
        return currentJNIEnvironment(requiresDetach);
    }
}

JniEnvironmentExceptionHandler::JniEnvironmentExceptionHandler(int capacity)
    : JniEnvironment(int(JniEnvironmentFlag::NoGetEnv),0),
    data(0)
{
    ExceptionHandler& exceptionHandler = ExceptionHandler::instance;
    if(exceptionHandler.blocking){
        data |= ExceptionHandler::Blocking;
    }
    if(exceptionHandler.reraise){
        data |= ExceptionHandler::Reraise;
    }
    if(exceptionHandler.keep){
        data |= ExceptionHandler::Keep;
    }
    exceptionHandler.blocking = false;
    bool requiresDetach = false;
    JNIEnv* env = threadLocalEnvironment(requiresDetach, exceptionHandler);
    initialize(env, requiresDetach, capacity);
}

JniEnvironmentExceptionHandler::~JniEnvironmentExceptionHandler(){
    if(!(data & ExceptionHandler::Done)){
        data |= ExceptionHandler::Done;
        ExceptionHandler& exceptionHandler = ExceptionHandler::instance;
        exceptionHandler.blocking = (data & ExceptionHandler::Blocking);
    }
}

bool noExceptionForwarding(JNIEnv *env){
    static ResettableBoolFlag flag(env, "io.qt.no-exception-forwarding-from-virtual-calls");
    return flag;
}

void JniEnvironmentExceptionHandler::handleException(const JavaException& exn, const char* methodName){
    // Store the exception while blocking and also while an outer QtJambiExceptionRaiser expects it (Reraise/Keep).
    // Only the Done bit must be ignored here.
    if(data & (ExceptionHandler::Blocking | ExceptionHandler::Reraise | ExceptionHandler::Keep)){
        ExceptionHandler& exceptionHandler = ExceptionHandler::instance;
        exceptionHandler.hasException = true;
        ExceptionContainer& exceptionContainer = ExceptionContainer::exception.localData();
        if(exceptionContainer.exn){
            exceptionContainer.exn.addSuppressed(m_env, exn);
        }else{
            exceptionContainer.exn = exn;
            exceptionContainer.methodName = methodName;
        }
    }else if(exn){
        if(noExceptionForwarding(environment())){
            QtJambiExceptionBlocker __blocker;
            {
                QtJambiExceptionHandler __handler;
                __handler.handle(environment(), exn, methodName);
            }
            __blocker.release(environment());
            return;
        }
        throw JavaException(exn);
    }
}

void JniEnvironmentExceptionHandler::handleException(const JavaException& exn, const QObject* object, const char* methodName){
    // see above: Reraise/Keep also store the exception for the outer QtJambiExceptionRaiser
    if(data & (ExceptionHandler::Blocking | ExceptionHandler::Reraise | ExceptionHandler::Keep)){
        ExceptionHandler& exceptionHandler = ExceptionHandler::instance;
        exceptionHandler.hasException = true;
        ExceptionContainer& exceptionContainer = ExceptionContainer::exception.localData();
        if(exceptionContainer.exn){
            exceptionContainer.exn.addSuppressed(m_env, exn);
        }else{
            exceptionContainer.exn = exn;
            exceptionContainer.methodName = methodName;
        }
    }else if(exn){
        bool blockException = false;
        if(object && this->data==0){
            const QObjectPrivate* p = QObjectPrivate::get(object);
            blockException = !p->isDeletingChildren && p->declarativeData;
        }
        if(blockException || noExceptionForwarding(environment())){
            QtJambiExceptionBlocker __blocker;
            {
                QtJambiExceptionHandler __handler;
                __handler.handle(environment(), exn, nullptr);
            }
            __blocker.release(environment());
            return;
        }
        throw JavaException(exn);
    }
}

// void JniEnvironmentExceptionHandler::handleException(const JavaException& exn, const QtJambiShellInterface*, const char* methodName){
//     handleException(exn, methodName);
// }

void JniEnvironmentExceptionHandler::handleException(const JavaException& exn, const void*, const char* methodName){
    handleException(exn, methodName);
}

JniEnvironmentExceptionInhibitor::JniEnvironmentExceptionInhibitor(int capacity)
    : JniEnvironment(int(JniEnvironmentFlag::NoGetEnv),0),
    data(0)
{
    ExceptionHandler& exceptionHandler = ExceptionHandler::instance;
    if(exceptionHandler.blocking){
        data |= ExceptionHandler::Blocking;
    }
    if(exceptionHandler.reraise){
        data |= ExceptionHandler::Reraise;
    }
    if(exceptionHandler.keep){
        data |= ExceptionHandler::Keep;
    }
    exceptionHandler.blocking = false;
    bool requiresDetach = false;
    JNIEnv* env = threadLocalEnvironment(requiresDetach, exceptionHandler);
    initialize(env, requiresDetach, capacity);
}

JniEnvironmentExceptionInhibitor::JniEnvironmentExceptionInhibitor(Protected)
    : JniEnvironment(int(JniEnvironmentFlag::NoGetEnv),0),
    data(0){
}

JniEnvironmentExceptionInhibitor::~JniEnvironmentExceptionInhibitor(){
    if(!(data & ExceptionHandler::Done)){
        data |= ExceptionHandler::Done;
        ExceptionHandler& exceptionHandler = ExceptionHandler::instance;
        exceptionHandler.blocking = (data & ExceptionHandler::Blocking);
    }
}

void JniEnvironmentExceptionInhibitor::handleException(const JavaException& exn, const char* methodName){
    if(!(data & ExceptionHandler::Blocking) || (data & ExceptionHandler::Reraise)){
        ExceptionHandler& exceptionHandler = ExceptionHandler::instance;
        exceptionHandler.hasException = true;
        ExceptionContainer& exceptionContainer = ExceptionContainer::exception.localData();
        if(exceptionContainer.exn){
            exceptionContainer.exn.addSuppressed(m_env, exn);
        }else{
            exceptionContainer.exn = exn;
            exceptionContainer.methodName = methodName;
        }
    }else{
        JniLocalFrame __jniLocalFrame(m_env, 200);
        try{
            jstring msg = methodName ? m_env->NewStringUTF(methodName) : nullptr;
            Java::QtJambi::ExceptionUtility::reportException(m_env, msg, exn.throwable(m_env));
        }catch(const JavaException& _exn){
            if(methodName){
                printf("An exception occured in %s: %s\n", methodName, exn.what());
            }else{
                printf("An exception occured: %s\n", exn.what());
            }
            printf("An exception occured in ExceptionUtility.reportException(...): %s\n", _exn.what());
        }
    }
}

void JniEnvironmentExceptionInhibitor::handleException(const JavaException& exn, const QObject*, const char* methodName){
    handleException(exn, methodName);
}

// void JniEnvironmentExceptionInhibitor::handleException(const JavaException& exn, const QtJambiShellInterface*, const char* methodName){
//     handleException(exn, methodName);
// }

void JniEnvironmentExceptionInhibitor::handleException(const JavaException& exn, const void*, const char* methodName){
    handleException(exn, methodName);
}

void releaseExceptionImpl(JNIEnv *env){
    ExceptionHandler& exceptionHandler = ExceptionHandler::instance;
    if(exceptionHandler.hasException && !exceptionHandler.keep){
        ExceptionContainer& exceptionContainer = ExceptionContainer::exception.localData();
        JavaException exn = exceptionContainer.exn;
        exceptionHandler.hasException = false;
        exceptionContainer.exn = JavaException();
        if(exceptionHandler.reraise/*(data & ExceptionHandler::Reraise)*/){
            exceptionContainer.methodName = nullptr;
            if(exn)
                throw exn;
        }else{
            const char* methodName = exceptionContainer.methodName;
            exceptionContainer.methodName = nullptr;
            JniLocalFrame __jniLocalFrame(env, 200);
            try{
                jstring msg = methodName ? env->NewStringUTF(methodName) : nullptr;
                Java::QtJambi::ExceptionUtility::reportException(env, msg, exn.throwable(env));
            }catch(const JavaException& _exn){
                if(methodName){
                    printf("An exception occured in %s: %s\n", methodName, exn.what());
                }else{
                    printf("An exception occured: %s\n", exn.what());
                }
                printf("An exception occured in ExceptionUtility.reportException(...): %s\n", _exn.what());
            }
        }
    }
}

void JniEnvironmentExceptionHandlerAndBlocker::releaseException(){
    releaseExceptionImpl(environment());
}

JniEnvironmentExceptionHandlerAndBlocker::~JniEnvironmentExceptionHandlerAndBlocker(){
    if(!(data & ExceptionHandler::Done)){
        data |= ExceptionHandler::Done;
        ExceptionHandler& exceptionHandler = ExceptionHandler::instance;
        exceptionHandler.blocking = (data & ExceptionHandler::Blocking);
        exceptionHandler.reraise = (data & ExceptionHandler::Reraise);
        exceptionHandler.keep = (data & ExceptionHandler::Keep);
    }
}

void JniEnvironmentExceptionInhibitorAndBlocker::releaseException(){
    releaseExceptionImpl(environment());
}

JniEnvironmentExceptionInhibitorAndBlocker::~JniEnvironmentExceptionInhibitorAndBlocker(){
    if(!(data & ExceptionHandler::Done)){
        data |= ExceptionHandler::Done;
        ExceptionHandler& exceptionHandler = ExceptionHandler::instance;
        exceptionHandler.blocking = (data & ExceptionHandler::Blocking);
        exceptionHandler.reraise = (data & ExceptionHandler::Reraise);
        exceptionHandler.keep = (data & ExceptionHandler::Keep);
    }
}

JniEnvironmentExceptionNonRaisingBlocker::JniEnvironmentExceptionNonRaisingBlocker(int capacity)
    : JniEnvironmentExceptionInhibitorAndBlocker({})
{
    ExceptionHandler& exceptionHandler = ExceptionHandler::instance;
    if(exceptionHandler.blocking){
        data |= ExceptionHandler::Blocking;
    }
    if(exceptionHandler.reraise){
        data |= ExceptionHandler::Reraise;
        data |= ExceptionHandler::Keep;
        exceptionHandler.keep = true;
        exceptionHandler.reraise = false;
    }
    exceptionHandler.blocking = false;
    bool requiresDetach = false;
    JNIEnv* env = threadLocalEnvironment(requiresDetach, exceptionHandler);
    initialize(env, requiresDetach, capacity);
}

JniEnvironmentExceptionNonRaisingBlocker::~JniEnvironmentExceptionNonRaisingBlocker(){
    if(!(data & ExceptionHandler::Done)){
        data |= ExceptionHandler::Done;
        ExceptionHandler& exceptionHandler = ExceptionHandler::instance;
        exceptionHandler.blocking = (data & ExceptionHandler::Blocking);
        exceptionHandler.reraise = (data & ExceptionHandler::Reraise);
        exceptionHandler.keep = false;
    }
}

#if defined(QTJAMBI_CENTRAL_TRY_CATCH)
namespace TryCatchWrapperAPI{
void TypedCatcher::operator()(const JavaException& exn){m_caller(m_functor, exn);}
void TypedTrial::operator()(){m_caller(m_functor);}

void tryCatchAny(TypedTrial&& fct, TypedTrial&& anyHandler){
    try{
        fct();
    }catch(...){
        anyHandler();
    }
}

void tryCatch(TypedTrial&& fct, TypedCatcher&& handler){
    try{
        fct();
    }catch(const JavaException& exn){
        handler(exn);
    }
}
}
#endif

void QtJambiPrivate::javaExceptionCheck(JNIEnv* env){
    JavaException::check(env);
}

void QtJambiPrivate::javaInstanceCheck(JNIEnv* env, jobject object, jclass class_ref, bool isMemberFunction, const char* name){
    JavaException::check(env);
    if(env->IsSameObject(object, nullptr)){
        if(isMemberFunction)
            JavaException::raiseNullPointerException(env, QLatin1String("Cannot invoke member function %1.%2(...) on null.").arg(QtJambiAPI::getClassNamePrintable(env, class_ref), name) QTJAMBI_STACKTRACEINFO );
        else
            JavaException::raiseNullPointerException(env, QLatin1String("Cannot access member field %1.%2 on null.").arg(QtJambiAPI::getClassNamePrintable(env, class_ref), name) QTJAMBI_STACKTRACEINFO );
    }
    if(class_ref && !env->IsInstanceOf(object, class_ref)){
        if(isMemberFunction)
            JavaException::raiseIllegalArgumentException(env, QLatin1String("Cannot invoke member function %1.%2(...) on object of type %3.").arg(QtJambiAPI::getClassNamePrintable(env, class_ref), name, QtJambiAPI::getObjectClassNamePrintable(env, object)) QTJAMBI_STACKTRACEINFO );
        else
            JavaException::raiseIllegalArgumentException(env, QLatin1String("Cannot access member field %1.%2 on object of type %3.").arg(QtJambiAPI::getClassNamePrintable(env, class_ref), name, QtJambiAPI::getObjectClassNamePrintable(env, object)) QTJAMBI_STACKTRACEINFO );
    }
}
