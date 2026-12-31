#pragma once
#include "Player.h"
#include <QAbstractListModel>

// Saved network streams, kept as plain JSON in ~/.config/just-play-it/streams.json.
class Streams : public QAbstractListModel
{
    Q_OBJECT
    JPI_SINGLETON(Streams)
    Q_PROPERTY(int count READ count NOTIFY changed)
public:
    enum Role { PathRole = Qt::UserRole + 1, TitleRole, SubtitleRole, KindRole, DurationRole };
    struct Entry { QString name, url; };

    explicit Streams(Owned);
    int rowCount(const QModelIndex & = {}) const override { return int(m_entries.size()); }
    QVariant data(const QModelIndex &, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    int count() const { return int(m_entries.size()); }
    const QList<Entry> &entries() const { return m_entries; }

    Q_INVOKABLE bool valid(const QString &url) const;
    Q_INVOKABLE bool add(const QString &name, const QString &url);
    Q_INVOKABLE void remove(int row);
    Q_INVOKABLE void play(int row);

signals:
    void changed();

private:
    void save() const;
    QList<Entry> m_entries;
};
