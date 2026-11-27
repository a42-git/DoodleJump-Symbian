#ifndef BENCHMARKCLOCK_H
#define BENCHMARKCLOCK_H
#include <QtGlobal>
#include <QString>
#include <QElapsedTimer>
#ifdef Q_OS_SYMBIAN
#include <e32std.h>
#include <hal.h>
#endif
class BenchmarkClock {
    QElapsedTimer fallback;
#ifdef Q_OS_SYMBIAN
    TInt frequency;
    TUint32 previous;
    bool up;
    quint64 ticks;
#endif
public:
    void start() {
        fallback.start();
#ifdef Q_OS_SYMBIAN
        TInt direction=0;
        frequency=0;
        if(HAL::Get(HALData::EFastCounterFrequency,frequency)!=KErrNone || frequency<=0 || HAL::Get(HALData::EFastCounterCountsUp,direction)!=KErrNone) frequency=0;
        up=direction!=0;
        previous=User::FastCounter();
        ticks=0;
#endif
    }
    qint64 nowNs() {
#ifdef Q_OS_SYMBIAN
        if(frequency>0) {
            TUint32 current=User::FastCounter();
            TUint32 delta=up?current-previous:previous-current;
            previous=current;
            ticks+=delta;
            // Divide before multiplying to avoid long-running overflow.
            return qint64(ticks/frequency)*1000000000LL + qint64((ticks%frequency)*1000000000ULL/frequency);
        }
#endif
#if QT_VERSION >= QT_VERSION_CHECK(4,8,0)
        return fallback.nsecsElapsed();
#else
        return fallback.elapsed()*1000000LL;
#endif
    }
    QString description() const {
#ifdef Q_OS_SYMBIAN
        if(frequency>0) return QString("FastCounter %1 Hz").arg(frequency);
#endif
        return QString("Qt elapsed timer");
    }
};
#endif
