#include "ui/SoundPlayer.h"

#include <QByteArray>
#include <QFile>
#include <QString>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>

namespace {

QByteArray loadSound(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return file.readAll();
}

void playSound(const QByteArray& data) {
    if (data.isEmpty()) return;

    PlaySoundW(reinterpret_cast<LPCWSTR>(data.constData()), nullptr,
               SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
}

}  // namespace

void SoundPlayer::playSwap() {
    static const QByteArray sound = loadSound(QStringLiteral(":/sounds/swap.wav"));
    playSound(sound);
}

void SoundPlayer::playMatch(int combo) {
    static const QByteArray sounds[] = {
        loadSound(QStringLiteral(":/sounds/match.wav")),
        loadSound(QStringLiteral(":/sounds/combo2.wav")),
        loadSound(QStringLiteral(":/sounds/combo3.wav")),
        loadSound(QStringLiteral(":/sounds/combo4.wav")),
        loadSound(QStringLiteral(":/sounds/combo5.wav")),
    };

    int index = combo - 1;
    if (index < 0) index = 0;
    if (index > 4) index = 4;
    playSound(sounds[index]);
}

void SoundPlayer::playReturn() {
    static const QByteArray sound = loadSound(QStringLiteral(":/sounds/return.wav"));
    playSound(sound);
}

void SoundPlayer::playWin() {
    static const QByteArray sound = loadSound(QStringLiteral(":/sounds/win.wav"));
    playSound(sound);
}
