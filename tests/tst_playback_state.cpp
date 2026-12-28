#include "../src/Playback/PlaybackState.h"

#include <QtTest>

class PlaybackStateTest : public QObject {
  Q_OBJECT

private slots:
  void roundTripsQueueAndPosition();
  void usesCurrentTrackWhenQueueIsEmpty();
  void rejectsBrokenData();
  void skipsTracksWithoutId();
  void roundTripsExtendedFields();
  void readsLegacyVersionOne();
  void rejectsUnsupportedVersion();
};

namespace {

Track makeTrack(const QString &id, const QString &title) {
  Track track;
  track.id = id;
  track.title = title;
  track.coverUri = QStringLiteral("avatars/%1").arg(id);
  track.durationMs = 245000;
  track.version = QStringLiteral("Live");
  track.liked = true;
  track.disliked = false;
  track.available = true;

  Artist artist;
  artist.id = QStringLiteral("artist-") + id;
  artist.name = QStringLiteral("Artist ") + id;
  track.artists.append(artist);

  Album album;
  album.id = QStringLiteral("album-") + id;
  album.title = QStringLiteral("Album ") + id;
  album.coverUri = QStringLiteral("avatars/album-%1").arg(id);
  album.year = 2024;
  album.type = QStringLiteral("album");
  track.albums.append(album);

  return track;
}

} // namespace

void PlaybackStateTest::roundTripsQueueAndPosition() {
  const QList<Track> tracks = {
      makeTrack(QStringLiteral("1"), QStringLiteral("Первый")),
      makeTrack(QStringLiteral("2"), QStringLiteral("Второй"))};

  const QByteArray data = PlaybackState::serialize(
      tracks, 1, tracks.at(1), 93000, QStringLiteral("Плейлист"),
      QStringLiteral("playlist"), QStringLiteral("user:123"));

  const PlaybackState::Snapshot snapshot = PlaybackState::deserialize(data);

  QVERIFY(snapshot.isValid());
  QCOMPARE(snapshot.tracks.size(), 2);
  QCOMPARE(snapshot.currentIndex, 1);
  QCOMPARE(snapshot.positionMs, 93000);

  QCOMPARE(snapshot.currentTrack.id, QStringLiteral("2"));
  QCOMPARE(snapshot.currentTrack.title, QStringLiteral("Второй"));
  QCOMPARE(snapshot.currentTrack.coverUri, QStringLiteral("avatars/2"));
  QCOMPARE(snapshot.currentTrack.durationMs, 245000);
  QCOMPARE(snapshot.currentTrack.version, QStringLiteral("Live"));
  QVERIFY(snapshot.currentTrack.liked);
  QCOMPARE(snapshot.currentTrack.artists.size(), 1);
  QCOMPARE(snapshot.currentTrack.artists.first().id, QStringLiteral("artist-2"));
  QCOMPARE(snapshot.currentTrack.artists.first().name, QStringLiteral("Artist 2"));
  QCOMPARE(snapshot.currentTrack.albums.size(), 1);
  QCOMPARE(snapshot.currentTrack.albums.first().id, QStringLiteral("album-2"));
  QCOMPARE(snapshot.currentTrack.albums.first().title, QStringLiteral("Album 2"));
  QCOMPARE(snapshot.currentTrack.albums.first().year, 2024);
  QCOMPARE(snapshot.currentTrack.albums.first().type, QStringLiteral("album"));

  QCOMPARE(snapshot.sourceTitle, QStringLiteral("Плейлист"));
  QCOMPARE(snapshot.sourceType, QStringLiteral("playlist"));
  QCOMPARE(snapshot.sourceId, QStringLiteral("user:123"));
}

void PlaybackStateTest::usesCurrentTrackWhenQueueIsEmpty() {
  const Track track = makeTrack(QStringLiteral("solo"), QStringLiteral("Один"));
  const QByteArray data =
      PlaybackState::serialize({}, -1, track, 15000, QStringLiteral("Поиск"),
                               QStringLiteral("search"));

  const PlaybackState::Snapshot snapshot = PlaybackState::deserialize(data);

  QVERIFY(snapshot.isValid());
  QVERIFY(snapshot.tracks.isEmpty());
  QCOMPARE(snapshot.currentTrack.id, QStringLiteral("solo"));
  QCOMPARE(snapshot.positionMs, 15000);
  QCOMPARE(snapshot.sourceType, QStringLiteral("search"));
}

void PlaybackStateTest::rejectsBrokenData() {
  QVERIFY(!PlaybackState::deserialize({}).isValid());
  QVERIFY(!PlaybackState::deserialize(QByteArray("not a json")).isValid());
  QVERIFY(!PlaybackState::deserialize(QByteArray("[]")).isValid());

  const PlaybackState::Snapshot emptyTrackPosition = PlaybackState::deserialize(
      QByteArray(R"({"version":1,"positionMs":-500,"tracks":[],"currentTrack":{}})"));
  QVERIFY(!emptyTrackPosition.isValid());
  QCOMPARE(emptyTrackPosition.positionMs, 0);
}

void PlaybackStateTest::skipsTracksWithoutId() {
  const QByteArray data = QByteArray(R"({
    "version": 1,
    "tracks": [{"id": "", "title": "Пустой"}, {"id": "ok", "title": "Норм"}],
    "currentIndex": 0,
    "positionMs": 100
  })");

  const PlaybackState::Snapshot snapshot = PlaybackState::deserialize(data);

  QCOMPARE(snapshot.tracks.size(), 1);
  QCOMPARE(snapshot.tracks.first().id, QStringLiteral("ok"));
  QCOMPARE(snapshot.currentTrack.id, QStringLiteral("ok"));
}

void PlaybackStateTest::roundTripsExtendedFields() {
  const QList<Track> tracks = {makeTrack(QStringLiteral("1"), QStringLiteral("Первый")),
                               makeTrack(QStringLiteral("2"), QStringLiteral("Второй"))};

  const QByteArray data = PlaybackState::serialize(
      tracks, 1, tracks.at(1), 42000, QStringLiteral("Волна по треку"),
      QStringLiteral("station"), QStringLiteral("track:seed-1"), 2, true,
      QStringLiteral("123456"), true, QStringLiteral("seed-1"), QStringLiteral("track"),
      QStringLiteral("seed-1"), QStringLiteral("Волна по треку"));

  const PlaybackState::Snapshot snapshot = PlaybackState::deserialize(data);

  QVERIFY(snapshot.isValid());
  QCOMPARE(snapshot.tracks.size(), 2);
  QCOMPARE(snapshot.currentIndex, 1);
  QCOMPARE(snapshot.positionMs, 42000);
  QCOMPARE(snapshot.sourceTitle, QStringLiteral("Волна по треку"));
  QCOMPARE(snapshot.sourceType, QStringLiteral("station"));
  QCOMPARE(snapshot.sourceId, QStringLiteral("track:seed-1"));
  QCOMPARE(snapshot.repeatMode, 2);
  QVERIFY(snapshot.shuffleEnabled);
  QCOMPARE(snapshot.accountUid, QStringLiteral("123456"));
  QVERIFY(snapshot.trackWave);
  QCOMPARE(snapshot.seedTrackId, QStringLiteral("seed-1"));
  QCOMPARE(snapshot.stationType, QStringLiteral("track"));
  QCOMPARE(snapshot.stationTag, QStringLiteral("seed-1"));
  QCOMPARE(snapshot.stationTitle, QStringLiteral("Волна по треку"));
}

void PlaybackStateTest::readsLegacyVersionOne() {
  const QByteArray data = QByteArray(R"({
    "version": 1,
    "currentIndex": 0,
    "positionMs": 5000,
    "source": {"title": "Альбом", "type": "album", "id": "42"},
    "tracks": [{"id": "old", "title": "Старый"}]
  })");

  const PlaybackState::Snapshot snapshot = PlaybackState::deserialize(data);

  QVERIFY(snapshot.isValid());
  QCOMPARE(snapshot.currentTrack.id, QStringLiteral("old"));
  QCOMPARE(snapshot.sourceId, QStringLiteral("42"));
  QCOMPARE(snapshot.repeatMode, 0);
  QVERIFY(!snapshot.shuffleEnabled);
  QVERIFY(snapshot.accountUid.isEmpty());
  QVERIFY(!snapshot.trackWave);
  QVERIFY(snapshot.seedTrackId.isEmpty());
  QVERIFY(snapshot.stationType.isEmpty());
  QVERIFY(snapshot.stationTag.isEmpty());
  QVERIFY(snapshot.stationTitle.isEmpty());
}

void PlaybackStateTest::rejectsUnsupportedVersion() {
  const QByteArray future = QByteArray(R"({
    "version": 99,
    "tracks": [{"id": "a", "title": "A"}]
  })");
  const QByteArray unknown = QByteArray(R"({
    "version": 0,
    "tracks": [{"id": "a", "title": "A"}]
  })");

  QVERIFY(!PlaybackState::deserialize(future).isValid());
  QVERIFY(!PlaybackState::deserialize(unknown).isValid());
}

QTEST_GUILESS_MAIN(PlaybackStateTest)

#include "tst_playback_state.moc"
