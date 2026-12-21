#pragma once

// Generated find()/replace() overloads build a QRegularExpression from a
// JavaScript RegExp; keep the include even though no helper uses the type.
#include <QtCore/QRegularExpression>
#include <QtCore/QVariant>
#include <QtCore/QThread>
#include <QtScript/QScriptValue>

template <typename T>
inline QVariant qVariantFromValue(const T &value)
{
    return QVariant::fromValue(value);
}

#if defined(QT_NO_SSL) && defined(QTSCRIPT_NETWORK_PACKAGE)
// The generated qtscript_network bindings call the full QtNetwork SSL surface
// (QSslError, QSslConfiguration, QSslCertificate, QSslCipher, QSslKey,
// QSslSocket, and their enums).  A Qt built without SSL support cannot satisfy
// that surface, and a partial stand-in here would only turn a missing-module
// build into a confusion of missing-member errors across a dozen files.  Fail
// loudly at the source of the dependency instead.
#error "The qtscript_network bindings require Qt with SSL support; build Qt with OpenSSL or drop qtscript_network from QTSCRIPT_NETWORK_PACKAGE."
#endif
