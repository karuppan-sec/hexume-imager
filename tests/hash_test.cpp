// Unit test of the hashing code: published test vectors, block splitting, every choice of algorithms.
//   hash_test          exits 0 only if every check passed (also run by ctest)
#include "core/MultiHasher.h"

#include <QCoreApplication>
#include <QTextStream>

using namespace dfir;

namespace {

int failures = 0;

void check(bool ok, const QString &what)
{
    QTextStream(stdout) << (ok ? "ok    " : "FAIL  ") << what << "\n";
    if (!ok)
        ++failures;
}

HashAlgorithms choice(int bits)
{
    HashAlgorithms h;
    h.md5 = bits & 1;
    h.sha1 = bits & 2;
    h.sha256 = bits & 4;
    h.blake3 = bits & 8;
    return h;
}

HashSet hashOf(const QByteArray &data, int bits, qsizetype block)
{
    MultiHasher m(choice(bits));
    for (qsizetype i = 0; i < data.size(); i += block)
        m.addData(data.constData() + i, qMin(block, data.size() - i));
    return m.result();
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    // The input of the official BLAKE3 test vectors: bytes 0, 1, ... 250, 0, 1, ...
    // (test_vectors/test_vectors.json, first 32 bytes of "hash").
    const struct { int length; const char *blake3; } vectors[] = {
        {0, "af1349b9f5f9a1a6a0404dea36dcc9499bcb25c9adc112b7cc9a93cae41f3262"},
        {1, "2d3adedff11b61f14c886e35afa036736dcd87a74d27b5c1510225d0f592e213"},
        {1023, "10108970eeda3eb932baac1428c7a2163b0e924c9a9e25b35bba72b28f70bd11"},
        {1024, "42214739f095a406f3fc83deb889744ac00df831c10daa55189b5d121c855af7"},
        {1025, "d00278ae47eb27b34faecf67b4fe263f82d5412916c1ffd97c8cb7fb814b8444"},
        {102400, "bc3e3d41a1146b069abffad3c0d44860cf664390afce4d9661f7902e7943e085"},
    };
    for (const auto &v : vectors) {
        QByteArray data(v.length, '\0');
        for (int i = 0; i < v.length; ++i)
            data[i] = char(i % 251);
        for (qsizetype block : {qsizetype(1000), qsizetype(4096), qsizetype(1) << 20})
            check(hashOf(data, 8, block).blake3 == QLatin1String(v.blake3),
                  QStringLiteral("BLAKE3 test vector, %1 bytes in blocks of %2").arg(v.length).arg(block));
    }

    // "abc": RFC 1321, FIPS 180-4, and b3sum
    const HashSet abc = hashOf("abc", 15, 1);
    check(abc.md5 == QLatin1String("900150983cd24fb0d6963f7d28e17f72"), QStringLiteral("MD5 of abc"));
    check(abc.sha1 == QLatin1String("a9993e364706816aba3e25717850c26c9cd0d89d"), QStringLiteral("SHA-1 of abc"));
    check(abc.sha256 == QLatin1String("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"), QStringLiteral("SHA-256 of abc"));
    check(abc.blake3 == QLatin1String("6437b3ac38465133ffb63b75273a8db548c558465d79db03fd359c6cd5bd9d85"), QStringLiteral("BLAKE3 of abc"));

    // Every choice gives exactly the chosen hashes, with the same values as all four together.
    for (int bits = 0; bits < 16; ++bits) {
        const HashAlgorithms a = choice(bits);
        const HashSet h = hashOf("abc", bits, 2);
        const bool ok = h.md5 == (a.md5 ? abc.md5 : QString()) && h.sha1 == (a.sha1 ? abc.sha1 : QString())
                        && h.sha256 == (a.sha256 ? abc.sha256 : QString()) && h.blake3 == (a.blake3 ? abc.blake3 : QString())
                        && h.isEmpty() == !a.any() && h.differingFrom(abc).isEmpty();
        check(ok, QStringLiteral("choice: %1").arg(a.any() ? a.names() : QStringLiteral("none")));
        const HashAlgorithms s = a.strongest();
        check(int(s.md5) + s.sha1 + s.sha256 + s.blake3 == int(a.any()) && (!a.sha256 || s.sha256)
                  && (a.sha256 || !a.blake3 || s.blake3),
              QStringLiteral("  strongest: %1").arg(s.any() ? s.names() : QStringLiteral("none")));
    }

    // Comparison: a wrong or missing value is reported by name.
    HashSet other = abc;
    other.blake3[0] = QLatin1Char('0');
    check(abc.differingFrom(other) == QStringList{QStringLiteral("BLAKE3")}, QStringLiteral("a different BLAKE3 is reported"));
    other.blake3.clear();
    check(abc.differingFrom(other) == QStringList{QStringLiteral("BLAKE3")}, QStringLiteral("a missing BLAKE3 is reported"));

    // The defaults of the wizard: BLAKE3 is offered, not preselected.
    check(HashAlgorithms().names() == QLatin1String("MD5, SHA-1, SHA-256"), QStringLiteral("default choice"));

    QTextStream(stdout) << (failures ? "FAILED: " : "all passed, failures: ") << failures << "\n";
    return failures ? 1 : 0;
}
