#pragma once
#include <QObject>
#include <QTemporaryDir>
#include <QUrl>
#include <QVariantList>
#include <memory>

// File transfer and Lua script editing for the QML (mobile) interface
class DocTool : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString folder READ folder NOTIFY filesChanged)
    Q_PROPERTY(QVariantList files READ files NOTIFY filesChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY statusChanged)
public:
    QString folder() const { return m_folder; }
    QVariantList files() const { return m_files; }
    QString status() const { return m_status; }
    bool busy() const { return m_busy; }

    Q_INVOKABLE void list(const QString &folder);
    Q_INVOKABLE void send(const QUrl &source);
    Q_INVOKABLE void download(const QString &path, const QUrl &target);
    Q_INVOKABLE void remove(const QString &path, bool isDir);
    Q_INVOKABLE void openScript(const QString &path);
    // Returns false if the page is not empty and replace is not set
    Q_INVOKABLE bool setScript(const QString &code, bool replace);
    Q_INVOKABLE QString readLua(const QUrl &source);
    Q_INVOKABLE void checkSyntax(const QString &code);

signals:
    void filesChanged();
    void statusChanged();
    void scriptOpened(const QString &path, const QString &code);

private:
    void report(const QString &status, bool busy = false);
    void finished(int progress);
    bool run(const QString &name, const QStringList &args, const QByteArray &input = QByteArray());
    static void progressCb(int progress, void *self);
    static void dirCb(struct usblink_file *f, bool isError, void *self);

    enum Action { None, Send, Download, Remove, Open, Set } m_action = None;
    QString m_folder, m_status, m_path, m_timlp, m_problem;
    QVariantList m_files, m_listing;
    QUrl m_target;
    bool m_busy = false;
    std::unique_ptr<QTemporaryDir> m_tmp;
};
