#include "qalculator.hpp"

#include <algorithm>

#include <qstringlist.h>
#include <qtconcurrentrun.h>

#include <libqalculate/qalculate.h>

#include "util/i18n.hpp"

namespace caelestia::shell {

using Qt::StringLiterals::operator""_s;
using util::i18n::mark;

QMutex Qalculator::s_calculatorMutex;

Qalculator::Qalculator(QObject* parent)
    : QObject(parent) {
    if (!CALCULATOR) {
        // Calculator constructor sets the global `calculator` pointer (CALCULATOR macro),
        // but we need to assign it to a var so compiler doesn't flag it as a leak
        static const auto* s_instance = new Calculator();
        Q_UNUSED(s_instance)
        CALCULATOR->loadExchangeRates();
        CALCULATOR->loadGlobalDefinitions();
        CALCULATOR->loadLocalDefinitions();
    }
}

QString Qalculator::eval(const QString& expr, bool printExpr) {
    if (expr.isEmpty()) {
        return {};
    }

    const auto r = evaluate(expr);
    if (r.formatted.isEmpty())
        return r.message;
    return printExpr ? r.formatted : r.raw;
}

void Qalculator::evalAsync(const QString& expr) {
    const auto gen = ++m_generation;

    if (expr.isEmpty()) {
        clearResult();
        setBusy(false);
        return;
    }

    setBusy(true);

    QtConcurrent::run([expr] {
        return evaluate(expr);
    }).then(this, [this, gen](const Result& result) {
        applyResult(gen, result);
    });
}

QString Qalculator::result() const {
    return m_result;
}

QString Qalculator::rawResult() const {
    return m_rawResult;
}

bool Qalculator::busy() const {
    return m_busy;
}

QString Qalculator::message() const {
    return m_message;
}

bool Qalculator::messageIsError() const {
    return m_messageIsError;
}

Qalculator::Result Qalculator::evaluate(const QString& expr) {
    const QMutexLocker locker(&s_calculatorMutex);

    const EvaluationOptions eo;
    PrintOptions po;
    po.interval_display = INTERVAL_DISPLAY_SIGNIFICANT_DIGITS;

    const std::string unlocalized =
        CALCULATOR->unlocalizeExpression(expr.toStdString(), eo.parse_options);

    std::string parsed;
    po.number_fraction_format = FRACTION_FRACTIONAL;
    const std::string frac = CALCULATOR->calculateAndPrint(unlocalized, 100, eo, po, &parsed);

    po.number_fraction_format = FRACTION_DECIMAL;
    const std::string dec = CALCULATOR->calculateAndPrint(unlocalized, 100, eo, po);

    const auto strip = [](std::string s) {
        s.erase(std::remove(s.begin(), s.end(), ' '), s.end());
        return s;
    };

    std::string result;
    if (frac == dec)
        result = frac;
    else if (strip(frac) == strip(parsed))
        result = dec;
    else
        result = frac + " ≈ " + dec;

    QStringList messages;
    bool hasError = false;
    bool hasWarning = false;
    while (CALCULATOR->message()) {
        const auto* msg = CALCULATOR->message();
        if (!msg->message().empty()) {
            hasError = hasError || msg->type() == MESSAGE_ERROR;
            hasWarning = hasWarning || msg->type() == MESSAGE_WARNING;
            messages << QString::fromStdString(msg->message());
        }
        CALCULATOR->nextMessage();
    }
    // We calculate twice, so the same message can show up twice
    messages.removeDuplicates();

    QString message;
    if (!messages.isEmpty()) {
        const auto joined = messages.join(u"; "_s);
        if (hasError)
            // TRANSLATORS: %1 = a message from Qalculate, we don't translate it
            message = mark(u"error: %1"_s, { joined });
        else if (hasWarning)
            // TRANSLATORS: %1 = a message from Qalculate, we don't translate it
            message = mark(u"warning: %1"_s, { joined });
        else
            message = joined;
    }

    // Messages are shown separately from the result so they don't take over the main view
    if (hasError)
        return { {}, {}, message, true };

    return { u"%1 = %2"_s.arg(QString::fromStdString(parsed), QString::fromStdString(result)),
             QString::fromStdString(dec), message, false };
}

void Qalculator::applyResult(quint64 gen, const Result& r) {
    if (gen != m_generation)
        return;

    if (m_result != r.formatted) {
        m_result = r.formatted;
        emit resultChanged();
    }
    if (m_rawResult != r.raw) {
        m_rawResult = r.raw;
        emit rawResultChanged();
    }
    if (m_message != r.message || m_messageIsError != r.isError) {
        m_message = r.message;
        m_messageIsError = r.isError;
        emit messageChanged();
    }

    setBusy(false);
}

void Qalculator::clearResult() {
    if (!m_result.isEmpty()) {
        m_result.clear();
        emit resultChanged();
    }
    if (!m_rawResult.isEmpty()) {
        m_rawResult.clear();
        emit rawResultChanged();
    }
    if (!m_message.isEmpty() || m_messageIsError) {
        m_message.clear();
        m_messageIsError = false;
        emit messageChanged();
    }
}

void Qalculator::setBusy(bool busy) {
    if (m_busy == busy)
        return;

    m_busy = busy;
    emit busyChanged();
}

} // namespace caelestia::shell
