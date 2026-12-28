#include "../src/Player/PlayerService.h"

#include <QSignalSpy>
#include <QtTest>

// Полная очистка источников плеера: после неё нельзя запустить старый
// трек и увидеть прежние URL/длительность.
class PlayerClearSourcesTest : public QObject {
  Q_OBJECT

private slots:
  void clearsCurrentSourceAndStops();
};

void PlayerClearSourcesTest::clearsCurrentSourceAndStops() {
  PlayerService service;
  service.setTrackDuration(180000);
  service.playUrl(QStringLiteral("file:///nonexistent-track.mp3"));

  QCOMPARE(service.currentUrl(), QStringLiteral("file:///nonexistent-track.mp3"));
  QCOMPARE(service.duration(), 180000);

  QSignalSpy urlSpy(&service, &PlayerService::currentUrlChanged);
  service.clearSources();

  QVERIFY(service.currentUrl().isEmpty());
  QVERIFY(service.duration() <= 0);
  QVERIFY(!service.isPlaying());
  QCOMPARE(urlSpy.count(), 1);
}

QTEST_MAIN(PlayerClearSourcesTest)

#include "tst_player_clear_sources.moc"
