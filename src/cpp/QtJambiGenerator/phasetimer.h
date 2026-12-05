/****************************************************************************
**
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** This file is part of QtJambi.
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

#ifndef PHASETIMER_H
#define PHASETIMER_H

#include <QtCore/QElapsedTimer>
#include <cstdio>

// CPU time of the calling thread in milliseconds (defined in generator.cpp).
qint64 phaseTimerThreadCpuMs();

// Measures the duration of a generator phase and prints it to stdout as
// "[timing] <phase> <wall clock ms> ms (thread cpu <ms> ms)".
// The CPU time is the one of the measuring thread; it is less sensitive to other load on the machine
// but does not contain work done by other threads.
// The output is printed when stop() is called or the timer is destroyed.
// lap() prints the time since the last lap (or start) under the given name and continues.
class PhaseTimer{
public:
    explicit PhaseTimer(const char* name) : m_name(name), m_total(), m_lap() {
        m_total.start();
        m_lap.start();
        m_cpuStart = m_cpuLap = threadCpuMs();
    }
    ~PhaseTimer(){
        stop();
    }
    void lap(const char* name){
        const qint64 cpu = threadCpuMs();
        print(name, m_lap.restart(), cpu - m_cpuLap);
        m_cpuLap = cpu;
    }
    void stop(){
        if(m_name){
            print(m_name, m_total.elapsed(), threadCpuMs() - m_cpuStart);
            m_name = nullptr;
        }
    }
private:
    static void print(const char* name, qint64 ms, qint64 cpuMs){
        std::printf("[timing] %-48s %8lld ms (thread cpu %8lld ms)\n", name, static_cast<long long>(ms), static_cast<long long>(cpuMs));
        std::fflush(stdout);
    }
    static qint64 threadCpuMs(){
        return phaseTimerThreadCpuMs();
    }
    const char* m_name;
    QElapsedTimer m_total;
    QElapsedTimer m_lap;
    qint64 m_cpuStart = 0;
    qint64 m_cpuLap = 0;
};

#endif // PHASETIMER_H
