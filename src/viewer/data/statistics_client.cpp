// SPDX-License-Identifier: MIT

#include "viewer/data/statistics_client.h"

#include <utility>

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusError>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusPendingCallWatcher>
#include <QList>
#include <QVariant>

#include "common/dbus_protocol.h"

namespace inputcounter {

QDBusArgument &operator<<(QDBusArgument &argument, const TimeRange &range) {
  argument.beginStructure();
  argument << static_cast<qlonglong>(range.start)
           << static_cast<qlonglong>(range.end);
  argument.endStructure();
  return argument;
}

const QDBusArgument &operator>>(const QDBusArgument &argument,
                                TimeRange &range) {
  qlonglong start = 0;
  qlonglong end = 0;
  argument.beginStructure();
  argument >> start >> end;
  argument.endStructure();
  range = {start, end};
  return argument;
}

const QDBusArgument &operator>>(const QDBusArgument &argument,
                                InputCounts &counts) {
  qulonglong chars = 0;
  qulonglong keys = 0;
  argument.beginStructure();
  argument >> chars >> keys;
  argument.endStructure();
  counts = {chars, keys};
  return argument;
}

namespace {

constexpr int kTimeoutMilliseconds = 3000;

template <typename Result, typename Decode>
void callAsync(StatisticsClient &client, const char *method,
               const QVariantList &arguments,
               std::function<void(Result)> callback, Decode decode) {
  auto message = QDBusMessage::createMethodCall(
      QString::fromLatin1(dbus::kService), QString::fromLatin1(dbus::kPath),
      QString::fromLatin1(dbus::kInterface), QString::fromLatin1(method));
  message.setArguments(arguments);

  auto *watcher = new QDBusPendingCallWatcher(
      QDBusConnection::sessionBus().asyncCall(message, kTimeoutMilliseconds),
      &client);
  QObject::connect(
      watcher, &QDBusPendingCallWatcher::finished, &client,
      [callback = std::move(callback), decode](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        const auto reply = call->reply();
        if (reply.type() == QDBusMessage::ErrorMessage) {
          callback(reply.errorMessage());
          return;
        }
        callback(decode(reply.arguments()));
      });
}

std::monostate ignoreReply(const QVariantList &) { return {}; }

}

StatisticsClient::StatisticsClient(QObject *parent) : QObject(parent) {
  qDBusRegisterMetaType<TimeRange>();
  qDBusRegisterMetaType<QList<TimeRange>>();
}

void StatisticsClient::getSummary(const SummaryQuery &summary,
                                  std::function<void(SummaryResult)> callback) {
  callAsync(*this, "GetSummary",
            {static_cast<qlonglong>(summary.todayStart),
             static_cast<qlonglong>(summary.last24HoursStart),
             static_cast<qlonglong>(summary.last7DaysStart)},
            std::move(callback), [](const QVariantList &values) {
              return StatisticsSummary{
                  values[0].toULongLong(), values[1].toULongLong(),
                  values[2].toULongLong(), values[3].toULongLong(),
                  values[4].toBool(),      values[5].toLongLong(),
              };
            });
}

void StatisticsClient::getBucketCounts(
    const QList<TimeRange> &ranges,
    std::function<void(BucketResult)> callback) {
  callAsync(*this, "GetBucketCounts", {QVariant::fromValue(ranges)},
            std::move(callback), [](const QVariantList &values) {
              return qdbus_cast<QList<InputCounts>>(values[0]);
            });
}

void StatisticsClient::reset(std::function<void(ActionResult)> callback) {
  callAsync(*this, "Reset", {}, std::move(callback), ignoreReply);
}

void StatisticsClient::getGames(std::function<void(GamesResult)> callback) {
  callAsync(*this, "GetGames", {}, std::move(callback),
            [](const QVariantList &values) {
              GameRecords games;
              const auto argument = values[0].value<QDBusArgument>();
              argument.beginArray();
              while (!argument.atEnd()) {
                QString id;
                QString name;
                bool isGame = false;
                argument.beginStructure();
                argument >> id >> name >> isGame;
                argument.endStructure();
                games.insert_or_assign(id.toStdString(),
                                       GameRecord{name.toStdString(), isGame});
              }
              argument.endArray();
              return games;
            });
}

void StatisticsClient::setGame(const QString &id, bool isGame,
                               std::function<void(ActionResult)> callback) {
  callAsync(*this, "SetGame", {id, isGame}, std::move(callback), ignoreReply);
}

void StatisticsClient::removeGame(const QString &id,
                                  std::function<void(ActionResult)> callback) {
  callAsync(*this, "RemoveGame", {id}, std::move(callback), ignoreReply);
}

}
