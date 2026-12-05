/****************************************************************************
**
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** This file is part of Qt Jambi.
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

#include "pch_p.h"

static bool messageHandlerInstalled = false;

void qtjambi_messagehandler_proxy(QtMsgType type, const QMessageLogContext & context, const QString & message)
{
    QtJambiStorage* storage = getQtJambiStorage();
    {
        {
            QReadLocker locker(storage->lock());
            if(!storage->supportedMessageTypes().contains(type))
                return;
        }
        if(JniEnvironment env{500}){
            // Same exception handling as the generated QtMessageHandler shell: a pending exception
            // and an exception thrown by the handler are raised in Java when control returns there
            // (e.g. qInstallExceptionMessageHandler expects the exception at the logging call).
            JavaException throwable;
            if(env->ExceptionCheck()){
                jthrowable t = env->ExceptionOccurred();
                env->ExceptionClear();
                throwable = JavaException(env, t);
            }
            QTJAMBI_TRY{
                jobject msg = qtjambi_cast<jstring>(env, message);
                // Java resolves the message type and creates the QMessageLogContext wrapper itself,
                // and disposes it when the handler returned (the context only lives during this call).
                Java::QtCore::QLogging::acceptInstalled(env, jint(type), jlong(&context), msg);
            }QTJAMBI_CATCH(const JavaException& exn){
                throwable.addSuppressed(env, exn);
            }QTJAMBI_TRY_END
            throwable.raiseInJava(env);
            return;
        }
    }
    // no JNI environment available (e.g. during shutdown): print the message like the generated handler shell
    switch(type){
    case QtMsgType::QtCriticalMsg:
        printf("CRITICAL: %s\n", qPrintable(message));
        break;
    case QtMsgType::QtDebugMsg:
        printf("DEBUG: %s\n", qPrintable(message));
        break;
    case QtMsgType::QtInfoMsg:
        printf("INFO: %s\n", qPrintable(message));
        break;
    case QtMsgType::QtWarningMsg:
        printf("WARNING: %s\n", qPrintable(message));
        break;
    case QtMsgType::QtFatalMsg:
        printf("FATAL: %s\n", qPrintable(message));
        break;
    }
}

jobject CoreAPI::installMessageHandler(JNIEnv *env, jobject supportedMessageTypes, jobject handler){
    QSet<QtMsgType> enabledMessages;
    if(supportedMessageTypes){
        jobject iter = QtJambiAPI::iteratorOfJavaIterable(env, supportedMessageTypes);
        while(QtJambiAPI::hasJavaIteratorNext(env, iter)){
            jobject supportedMessageType = QtJambiAPI::nextOfJavaIterator(env, iter);
            enabledMessages.insert(qtjambi_cast<QtMsgType>(env, supportedMessageType));
        }
    }
    QtMessageHandler oldHandler;
    jobject result{nullptr};
    QtJambiStorage* storage = getQtJambiStorage();
    {
        if(handler && !Java::QtCore::QtMessageHandler$Impl$ConcreteWrapper::isInstanceOf(env, handler)){
            // Handler implemented in Java: always install the proxy. It passes type and context pointer
            // to QLogging.acceptInstalled, which creates and disposes the QMessageLogContext in Java.
            // Converting the handler to a function pointer would need a JNI round trip per message
            // and occupy one of the limited function pointer slots.
            {
                QWriteLocker locker(storage->lock());
                storage->supportedMessageTypes().swap(enabledMessages);
                messageHandlerInstalled = true;
            }
            oldHandler = qInstallMessageHandler(&qtjambi_messagehandler_proxy);
            if(oldHandler==&qtjambi_messagehandler_proxy){
                result = nullptr;
            }else{
                result = qtjambi_cast<jobject>(env, oldHandler, "QtMessageHandler");
            }
            return result;
        }
        // null or a Java wrapper of a native handler: install the native function directly
        QtMessageHandler messageHandler = qtjambi_cast<QtMessageHandler>(env, handler, "QtMessageHandler");
        if(enabledMessages.size()==5){
            {
                QWriteLocker locker(storage->lock());
                storage->supportedMessageTypes().clear();
                messageHandlerInstalled = messageHandler!=nullptr;
            }
            oldHandler = qInstallMessageHandler(messageHandler);
            if(oldHandler==messageHandler){
                result = handler;
            }else{
                if(oldHandler==&qtjambi_messagehandler_proxy){
                    result = nullptr;
                }else{
                    result = qtjambi_cast<jobject>(env, oldHandler, "QtMessageHandler");
                }
            }
        }else{
            {
                QWriteLocker locker(storage->lock());
                storage->supportedMessageTypes().swap(enabledMessages);
                messageHandlerInstalled = true;
            }
            oldHandler = qInstallMessageHandler(&qtjambi_messagehandler_proxy);
            if(oldHandler==&qtjambi_messagehandler_proxy){
                result = nullptr;
            }else{
                result = qtjambi_cast<jobject>(env, oldHandler, "QtMessageHandler");
            }
        }
    }
    return result;
}


void clearMessageHandlerAtShutdown(JNIEnv * env){
    if(messageHandlerInstalled)
        qInstallMessageHandler(nullptr);
    if(env){
        Java::QtCore::QLogging::shutdown(env);
    }
}
