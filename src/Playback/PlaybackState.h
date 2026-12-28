#pragma once

#include "../Models/Track.h"

#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QString>

namespace PlaybackState {

struct Snapshot {
  QList<Track> tracks;
  int currentIndex = -1;
  Track currentTrack;
  qint64 positionMs = 0;
  QString sourceTitle;
  QString sourceType;
  QString sourceId;
  int repeatMode = 0;
  bool shuffleEnabled = false;
  QString accountUid;
  bool trackWave = false;
  QString seedTrackId;
  QString stationType;
  QString stationTag;
  QString stationTitle;

  bool isValid() const {
    return !currentTrack.id.isEmpty() || !tracks.isEmpty();
  }
};

QJsonObject trackToJson(const Track &track);
Track trackFromJson(const QJsonObject &object);

QByteArray serialize(const QList<Track> &tracks, int currentIndex, const Track &currentTrack,
                     qint64 positionMs, const QString &sourceTitle = {},
                     const QString &sourceType = {}, const QString &sourceId = {},
                     int repeatMode = 0, bool shuffleEnabled = false,
                     const QString &accountUid = {}, bool trackWave = false,
                     const QString &seedTrackId = {}, const QString &stationType = {},
                     const QString &stationTag = {}, const QString &stationTitle = {});

Snapshot deserialize(const QByteArray &data);

} // namespace PlaybackState
