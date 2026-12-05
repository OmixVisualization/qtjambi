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
#include "qtjambi_cast_future.h"
#include <QtCore/private/qfutureinterface_p.h>
#include <QtCore/QThread>
#include <thread>

Q_LOGGING_CATEGORY(FUTURE_CATEGORY, "io.qt.core.QtFuture", QtWarningMsg)

namespace Java{
namespace QtCore{
QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Runnable,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,()V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Runnable1,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Ljava/lang/Object;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Runnable2,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Ljava/lang/Object;Ljava/lang/Object;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Runnable3,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Runnable4,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Runnable5,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Runnable6,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Runnable7,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Runnable8,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Runnable9,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$RunnableWithPromise,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Lio/qt/core/QPromise;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$RunnableWithPromise1,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Lio/qt/core/QPromise;Ljava/lang/Object;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$RunnableWithPromise2,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Lio/qt/core/QPromise;Ljava/lang/Object;Ljava/lang/Object;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$RunnableWithPromise3,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Lio/qt/core/QPromise;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$RunnableWithPromise4,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Lio/qt/core/QPromise;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$RunnableWithPromise5,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Lio/qt/core/QPromise;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$RunnableWithPromise6,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Lio/qt/core/QPromise;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$RunnableWithPromise7,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Lio/qt/core/QPromise;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$RunnableWithPromise8,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Lio/qt/core/QPromise;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$RunnableWithPromise9,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Lio/qt/core/QPromise;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$RunnableWithVoidPromise,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Lio/qt/core/QPromise;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$RunnableWithVoidPromise1,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Lio/qt/core/QPromise;Ljava/lang/Object;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$RunnableWithVoidPromise2,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Lio/qt/core/QPromise;Ljava/lang/Object;Ljava/lang/Object;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$RunnableWithVoidPromise3,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Lio/qt/core/QPromise;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$RunnableWithVoidPromise4,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Lio/qt/core/QPromise;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$RunnableWithVoidPromise5,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Lio/qt/core/QPromise;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$RunnableWithVoidPromise6,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Lio/qt/core/QPromise;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$RunnableWithVoidPromise7,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Lio/qt/core/QPromise;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$RunnableWithVoidPromise8,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Lio/qt/core/QPromise;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$RunnableWithVoidPromise9,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(run,(Lio/qt/core/QPromise;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)V)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Callable,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(call,()Ljava/lang/Object;)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Callable1,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(call,(Ljava/lang/Object;)Ljava/lang/Object;)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Callable2,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(call,(Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Callable3,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(call,(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Callable4,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(call,(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Callable5,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(call,(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Callable6,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(call,(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Callable7,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(call,(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Callable8,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(call,(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Callable9,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(call,(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Predicate,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(test,()Z)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Predicate1,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(test,(Ljava/lang/Object;)Z)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Predicate2,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(test,(Ljava/lang/Object;Ljava/lang/Object;)Z)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Predicate3,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(test,(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)Z)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Predicate4,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(test,(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)Z)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Predicate5,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(test,(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)Z)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Predicate6,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(test,(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)Z)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Predicate7,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(test,(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)Z)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Predicate8,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(test,(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)Z)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QtFuture$Predicate9,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(test,(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)Z)
                                )
}
}

template<>
class QPromise<std::nullptr_t>{
public:
    inline static const QFutureInterfaceBasePrivate* d_ptr(const QFutureInterfaceBase& future){ return future.d; }
    inline static QFutureInterfaceBasePrivate* d_ptr(QFutureInterfaceBase& future){ return future.d; }
    inline static const QFutureInterfaceBasePrivate* d_ptr(const QFutureInterfaceBase* future){ return future ? future->d : nullptr; }
    inline static QFutureInterfaceBasePrivate* d_ptr(QFutureInterfaceBase* future){ return future ? future->d : nullptr; }
    inline static QFutureInterfaceBasePrivate* d_ptr(const QSharedPointer<QFutureInterfaceBase>& future){ return future ? future->d : nullptr; }
    // QFutureInterfaceBase::reportFinished() only switches the state.
    // QFutureInterface<T>::reportFinished() additionally runs the continuation set by then()/onCanceled()/onFailed().
    inline static void runContinuation(const QSharedPointer<QFutureInterfaceBase>& future){ if(future && future->d) future->runContinuation(); }
};

template<>
class QFuture<std::nullptr_t>{
public:
    inline static const QFutureInterfaceBase& d_ptr(const QFuture<QVariant>& future){ return future.d; }

    inline static const QFutureInterfaceBase& d_ptr(const QFuture<void>& future){ return future.d; }

    inline static QFutureInterfaceBase& d_ptr(QFuture<QVariant>& future){ return future.d; }

    inline static QFutureInterfaceBase& d_ptr(QFuture<void>& future){ return future.d; }

    inline static const QFutureInterfaceBase* d_ptr(const QFuture<QVariant>* future){ return future ? &future->d : nullptr; }

    inline static const QFutureInterfaceBase* d_ptr(const QFuture<void>* future){ return future ? &future->d : nullptr; }

    inline static QFutureInterfaceBase* d_ptr(QFuture<QVariant>* future){ return future ? &future->d : nullptr; }

    inline static QFutureInterfaceBase* d_ptr(QFuture<void>* future){ return future ? &future->d : nullptr; }
};

const QFutureInterfaceBasePrivate* d_ptr(const QFutureInterfaceBase& future){ return QPromise<std::nullptr_t>::d_ptr(future); }
QFutureInterfaceBasePrivate* d_ptr(QFutureInterfaceBase& future){ return QPromise<std::nullptr_t>::d_ptr(future); }
const QFutureInterfaceBasePrivate* d_ptr(const QFutureInterfaceBase* future){ return QPromise<std::nullptr_t>::d_ptr(future); }
QFutureInterfaceBasePrivate* d_ptr(QFutureInterfaceBase* future){ return QPromise<std::nullptr_t>::d_ptr(future); }
QFutureInterfaceBasePrivate* d_ptr(const QSharedPointer<QFutureInterfaceBase>& future){ return QPromise<std::nullptr_t>::d_ptr(future); }

struct FutureCallOut;

struct ReverseFutureCallOut final : public QFutureCallOutInterface{
    ReverseFutureCallOut(FutureCallOut* futureCallOut) : QFutureCallOutInterface(),
                                                         m_futureCallOut(futureCallOut) { }
    void postCallOutEvent(const QFutureCallOutEvent &callOutEvent) override;
    void callOutInterfaceDisconnected() override {}
    void deliverCallOutEvent(const QFutureCallOutEvent &callOutEvent);
    FutureCallOut* m_futureCallOut;
};

/**
 * Call-out events another thread could not deliver because the call-out was busy.
 * They are delivered in order by a helper thread as soon as the call-out is free.
 * Shared by the call-out and the helper thread, which may outlive the call-out.
 */
struct PendingCallOutEvents{
    struct Event{
        char direction; // 1: source to target, -1: target to source
        QFutureCallOutEvent::CallOutType callOutType;
        int index1;
        int index2;
        QString text;
    };
    QMutex mutex;
    QList<Event> events;
    QAtomicInteger<char> hasEvents;
    bool draining = false;
};

struct FutureCallOut final : public QFutureCallOutInterface{
    FutureCallOut(QSharedPointer<QFutureInterfaceBase>&& sourceFuture, QSharedPointer<QFutureInterfaceBase>&& targetFuture, QtJambiAPI::ResultTranslator resultTranslator, QtJambiAPI::ResultTranslator resultRetranslator);
    void initialize();
    void postCallOutEvent(const QFutureCallOutEvent &callOutEvent) override;
    void callOutInterfaceDisconnected() override {}
    void disconnectFromOutputInterface(bool isReverseEvent);
    void deliverCallOutEvent(const QFutureCallOutEvent &callOutEvent);
    bool tryEnter(char direction, const QFutureCallOutEvent &callOutEvent);
    void leave();
    static void drainPendingEvents(FutureCallOut* futureCallOut,
                                   ReverseFutureCallOut* reverseFutureCallOut,
                                   QSharedPointer<PendingCallOutEvents> pending,
                                   QSharedPointer<QFutureInterfaceBase> sourceFuture,
                                   QSharedPointer<QFutureInterfaceBase> targetFuture);

    QSharedPointer<QFutureInterfaceBase> m_sourceFuture;
    QSharedPointer<QFutureInterfaceBase> m_targetFuture;
    QtJambiAPI::ResultTranslator m_resultTranslator;
    QtJambiAPI::ResultTranslator m_resultRetranslator;
    // 0: free, 1: delivering an event from source to target, -1: from target to source
    QAtomicInteger<char> m_blocked;
    // thread delivering while m_blocked is set: its own echoes are dropped, events of other threads are deferred
    QAtomicPointer<void> m_blockingThread;
    QSharedPointer<PendingCallOutEvents> m_pending;
    ReverseFutureCallOut m_reverseFutureCallOut;
    bool m_topLevel;
};

FutureCallOut::FutureCallOut(QSharedPointer<QFutureInterfaceBase>&& sourceFuture, QSharedPointer<QFutureInterfaceBase>&& targetFuture, QtJambiAPI::ResultTranslator resultTranslator, QtJambiAPI::ResultTranslator resultRetranslator)
    : QFutureCallOutInterface(),
      m_sourceFuture(std::move(sourceFuture)),
      m_targetFuture(std::move(targetFuture)),
      m_resultTranslator(resultTranslator),
      m_resultRetranslator(resultRetranslator),
      m_blocked(0),
      m_blockingThread(nullptr),
      m_pending(new PendingCallOutEvents),
    m_reverseFutureCallOut(this), m_topLevel(false) {
}

void FutureCallOut::initialize()
{
    Q_ASSERT(!m_sourceFuture.isNull());
    Q_ASSERT(!m_targetFuture.isNull());
    if(QFutureInterfaceBasePrivate* source_d = d_ptr(m_sourceFuture)){
        if(QFutureInterfaceBasePrivate* target_d = d_ptr(m_targetFuture)){
            QMutexLocker locker(&source_d->m_mutex);
#if QT_VERSION < QT_VERSION_CHECK(6, 3, 0)
            target_d->manualProgress = source_d->manualProgress;
#else
            if(source_d->m_progress){
                target_d->m_progress.reset(new QFutureInterfaceBasePrivate::ProgressData);
                target_d->m_progress->minimum = source_d->m_progress->minimum;
                target_d->m_progress->maximum = source_d->m_progress->maximum;
                target_d->m_progress->text = source_d->m_progress->text;
            }
#endif
            const auto currentState = source_d->state.loadRelaxed();
            try{
                if (currentState & QFutureInterfaceBase::Started) {
                    postCallOutEvent(QFutureCallOutEvent(QFutureCallOutEvent::Started));
#if QT_VERSION < QT_VERSION_CHECK(6, 3, 0)
                    postCallOutEvent(QFutureCallOutEvent(QFutureCallOutEvent::ProgressRange,
                                                                    source_d->m_progressMinimum,
                                                                    source_d->m_progressMaximum));
                    postCallOutEvent(QFutureCallOutEvent(QFutureCallOutEvent::Progress,
                                                                    source_d->m_progressValue,
                                                                    source_d->m_progressText));
#else
                    if(source_d->m_progress){
                        postCallOutEvent(QFutureCallOutEvent(QFutureCallOutEvent::ProgressRange,
                                                                        source_d->m_progress->minimum,
                                                                        source_d->m_progress->maximum));
                        postCallOutEvent(QFutureCallOutEvent(QFutureCallOutEvent::Progress,
                                                                        source_d->m_progressValue,
                                                                        source_d->m_progress->text));
                    }else{
                        postCallOutEvent(QFutureCallOutEvent(QFutureCallOutEvent::Progress,
                                                                        source_d->m_progressValue,
                                                                        QString()));
                    }
#endif
                }

#if QT_VERSION < QT_VERSION_CHECK(6, 3, 0)
                QtPrivate::ResultIteratorBase it = source_d->m_results.begin();
                while (it != source_d->m_results.end()) {
                    const int begin = it.resultIndex();
                    const int end = begin + it.batchSize();
                        postCallOutEvent(QFutureCallOutEvent(QFutureCallOutEvent::ResultsReady,
                                                                        begin,
                                                                        end));

                    it.batchedAdvance();
                }
#else
                if(source_d->hasException){
                    target_d->data.setException(source_d->data.m_exceptionStore.exception());
                }else{
                    QtPrivate::ResultIteratorBase it = source_d->data.m_results.begin();
                    while (it != source_d->data.m_results.end()) {
                        const int begin = it.resultIndex();
                        const int end = begin + it.batchSize();
                            postCallOutEvent(QFutureCallOutEvent(QFutureCallOutEvent::ResultsReady,
                                                                            begin,
                                                                            end));

                        it.batchedAdvance();
                    }
                }
#endif

                if (currentState & QFutureInterfaceBase::Suspended)
                    postCallOutEvent(QFutureCallOutEvent(QFutureCallOutEvent::Suspended));
                else if (currentState & QFutureInterfaceBase::Suspending)
                    postCallOutEvent(QFutureCallOutEvent(QFutureCallOutEvent::Suspending));

                if (currentState & QFutureInterfaceBase::Canceled)
                    postCallOutEvent(QFutureCallOutEvent(QFutureCallOutEvent::Canceled));
            }catch(...){
                delete this;
                throw;
            }
            if (currentState & QFutureInterfaceBase::Finished){
                postCallOutEvent(QFutureCallOutEvent(QFutureCallOutEvent::Finished));
                // has been deleted!
            }else{
                m_topLevel = source_d->outputConnections.isEmpty();
                if(!m_topLevel){
                    m_topLevel = true;
                    for(int i=0; i<source_d->outputConnections.size(); ++i){
                        if(dynamic_cast<ReverseFutureCallOut*>(source_d->outputConnections[i])
                            || dynamic_cast<FutureCallOut*>(source_d->outputConnections[i])){
                            m_topLevel = false;
                            break;
                        }
                    }
                }
                source_d->outputConnections.append(this);
                {
                    QMutexLocker locker2(&target_d->m_mutex);
                    target_d->outputConnections.append(&m_reverseFutureCallOut);
                    target_d->state.storeRelaxed(currentState);
                }
            }
        }
    }
}

bool FutureCallOut::tryEnter(char direction, const QFutureCallOutEvent &callOutEvent){
    Qt::HANDLE currentThread = QThread::currentThreadId();
    // while deferred events are pending, events of other threads queue up behind them to keep their order
    if(!m_pending->hasEvents.loadAcquire() && m_blocked.testAndSetAcquire(0, direction)){
        m_blockingThread.storeRelease(currentThread);
        return true;
    }
    if(m_blockingThread.loadAcquire()==currentThread){
        // echo of an event this thread is delivering right now
        return false;
    }
    // Another thread is delivering an event (e.g. suspend() on the target future while the source future finishes).
    // Dropping this event would lose it (e.g. the target never finishes), waiting for the other thread could deadlock
    // because both threads hold the mutex of one of the futures. Deferred to a helper thread instead.
    QSharedPointer<PendingCallOutEvents> pending = m_pending;
    QMutexLocker locker(&pending->mutex);
    pending->events << PendingCallOutEvents::Event{direction, callOutEvent.callOutType, callOutEvent.index1, callOutEvent.index2, callOutEvent.text};
    pending->hasEvents.storeRelease(1);
    if(!pending->draining){
        pending->draining = true;
        std::thread(&FutureCallOut::drainPendingEvents, this, &m_reverseFutureCallOut, pending, m_sourceFuture, m_targetFuture).detach();
    }
    return false;
}

void FutureCallOut::leave(){
    m_blockingThread.storeRelaxed(nullptr);
    m_blocked.storeRelease(0);
}

void FutureCallOut::drainPendingEvents(FutureCallOut* futureCallOut,
                                       ReverseFutureCallOut* reverseFutureCallOut,
                                       QSharedPointer<PendingCallOutEvents> pending,
                                       QSharedPointer<QFutureInterfaceBase> sourceFuture,
                                       QSharedPointer<QFutureInterfaceBase> targetFuture){
    QFutureInterfaceBasePrivate* source_d = d_ptr(sourceFuture);
    QFutureInterfaceBasePrivate* target_d = d_ptr(targetFuture);
    Qt::HANDLE currentThread = QThread::currentThreadId();
    int attempts = 0;
    while(true){
        PendingCallOutEvents::Event event;
        {
            QMutexLocker locker(&pending->mutex);
            if(pending->events.isEmpty()){
                pending->hasEvents.storeRelease(0);
                pending->draining = false;
                return;
            }
            event = pending->events.first();
        }
        // Holding the mutex of the future that emitted the event, as Qt does when sending call-out events.
        // The call-out is only deleted while delivering an event, i.e. with m_blocked set,
        // and it is disconnected from both futures under their mutexes before.
        QFutureInterfaceBasePrivate* emitter_d = event.direction>0 ? source_d : target_d;
        QFutureCallOutInterface* callOut = event.direction>0 ? static_cast<QFutureCallOutInterface*>(futureCallOut) : reverseFutureCallOut;
        if(!emitter_d){
            QMutexLocker locker(&pending->mutex);
            pending->events.clear();
            pending->hasEvents.storeRelease(0);
            pending->draining = false;
            return;
        }
        QMutexLocker emitterLocker(&emitter_d->m_mutex);
        if(!emitter_d->outputConnections.contains(callOut)){
            // finished and disconnected meanwhile: the call-out may already be deleted
            emitterLocker.unlock();
            QMutexLocker locker(&pending->mutex);
            pending->events.clear();
            pending->hasEvents.storeRelease(0);
            pending->draining = false;
            return;
        }
        if(!futureCallOut->m_blocked.testAndSetAcquire(0, event.direction)){
            // still busy: never wait while holding the future's mutex
            emitterLocker.unlock();
            if(++attempts<100)
                QThread::yieldCurrentThread();
            else
                QThread::msleep(1);
            continue;
        }
        attempts = 0;
        futureCallOut->m_blockingThread.storeRelease(currentThread);
        {
            QMutexLocker locker(&pending->mutex);
            pending->events.removeFirst();
        }
        QFutureCallOutEvent callOutEvent(event.callOutType, event.index1, event.index2);
        callOutEvent.text = event.text;
        try{
            if(event.direction>0)
                futureCallOut->deliverCallOutEvent(callOutEvent); // may delete futureCallOut
            else
                reverseFutureCallOut->deliverCallOutEvent(callOutEvent); // may delete futureCallOut
        }catch(...){
        }
    }
}

void FutureCallOut::postCallOutEvent(const QFutureCallOutEvent &callOutEvent){
    if(tryEnter(1, callOutEvent))
        deliverCallOutEvent(callOutEvent);
}

void FutureCallOut::deliverCallOutEvent(const QFutureCallOutEvent &callOutEvent){
    try{
        switch(callOutEvent.callOutType){
        case QFutureCallOutEvent::Started:
            m_targetFuture->reportStarted();
            break;
        case QFutureCallOutEvent::Finished:{
            QSharedPointer<QFutureInterfaceBase> targetFuture = m_targetFuture;
            targetFuture->reportFinished();
            disconnectFromOutputInterface(false); // deletes this
            // reportFinished() on QFutureInterfaceBase does not run the continuation (unlike QFutureInterface<T>::reportFinished()).
            // Without this, a then() attached to the translated future before the source finished is never executed.
            // Disconnected before, so that the continuation cannot trigger reverse call-outs into the source future.
            QPromise<std::nullptr_t>::runContinuation(targetFuture);
            return;
        }
        case QFutureCallOutEvent::Canceled:
#if QT_VERSION >= QT_VERSION_CHECK(6, 3, 0)
            if(m_sourceFuture->hasException()){
                m_targetFuture->reportException(m_sourceFuture->exceptionStore().exception());
#else
            if(std::exception_ptr exn = m_sourceFuture->exceptionStore().exception()){
                m_targetFuture->reportException(exn);
#endif
            }else{
                m_targetFuture->cancel();
            }
            break;
        case QFutureCallOutEvent::Suspending:
            m_targetFuture->setSuspended(true);
            break;
        case QFutureCallOutEvent::Suspended:
            m_targetFuture->reportSuspended();
            break;
        case QFutureCallOutEvent::Resumed:
            m_targetFuture->setSuspended(false);
            break;
        case QFutureCallOutEvent::Progress:
            m_targetFuture->setProgressValueAndText(callOutEvent.index1, callOutEvent.text);
            break;
        case QFutureCallOutEvent::ProgressRange:
            m_targetFuture->setProgressRange(callOutEvent.index1, callOutEvent.index2);
            break;
        case QFutureCallOutEvent::ResultsReady:
            if(QFutureInterfaceBasePrivate* target_d = d_ptr(m_targetFuture))
            {
                QMutexLocker<QMutex> locker(&target_d->m_mutex);
                bool b = m_targetFuture->resultStoreBase().filterMode();
                m_targetFuture->resultStoreBase().setFilterMode(m_sourceFuture->resultStoreBase().filterMode());
                m_resultTranslator(m_sourceFuture->resultStoreBase(), m_targetFuture->resultStoreBase(), callOutEvent.index1, callOutEvent.index2-callOutEvent.index1);
                m_targetFuture->resultStoreBase().setFilterMode(b);
            }
            m_targetFuture->reportResultsReady(callOutEvent.index1, callOutEvent.index2);
            break;
        }
    }catch(...){
        leave();
        throw;
    }
    leave();
}

void FutureCallOut::disconnectFromOutputInterface(bool isReverseEvent)
{
    class InactiveFutureCallOut final : public QFutureCallOutInterface{
        void postCallOutEvent(const QFutureCallOutEvent &) override{}
        void callOutInterfaceDisconnected() override{}
    };
    static InactiveFutureCallOut inactiveFutureCallOut;

    if(QFutureInterfaceBasePrivate* source_d = d_ptr(m_sourceFuture)){
        if(isReverseEvent){
            QMutexLocker lock(&source_d->m_mutex);
            auto index = source_d->outputConnections.indexOf(this);
            if (index > -1)
                source_d->outputConnections[index] = &inactiveFutureCallOut;
        }else{
            auto index = source_d->outputConnections.indexOf(this);
            if (index > -1)
                source_d->outputConnections[index] = &inactiveFutureCallOut;
        }
    }
    if(QFutureInterfaceBasePrivate* target_d = d_ptr(m_targetFuture)){
        if(isReverseEvent){
            auto index = target_d->outputConnections.indexOf(&m_reverseFutureCallOut);
            if (index > -1)
                target_d->outputConnections[index] = &inactiveFutureCallOut;
        }else{
            QMutexLocker lock(&target_d->m_mutex);
            auto index = target_d->outputConnections.indexOf(&m_reverseFutureCallOut);
            if (index > -1)
                target_d->outputConnections[index] = &inactiveFutureCallOut;
        }
    }
    delete this;
}

void ReverseFutureCallOut::postCallOutEvent(const QFutureCallOutEvent &callOutEvent){
    if(m_futureCallOut->tryEnter(-1, callOutEvent))
        deliverCallOutEvent(callOutEvent);
}

void ReverseFutureCallOut::deliverCallOutEvent(const QFutureCallOutEvent &callOutEvent){
    try{
        switch(callOutEvent.callOutType){
        case QFutureCallOutEvent::Started:
            m_futureCallOut->m_sourceFuture->reportStarted();
            break;
        case QFutureCallOutEvent::Finished:{
            QSharedPointer<QFutureInterfaceBase> sourceFuture = m_futureCallOut->m_sourceFuture;
            sourceFuture->reportFinished();
            m_futureCallOut->disconnectFromOutputInterface(true); // deletes m_futureCallOut and this
            // see FutureCallOut::deliverCallOutEvent
            QPromise<std::nullptr_t>::runContinuation(sourceFuture);
            return;
        }
        case QFutureCallOutEvent::Canceled:
#if QT_VERSION >= QT_VERSION_CHECK(6, 3, 0)
            if(m_futureCallOut->m_targetFuture->hasException()){
                m_futureCallOut->m_sourceFuture->reportException(m_futureCallOut->m_targetFuture->exceptionStore().exception());
#else
            if(std::exception_ptr exn = m_futureCallOut->m_targetFuture->exceptionStore().exception()){
                m_futureCallOut->m_sourceFuture->reportException(exn);
#endif
            }else{
                m_futureCallOut->m_sourceFuture->cancel();
            }
           break;
        case QFutureCallOutEvent::Suspending:
            m_futureCallOut->m_sourceFuture->setSuspended(true);
            break;
        case QFutureCallOutEvent::Suspended:
            m_futureCallOut->m_sourceFuture->reportSuspended();
            break;
        case QFutureCallOutEvent::Resumed:
            m_futureCallOut->m_sourceFuture->setSuspended(false);
            break;
        case QFutureCallOutEvent::Progress:
            m_futureCallOut->m_sourceFuture->setProgressValueAndText(callOutEvent.index1, callOutEvent.text);
            break;
        case QFutureCallOutEvent::ProgressRange:
            m_futureCallOut->m_sourceFuture->setProgressRange(callOutEvent.index1, callOutEvent.index2);
            break;
        case QFutureCallOutEvent::ResultsReady:
            if(m_futureCallOut->m_resultRetranslator){
                if(QFutureInterfaceBasePrivate* source_d = d_ptr(m_futureCallOut->m_sourceFuture))
                {
                    QMutexLocker<QMutex> locker(&source_d->m_mutex);
                    bool b = m_futureCallOut->m_sourceFuture->resultStoreBase().filterMode();
                    m_futureCallOut->m_sourceFuture->resultStoreBase().setFilterMode(m_futureCallOut->m_targetFuture->resultStoreBase().filterMode());
                    m_futureCallOut->m_resultRetranslator(m_futureCallOut->m_targetFuture->resultStoreBase(), m_futureCallOut->m_sourceFuture->resultStoreBase(), callOutEvent.index1, callOutEvent.index2-callOutEvent.index1);
                    m_futureCallOut->m_sourceFuture->resultStoreBase().setFilterMode(b);
                }
                m_futureCallOut->m_sourceFuture->reportResultsReady(callOutEvent.index1, callOutEvent.index2);
            }
            break;
        }
    }catch(...){
        m_futureCallOut->leave();
        throw;
    }
    m_futureCallOut->leave();
}

jobject QtJambiAPI::convertQFutureWatcherToJavaObject(JNIEnv* env, const QFutureWatcherBase* futureWatcher,
                                    FutureSetter futureSetter, FutureResult futureResult, FutureGetter futureGetter, FutureInterfaceGetter futureInterfaceGetter){
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForQObject(const_cast<QFutureWatcherBase*>(futureWatcher))){
        jobject result = link->getJavaObjectLocalRef(env);
        if(Java::QtCore::QFutureWatcher::isInstanceOf(env, result))
            return result;
    }
    jobject result = Java::QtCore::QFutureWatcher::newInstance(env, nullptr);
    Java::QtCore::QFutureWatcher::set_futureGetter(env, result, jlong(futureGetter));
    Java::QtCore::QFutureWatcher::set_futureSetter(env, result, jlong(futureSetter));
    Java::QtCore::QFutureWatcher::set_futureResult(env, result, jlong(futureResult));
    Java::QtCore::QFutureWatcher::set_futureInterfaceGetter(env, result, jlong(futureInterfaceGetter));
    QtJambiLink::createLinkForNativeQObject(env, result, const_cast<QFutureWatcherBase*>(futureWatcher));
    return result;
}

bool QtJambiAPI::isVariantFutureInterface(const QFutureInterfaceBase* base){
    if(!dynamic_cast<const QFutureInterface<QVariant>*>(base)){
#if defined(Q_OS_ANDROID) || defined(Q_OS_FREEBSD)
        if(base){
            QString baseType = QLatin1String(QtJambiAPI::typeName(QtJambiPrivate::CheckPointer<QFutureInterfaceBase>::trySupplyType(base)));
            return baseType==QLatin1String("QFutureInterface_shell")
                   || baseType==QLatin1String("QFutureInterface<QVariant>");
        }
#endif
        return false;
    }
    else return true;
};

bool QtJambiAPI::isVoidFutureInterface(const QFutureInterfaceBase* base){
    if(!dynamic_cast<const QFutureInterface<void>*>(base)){
#if defined(Q_OS_ANDROID) || defined(Q_OS_FREEBSD)
        if(base){
            QString baseType = QLatin1String(QtJambiAPI::typeName(QtJambiPrivate::CheckPointer<QFutureInterfaceBase>::trySupplyType(base)));
            return baseType==QLatin1String("QFutureInterface_vshell")
                   || baseType==QLatin1String("QFutureInterface<void>");
        }
#endif
        return false;
    }
    else return true;
};

const QFutureInterface<QVariant>* QtJambiAPI::asVariantFutureInterface(const QFutureInterfaceBase* base){
    if(const QFutureInterface<QVariant>* fiv = dynamic_cast<const QFutureInterface<QVariant>*>(base)){
        return fiv;
#if defined(Q_OS_ANDROID) || defined(Q_OS_FREEBSD)
    }else if(base){
        QString baseType = QLatin1String(QtJambiAPI::typeName(QtJambiPrivate::CheckPointer<QFutureInterfaceBase>::trySupplyType(base)));
        if(baseType==QLatin1String("QFutureInterface_shell")
            || baseType==QLatin1String("QFutureInterface<QVariant>")){
            return static_cast<const QFutureInterface<QVariant>*>(base);
        }
#endif
    }
    return nullptr;
}
QFutureInterface<QVariant>* QtJambiAPI::asVariantFutureInterface(QFutureInterfaceBase* base){
    if(QFutureInterface<QVariant>* fiv = dynamic_cast<QFutureInterface<QVariant>*>(base)){
        return fiv;
#if defined(Q_OS_ANDROID) || defined(Q_OS_FREEBSD)
    }else if(base){
        QString baseType = QLatin1String(QtJambiAPI::typeName(QtJambiPrivate::CheckPointer<QFutureInterfaceBase>::trySupplyType(base)));
        if(baseType==QLatin1String("QFutureInterface_shell")
            || baseType==QLatin1String("QFutureInterface<QVariant>")){
            return static_cast<QFutureInterface<QVariant>*>(base);
        }
#endif
    }
    return nullptr;
}

const QFutureInterface<void>* QtJambiAPI::asVoidFutureInterface(const QFutureInterfaceBase* base){
    if(const QFutureInterface<void>* fiv = dynamic_cast<const QFutureInterface<void>*>(base)){
        return fiv;
#if defined(Q_OS_ANDROID) || defined(Q_OS_FREEBSD)
    }else if(base){
        QString baseType = QLatin1String(QtJambiAPI::typeName(QtJambiPrivate::CheckPointer<QFutureInterfaceBase>::trySupplyType(base)));
        if(baseType==QLatin1String("QFutureInterface_vshell")
            || baseType==QLatin1String("QFutureInterface<void>")){
            return static_cast<const QFutureInterface<void>*>(base);
        }
#endif
    }
    return nullptr;
}
QFutureInterface<void>* QtJambiAPI::asVoidFutureInterface(QFutureInterfaceBase* base){
    if(QFutureInterface<void>* fiv = dynamic_cast<QFutureInterface<void>*>(base)){
        return fiv;
#if defined(Q_OS_ANDROID) || defined(Q_OS_FREEBSD)
    }else if(base){
        QString baseType = QLatin1String(QtJambiAPI::typeName(QtJambiPrivate::CheckPointer<QFutureInterfaceBase>::trySupplyType(base)));
        if(baseType==QLatin1String("QFutureInterface_vshell")
            || baseType==QLatin1String("QFutureInterface<void>")){
            return static_cast<QFutureInterface<void>*>(base);
        }
#endif
    }
    return nullptr;
}

std::unique_ptr<QFutureInterfaceBase> QtJambiAPI::getQFutureInterfaceFromQFutureWatcher(JNIEnv* env, jobject future){
    if(FutureInterfaceGetter futureInterfaceGetter = FutureInterfaceGetter(Java::QtCore::QFutureWatcher::futureInterfaceGetter(env, future))){
        QFutureWatcherBase* ft = QtJambiAPI::convertJavaObjectToNative<QFutureWatcherBase>(env, future);
        return futureInterfaceGetter(ft);
    }else{
        QFuture<QVariant>* _future = QtJambiAPI::convertJavaObjectToNative<QFuture<QVariant>>(env, Java::QtCore::QFutureWatcher::future(env, future));
        const QFutureInterfaceBase* base = QtPrivate::Continuation<QVariant,bool,bool>::sourceFuture(_future);
        if(const QFutureInterface<QVariant>* fiv = asVariantFutureInterface(base)){
            return std::unique_ptr<QFutureInterfaceBase>{new QFutureInterface<QVariant>(*fiv)};
        }else{
            return std::unique_ptr<QFutureInterfaceBase>{new QFutureInterfaceBase(*base)};
        }
    }
}

static bool containsFuture(const QList<QSharedPointer<QFutureInterfaceBase>>& futures, const QFutureInterfaceBase* future){
    for(const QSharedPointer<QFutureInterfaceBase>& f : futures){
        if(f.get()==future)
            return true;
    }
    return false;
}

/**
 * Collects the futures connected to source_d by call-outs (parents[0]: the top level one).
 * Strong references are taken while holding the mutex of the future whose connections are read:
 * another thread may finish the chain meanwhile and delete the call-outs (and with them their futures)
 * as soon as the mutex is released. With raw pointers the next level could lock the mutex of a deleted future.
 */
static void findParents(QList<QSharedPointer<QFutureInterfaceBase>>& parents, QFutureInterfaceBasePrivate* source_d){
    QList<QSharedPointer<QFutureInterfaceBase>> _parents;
    {
        // a call-out is replaced in outputConnections under this mutex before it is deleted
        QMutexLocker lock(&source_d->m_mutex);
        if(!source_d->outputConnections.isEmpty()){
            for(int i=0; i<source_d->outputConnections.size(); ++i){
                if(ReverseFutureCallOut* rco = dynamic_cast<ReverseFutureCallOut*>(source_d->outputConnections[i])){
                    if(rco->m_futureCallOut->m_topLevel)
                        parents[0] = rco->m_futureCallOut->m_sourceFuture;
                    else
                        _parents << rco->m_futureCallOut->m_sourceFuture;
                }else if(FutureCallOut* rco = dynamic_cast<FutureCallOut*>(source_d->outputConnections[i])){
                    if(rco->m_topLevel)
                        parents[0] = rco->m_sourceFuture;
                    else
                        _parents << rco->m_targetFuture;
                }
            }
        }
    }
    for(const QSharedPointer<QFutureInterfaceBase>& base : std::as_const(_parents)){
        if(!containsFuture(parents, base.get())){
            if(QFutureInterfaceBasePrivate* base_d = d_ptr(base)){
                parents << base;
                findParents(parents, base_d);
            }
        }
    }
}

QSharedPointer<QFutureInterfaceBase> QtJambiAPI::translateQFutureInterfaceShared(QSharedPointer<QFutureInterfaceBase>&& sourceFuture, QSharedPointer<QFutureInterfaceBase>&& targetFuture, ResultTranslator resultTranslator, ResultTranslator resultRetranslator, FutureInterfaceTypeTest futureInterfaceTypeTest){
    if(QFutureInterfaceBasePrivate* source_d = d_ptr(sourceFuture)){
        // in case of QFuture<QVariant> -> QFuture<T1> -> QFuture<QVariant>
        // don't use top-level base because QFuture<QVariant> could represent QFuture<T2>
        if(!isVariantFutureInterface(targetFuture.get())){
            QList<QSharedPointer<QFutureInterfaceBase>> parents;
            parents << QSharedPointer<QFutureInterfaceBase>(); // representing the top level element
            parents << sourceFuture;
            findParents(parents, source_d);
            parents.takeAt(1); // taking sourceFuture
            QSharedPointer<QFutureInterfaceBase> topLevel = parents.takeAt(0);
            if(topLevel && futureInterfaceTypeTest(topLevel.get()))
                return topLevel;
            for(const QSharedPointer<QFutureInterfaceBase>& base : std::as_const(parents)){
                if(futureInterfaceTypeTest(base.get())){
                    return base;
                }
            }
            if(topLevel && topLevel.get()!=sourceFuture.get() && !isVariantFutureInterface(targetFuture.get())){
                if(!isVariantFutureInterface(topLevel.get())){
                    // take the top level element
                    return topLevel;
                }
                if(isVariantFutureInterface(sourceFuture.get())){
                    if(QFutureInterface<QVariant>* topLevelVariant = asVariantFutureInterface(topLevel.get())){
                        sourceFuture = QSharedPointer<QFutureInterfaceBase>(new QFutureInterface<QVariant>(*topLevelVariant));
                    }
                }
            }
        }
        (new FutureCallOut(std::move(sourceFuture), std::move(targetFuture), resultTranslator, resultRetranslator))->initialize();
    }
    return {};
}

// kept for binaries built against former headers; the result is owned by the call-out chain
// and may be deleted when another thread finishes the chain, see translateQFutureInterfaceShared
QFutureInterfaceBase* QtJambiAPI::translateQFutureInterface(QSharedPointer<QFutureInterfaceBase>&& sourceFuture, QSharedPointer<QFutureInterfaceBase>&& targetFuture, ResultTranslator resultTranslator, ResultTranslator resultRetranslator, FutureInterfaceTypeTest futureInterfaceTypeTest){
    return translateQFutureInterfaceShared(std::move(sourceFuture), std::move(targetFuture), resultTranslator, resultRetranslator, futureInterfaceTypeTest).get();
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 4, 0) && QT_VERSION < QT_VERSION_CHECK(6, 5, 0)
void CoreAPI::cleanContinuation(JNIEnv*, QFutureInterfaceBase* b)
{
    if (!b->d)
        return;
    QMutexLocker lock(&b->d->continuationMutex);
    b->d->continuation = nullptr;
#if QT_VERSION > QT_VERSION_CHECK(6, 4, 0)
    b->d->continuationState = QFutureInterfaceBasePrivate::Cleaned;
#endif
}
#endif

const QFutureInterfaceBase& CoreAPI::futureInterface(const QFuture<QVariant>& future){
    return QFuture<std::nullptr_t>::d_ptr(future);
}

const QFutureInterfaceBase& CoreAPI::futureInterface(const QFuture<void>& future){
    return QFuture<std::nullptr_t>::d_ptr(future);
}

QFutureInterfaceBase& CoreAPI::futureInterface(QFuture<QVariant>& future){
    return QFuture<std::nullptr_t>::d_ptr(future);
}

QFutureInterfaceBase& CoreAPI::futureInterface(QFuture<void>& future){
    return QFuture<std::nullptr_t>::d_ptr(future);
}

const QFutureInterfaceBase* CoreAPI::futureInterface(const QFuture<QVariant>* future){
    return QFuture<std::nullptr_t>::d_ptr(future);
}

const QFutureInterfaceBase* CoreAPI::futureInterface(const QFuture<void>* future){
    return QFuture<std::nullptr_t>::d_ptr(future);
}

QFutureInterfaceBase* CoreAPI::futureInterface(QFuture<QVariant>* future){
    return QFuture<std::nullptr_t>::d_ptr(future);
}

QFutureInterfaceBase* CoreAPI::futureInterface(QFuture<void>* future){
    return QFuture<std::nullptr_t>::d_ptr(future);
}

void * CoreAPI::futurePrivate(const QFutureInterfaceBase * base){
    return d_ptr(const_cast<QFutureInterfaceBase*>(base));
}

void CoreAPI::invokeAndCatch(JNIEnv *__jni_env, void* ptr, void(*expression)(void*)){
    Q_ASSERT(expression);
    try{
        expression(ptr);
    }catch(const JavaException& exn){
        exn.raise();
    }catch(const QUnhandledException& exn){
        if(exn.exception()){
            invokeAndCatch(__jni_env, const_cast<QUnhandledException*>(&exn), [](void* ptr){
                QUnhandledException* exn = reinterpret_cast<QUnhandledException*>(ptr);
                std::rethrow_exception(exn->exception());
            });
        }
        JavaException::raise<Java::QtCore::QUnhandledException>(__jni_env, "An exception has been thrown in native code." QTJAMBI_STACKTRACEINFO );
    }catch(const QException& exn){
        if(typeid_equals(typeid(exn), typeid(QException))){
            JavaException::raise<Java::QtCore::QException>(__jni_env, "An exception has been thrown in native code." QTJAMBI_STACKTRACEINFO );
        }else{
            QByteArray exceptionName(QtJambiAPI::typeName(typeid(exn)));
            const char* what = exn.what();
            const char* original_what = exn.std::exception::what();
            if(what && QLatin1String(what)!=QLatin1String(original_what) && exceptionName!=what){
                JavaException::raise<Java::QtCore::QException>(__jni_env, QStringLiteral("An exception (%1) has been thrown in native code: %2").arg(QLatin1String(exceptionName), QLatin1String(what)) QTJAMBI_STACKTRACEINFO );
            }else{
                JavaException::raise<Java::QtCore::QException>(__jni_env, QStringLiteral("An exception (%1) has been thrown in native code.").arg(QLatin1String(exceptionName)) QTJAMBI_STACKTRACEINFO );
            }
        }
    }catch(const std::exception& exn){
        QByteArray exceptionName(QtJambiAPI::typeName(typeid(exn)));
        if(exn.what() && exceptionName!=exn.what()){
            JavaException::raise<Java::QtCore::QUnhandledException>(__jni_env, QStringLiteral("An exception (%1) has been thrown in native code: %2").arg(QLatin1String(exceptionName), QLatin1String(exn.what())) QTJAMBI_STACKTRACEINFO );
        }else{
            JavaException::raise<Java::QtCore::QUnhandledException>(__jni_env, QStringLiteral("An exception (%1) has been thrown in native code.").arg(QLatin1String(exceptionName)) QTJAMBI_STACKTRACEINFO );
        }
    }catch(...){
        JavaException::raise<Java::QtCore::QUnhandledException>(__jni_env, "An exception has been thrown in native code." QTJAMBI_STACKTRACEINFO );
    }
}
