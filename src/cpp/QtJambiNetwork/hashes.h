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

#ifndef QTJAMBINETWORK_HASHES_H
#define QTJAMBINETWORK_HASHES_H

#include <QtJambi/Global>
#include <QtNetwork/QHttpPart>
#include <QtNetwork/QNetworkAddressEntry>
#include <QtNetwork/QNetworkCacheMetaData>
#include <QtNetwork/QHstsPolicy>
#include <QtNetwork/QSslPreSharedKeyAuthenticator>
#include <QtNetwork/QNetworkCookie>
#include <QtNetwork/QNetworkProxyQuery>
#include <QtNetwork/QAuthenticator>
#include <QtNetwork/QSslKey>
#include <QtNetwork/QSslCipher>
#include <QtNetwork/QSslConfiguration>
#include <QtNetwork/QHttp2Configuration>
#include <QtNetwork/QSslDiffieHellmanParameters>
#include <QtNetwork/QSslEllipticCurve>
#include <QtCore/QDeadlineTimer>
#include <QtCore/QList>
#include <QtJambiCore/hashes.h>

size_t qHash(const QHttpPart &value, size_t seed = 0);

inline size_t qHash(const QHstsPolicy& p, size_t seed = 0){
    return qHashMulti(seed, p.expiry(), p.includesSubDomains(), p.host());
}

inline size_t qHash(const QNetworkAddressEntry& p, size_t seed = 0){
    return qHashMulti(seed, int(p.dnsEligibility()), p.ip(), p.netmask(), p.prefixLength(),
                      p.isLifetimeKnown(), p.preferredLifetime().deadline(), p.validityLifetime().deadline(), p.isPermanent());
}

inline size_t qHash(const QNetworkCacheMetaData& p, size_t seed = 0){
    QNetworkCacheMetaData::RawHeaderList rawHeaders = p.rawHeaders();
    QNetworkCacheMetaData::AttributesMap attributes = p.attributes();
    return qHashMulti(seed, p.isValid(), p.url(), p.lastModified(), p.expirationDate(), p.saveToDisk(),
                      rawHeaders.size(), rawHeaders, attributes.size(), attributes.keys());
}

inline size_t qHash(const QSslPreSharedKeyAuthenticator& value, size_t seed = 0){
    return qHashMulti(seed, value.identityHint(), value.identity(), value.maximumIdentityLength(), value.preSharedKey(), value.maximumPreSharedKeyLength());
}

inline size_t qHash(const QNetworkCookie& p, size_t seed = 0){
    return qHashMulti(seed, p.isSecure(), p.isHttpOnly(), p.isSessionCookie(), p.expirationDate(), p.domain(), p.path(), p.name(), p.value());
}

inline size_t qHash(const QNetworkProxy& p, size_t seed = 0){
    return qHashMulti(seed, int(p.type()), p.capabilities(), p.isCachingProxy(),
                      p.isTransparentProxy(), p.user(), p.password(), p.hostName(), p.port(), p.rawHeaderList());
}

inline size_t qHash(const QNetworkProxyQuery& p, size_t seed = 0){
    return qHashMulti(seed, int(p.queryType()), p.peerPort(), p.peerHostName(), p.localPort(), p.protocolTag(), p.url());
}

inline size_t qHash(const QNetworkRequest& p, size_t seed = 0){
    return qHashMulti(seed, p.url(), quintptr(p.originatingObject()), int(p.priority()), p.maximumRedirectsAllowed());
}

inline size_t qHash(const QAuthenticator& p, size_t seed = 0){
    if(p.isNull())
        return 0;
    return qHashMulti(seed, p.user(), p.password(), p.realm(), p.options().keys());
}

#ifndef QT_NO_SSL

inline size_t qHash(const QSslKey& p, size_t seed = 0){
    if(p.isNull())
        return 0;
    return qHashMulti(seed, p.type(), quintptr(p.handle()), p.length(), p.algorithm());
}

inline size_t qHash(const QSslCipher& p, size_t seed = 0){
    if(p.isNull())
        return 0;
    return qHashMulti(seed, p.name(), quintptr(p.protocol()), p.usedBits(),
                      p.supportedBits(), p.protocolString(), p.encryptionMethod(),
                      p.keyExchangeMethod(), p.authenticationMethod());
}

inline size_t qHash(const QSslConfiguration& p, size_t seed = 0){
    if(p.isNull())
        return 0;
    return qHashMulti(seed, p.ciphers(), quintptr(p.protocol()), p.privateKey(),
                      p.sessionCipher(), p.sessionTicket(), p.caCertificates(),
                      p.ellipticCurves(), p.peerVerifyMode(), p.peerCertificate(),
                      p.peerVerifyDepth(), p.sessionProtocol(), p.localCertificate(),
                      p.ephemeralServerKey(), p.ocspStaplingEnabled(), p.allowedNextProtocols(),
                      p.peerCertificateChain(), p.localCertificateChain(), p.nextNegotiatedProtocol(),
                      p.diffieHellmanParameters(), p.preSharedKeyIdentityHint(), p.sessionTicketLifeTimeHint(),
#if QT_CONFIG(dtls)
                      p.dtlsCookieVerificationEnabled(),
#endif // dtls
                      p.nextProtocolNegotiationStatus(), p.supportedCiphers());
}

#endif // def QT_NO_SSL

inline size_t qHash(const QHttp2Configuration& p, size_t seed = 0){
    return qHashMulti(seed, p.serverPushEnabled(), quintptr(p.huffmanCompressionEnabled()),
                      p.sessionReceiveWindowSize(), p.streamReceiveWindowSize(), p.maxFrameSize());
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0) && defined(QTJAMBI_GENERATOR_RUNNING)
size_t qHash(const QHttp1Configuration &value, size_t seed = 0);
#endif

#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
inline size_t qHash(const QHttpHeaders &value, size_t seed = 0){
    struct HttpHeaders{
        QExplicitlySharedDataPointer<QHttpHeadersPrivate> d;
    };
    return qHash(quintptr(reinterpret_cast<const HttpHeaders&>(value).d.constData()), seed);
}
inline bool operator==(const QHttpHeaders &v1, const QHttpHeaders &v2){
    struct HttpHeaders{
        QExplicitlySharedDataPointer<QHttpHeadersPrivate> d;
    };
    return reinterpret_cast<const HttpHeaders&>(v1).d.constData()==reinterpret_cast<const HttpHeaders&>(v2).d.constData();
}
#endif

#endif // QTJAMBINETWORK_HASHES_H
