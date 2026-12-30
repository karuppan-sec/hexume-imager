#include "MultiHasher.h"

#include <QFuture>
#include <QtConcurrent/QtConcurrentRun>

#include <blake3.h>

#include <vector>

namespace dfir {

struct MultiHasher::Pending {
    std::vector<QFuture<void>> futures;
};

struct MultiHasher::Blake3 {
    Blake3() { blake3_hasher_init(&state); }
    blake3_hasher state;
};

MultiHasher::MultiHasher(const HashAlgorithms &algorithms) : m_pending(std::make_shared<Pending>())
{
    if (algorithms.md5)
        m_md5 = std::make_unique<QCryptographicHash>(QCryptographicHash::Md5);
    if (algorithms.sha1)
        m_sha1 = std::make_unique<QCryptographicHash>(QCryptographicHash::Sha1);
    if (algorithms.sha256)
        m_sha256 = std::make_unique<QCryptographicHash>(QCryptographicHash::Sha256);
    if (algorithms.blake3)
        m_blake3 = std::make_shared<Blake3>();
}

QString MultiHasher::blake3Version() { return QString::fromLatin1(blake3_version()); }

void MultiHasher::startAsync(const char *data, qint64 length)
{
    const QByteArrayView view(data, length);
    auto run = [view](QCryptographicHash *h) { h->addData(view); };
    m_pending->futures.clear();
    for (QCryptographicHash *h : {m_md5.get(), m_sha1.get(), m_sha256.get()})
        if (h)
            m_pending->futures.push_back(QtConcurrent::run(run, h));
    if (m_blake3)
        m_pending->futures.push_back(QtConcurrent::run(
            [view](blake3_hasher *h) { blake3_hasher_update(h, view.data(), size_t(view.size())); }, &m_blake3->state));
}

void MultiHasher::waitAsync()
{
    for (auto &f : m_pending->futures)
        f.waitForFinished();
    m_pending->futures.clear();
}

void MultiHasher::addData(const char *data, qint64 length)
{
    startAsync(data, length);
    waitAsync();
}

HashSet MultiHasher::result() const
{
    HashSet h;
    if (m_md5)
        h.md5 = QString::fromLatin1(m_md5->result().toHex());
    if (m_sha1)
        h.sha1 = QString::fromLatin1(m_sha1->result().toHex());
    if (m_sha256)
        h.sha256 = QString::fromLatin1(m_sha256->result().toHex());
    if (m_blake3) {
        QByteArray digest(BLAKE3_OUT_LEN, '\0');       // 256 bits, as b3sum prints it
        blake3_hasher_finalize(&m_blake3->state, reinterpret_cast<uint8_t *>(digest.data()), size_t(digest.size()));
        h.blake3 = QString::fromLatin1(digest.toHex());
    }
    return h;
}

} // namespace dfir
