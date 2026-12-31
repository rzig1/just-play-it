#pragma once
#include "Player.h"
#include <QAbstractListModel>

// One directory at a time, listed off the UI thread.
class Browser : public QAbstractListModel
{
    Q_OBJECT
    JPI_SINGLETON(Browser)
    Q_PROPERTY(QString folder READ folder WRITE setFolder NOTIFY folderChanged)
    Q_PROPERTY(QVariantList crumbs READ crumbs NOTIFY folderChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(int count READ count NOTIFY loadingChanged)
    Q_PROPERTY(int landing READ landing NOTIFY loadingChanged) // row to select after a listing
public:
    enum Role { PathRole = Qt::UserRole + 1, TitleRole, SubtitleRole, KindRole, DurationRole };
    struct Entry { QString path, name; int kind; qint64 size; };

    explicit Browser(Owned);
    int rowCount(const QModelIndex & = {}) const override { return int(m_entries.size()); }
    QVariant data(const QModelIndex &, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString folder() const { return m_folder; }
    void setFolder(const QString &);
    QVariantList crumbs() const;
    bool loading() const { return m_loading; }
    int count() const { return int(m_entries.size()); }
    int landing() const { return m_landing; }

    Q_INVOKABLE void up();
    Q_INVOKABLE void activate(int row);
    Q_INVOKABLE QStringList files() const; // playable files here, in order

signals:
    void folderChanged();
    void loadingChanged();

private:
    QList<Entry> m_entries;
    QString m_folder, m_cameFrom;
    bool m_loading = false;
    int m_landing = 0, m_generation = 0;
};
