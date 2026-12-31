#pragma once
#include "Player.h"
#include <QAbstractListModel>

// Results for the Ctrl+K palette: commands, media, folders, playlists, queue entries and streams.
class Finder : public QAbstractListModel
{
    Q_OBJECT
    JPI_SINGLETON(Finder)
    Q_PROPERTY(QString query READ query WRITE setQuery NOTIFY queryChanged)
    Q_PROPERTY(int count READ count NOTIFY queryChanged)
    Q_PROPERTY(QVariantList commands MEMBER m_commands WRITE setCommands NOTIFY commandsChanged)
public:
    enum Role { PathRole = Qt::UserRole + 1, TitleRole, SubtitleRole, KindRole, IndexRole };
    struct Item {
        QString kind, title, subtitle, path;
        int index = -1; // command, queue or stream position
        QString key;    // folded text to match against
        int score = 0;
    };

    explicit Finder(Owned);
    int rowCount(const QModelIndex & = {}) const override { return int(m_results.size()); }
    QVariant data(const QModelIndex &, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    int count() const { return int(m_results.size()); }
    QString query() const { return m_query; }
    void setQuery(const QString &);
    void setCommands(const QVariantList &);
    Q_INVOKABLE QVariantMap at(int row) const;
    Q_INVOKABLE void refresh(); // rebuild the haystack when the palette opens

signals:
    void queryChanged();
    void commandsChanged();

private:
    void search();
    QList<Item> m_pool, m_results;
    QString m_query;
    QVariantList m_commands;
};
