#pragma once

#include <qmutex.h>
#include <qobject.h>
#include <qpair.h>
#include <qqmlintegration.h>

namespace caelestia::shell {

class Qalculator : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString result READ result NOTIFY resultChanged)
    Q_PROPERTY(QString rawResult READ rawResult NOTIFY rawResultChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString message READ message NOTIFY messageChanged)
    Q_PROPERTY(bool messageIsError READ messageIsError NOTIFY messageChanged)

public:
    explicit Qalculator(QObject* parent = nullptr);

    [[nodiscard]] Q_INVOKABLE static QString eval(const QString& expr, bool printExpr = true);
    Q_INVOKABLE void evalAsync(const QString& expr);

    [[nodiscard]] QString result() const;
    [[nodiscard]] QString rawResult() const;
    [[nodiscard]] bool busy() const;
    [[nodiscard]] QString message() const;
    [[nodiscard]] bool messageIsError() const;

signals:
    void resultChanged();
    void rawResultChanged();
    void busyChanged();
    void messageChanged();

private:
    static QMutex s_calculatorMutex;

    struct Result {
        QString formatted;
        QString raw;
        QString message;
        bool isError = false;
    };

    [[nodiscard]] static Result evaluate(const QString& expr);

    void applyResult(quint64 gen, const Result& result);
    void clearResult();
    void setBusy(bool busy);

    QString m_result;
    QString m_rawResult;
    QString m_message;
    bool m_messageIsError = false;
    bool m_busy = false;
    quint64 m_generation = 0;
};

} // namespace caelestia::shell
