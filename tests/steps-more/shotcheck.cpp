// SPDX-License-Identifier: LGPL-2.1-or-later
// Checks screenshots: each PNG must load, have the given size, and have at least 2 % of its pixels in a colour other
// than the most common one, so that a black, white or empty grab fails.
// Usage: shotcheck WIDTH HEIGHT FILE.png...
#include <QColor>
#include <QCoreApplication>
#include <QHash>
#include <QImage>
#include <cstdio>

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    if (argc < 4) {
        std::fprintf(stderr, "usage: shotcheck WIDTH HEIGHT FILE.png...\n");
        return 2;
    }
    const int width = QString::fromLocal8Bit(argv[1]).toInt();
    const int height = QString::fromLocal8Bit(argv[2]).toInt();
    int failures = 0;
    for (int i = 3; i < argc; i++) {
        const QString path = QString::fromLocal8Bit(argv[i]);
        const QImage image = QImage(path).convertToFormat(QImage::Format_RGB32);
        if (image.isNull()) {
            std::printf("FAIL %s: cannot load\n", qPrintable(path));
            failures++;
            continue;
        }
        // A HiDPI grab is bigger by the device pixel ratio; the tests run at ratio 1.
        if (image.width() != width || image.height() != height) {
            std::printf("FAIL %s: size %dx%d, expected %dx%d\n", qPrintable(path), image.width(), image.height(),
                width, height);
            failures++;
            continue;
        }
        QHash<QRgb, int> counts;
        for (int y = 0; y < image.height(); y++) {
            for (int x = 0; x < image.width(); x++) {
                counts[image.pixel(x, y)]++;
            }
        }
        int most = 0;
        QRgb mostColor = 0;
        for (auto it = counts.cbegin(); it != counts.cend(); ++it) {
            if (it.value() > most) {
                most = it.value();
                mostColor = it.key();
            }
        }
        const int total = image.width() * image.height();
        const double others = 100.0 * (total - most) / total;
        const bool ok = counts.size() >= 2 && others >= 2.0;
        std::printf("%s %s: %lld colours, %.1f %% not %s\n", ok ? "OK" : "FAIL", qPrintable(path),
            static_cast<long long>(counts.size()), others, qPrintable(QColor(mostColor).name()));
        if (!ok) {
            failures++;
        }
    }
    return failures == 0 ? 0 : 1;
}
