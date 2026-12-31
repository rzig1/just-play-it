#pragma once
#include "Player.h"
#include <QAbstractListModel>
#include <QHash>

struct MediaEntry {
    QString path;
    MediaMeta meta;
    qint64 stamp = 0; // mtime, to skip unchanged files on rescan
    int kind = 0;     // Paths::Kind
};

// Index of the media folders, cached on disk and refreshed in the background.
class Library : public QAbstractListModel
{
    Q_OBJECT
    JPI_SINGLETON(Library)
    Q_PROPERTY(QString kind READ kind WRITE setKind NOTIFY filterChanged)
    Q_PROPERTY(QString filter READ filter WRITE setFilter NOTIFY filterChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(bool scanning READ scanning NOTIFY scanningChanged)
    Q_PROPERTY(QStringList roots READ roots NOTIFY rootsChanged)
public:
    enum Role { PathRole = Qt::UserRole + 1, TitleRole, SubtitleRole, KindRole, DurationRole };

    explicit Library(Owned);
    ~Library() override;
    int rowCount(const QModelIndex & = {}) const override { return int(m_shown.size()); }
    QVariant data(const QModelIndex &, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString kind() const { return m_kind; }
    QString filter() const { return m_filter; }
    int count() const { return int(m_shown.size()); }
    bool scanning() const { return m_scanning; }
    QStringList roots() const { return m_roots; }
    void setKind(const QString &);
    void setFilter(const QString &);

    const QList<MediaEntry> &entries() const { return m_entries; }
    const QStringList &folders() const { return m_folders; }
    const MediaMeta *meta(const QString &path) const;

    Q_INVOKABLE void rescan();
    Q_INVOKABLE void addRoot(const QString &folder);
    Q_INVOKABLE void removeRoot(const QString &folder);
    Q_INVOKABLE QStringList paths() const; // everything currently listed, in order
    Q_INVOKABLE QString pathAt(int row) const;

signals:
    void filterChanged();
    void countChanged();
    void scanningChanged();
    void rootsChanged();
    void indexed();

private:
    void adopt(QList<MediaEntry> entries);
    void rebuild();
    void setRoots(const QStringList &);
    void loadCache();

    QList<MediaEntry> m_entries;
    QHash<QString, qsizetype> m_byPath;
    QStringList m_folders, m_roots;
    QList<qsizetype> m_shown;
    QString m_kind = "audio", m_filter;
    bool m_scanning = false, m_again = false;
    std::shared_ptr<std::atomic_bool> m_cancel = std::make_shared<std::atomic_bool>(false);
};
