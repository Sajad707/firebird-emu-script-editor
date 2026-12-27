#include "doctool.h"
#include "luaxml.h"
#include "core/usblink_queue.h"
#include "core/os/os.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QProcess>
#include <QStandardPaths>
#include <QUuid>

static QString localPath(const QUrl &url)
{
    // Android content URLs are understood by fopen_utf8
    return url.scheme() == QStringLiteral("content") ? url.toString(QUrl::FullyEncoded) : url.toLocalFile();
}

// QFile does not know content URLs, fopen_utf8 does
static bool readFile(const QString &path, QByteArray &data)
{
    FILE *f = fopen_utf8(path.toUtf8().constData(), "rb");
    if(!f)
        return false;
    char buffer[4096];
    size_t n;
    data.clear();
    while((n = fread(buffer, 1, sizeof(buffer), f)) > 0)
        data.append(buffer, int(n));
    const bool ok = !ferror(f);
    fclose(f);
    return ok;
}

static bool writeFile(const QString &path, const QByteArray &data)
{
    FILE *f = fopen_utf8(path.toUtf8().constData(), "wb");
    if(!f)
        return false;
    const bool ok = fwrite(data.constData(), 1, size_t(data.size()), f) == size_t(data.size());
    return fclose(f) == 0 && ok;
}

void DocTool::report(const QString &status, bool busy)
{
    m_status = status;
    m_busy = busy;
    emit statusChanged();
}

// Called on the emulator thread: hop to the GUI thread
void DocTool::progressCb(int progress, void *self)
{
    auto *d = static_cast<DocTool*>(self);
    if(progress < 0 || progress == 100)
        QMetaObject::invokeMethod(d, [d, progress] { d->finished(progress); }, Qt::QueuedConnection);
}

void DocTool::dirCb(struct usblink_file *f, bool isError, void *self)
{
    auto *d = static_cast<DocTool*>(self);
    if(f && !isError)
    {
        // The name is only valid during this call
        const QVariantMap entry {{QStringLiteral("name"), QString::fromUtf8(f->filename)},
                                 {QStringLiteral("isDir"), f->is_dir},
                                 {QStringLiteral("size"), f->size}};
        QMetaObject::invokeMethod(d, [d, entry] { d->m_listing.append(entry); }, Qt::QueuedConnection);
        return;
    }
    QMetaObject::invokeMethod(d, [d, isError] {
        d->m_files = d->m_listing;
        emit d->filesChanged();
        d->report(isError ? tr("Could not read the folder. Is the calculator running?") : QString());
    }, Qt::QueuedConnection);
}

void DocTool::list(const QString &folder)
{
    m_folder = folder;
    m_listing.clear();
    m_files.clear();
    emit filesChanged();
    report(tr("Reading..."), true);
    usblink_queue_dirlist(folder.toStdString(), dirCb, this);
}

void DocTool::send(const QUrl &source)
{
    // Android URLs look like .../document/primary%3AFolder%2FName.tns
    const QString path = localPath(source);
    QString name = QUrl::fromPercentEncoding(path.toUtf8());
    name = name.mid(qMax(name.lastIndexOf(QLatin1Char('/')), name.lastIndexOf(QLatin1Char(':'))) + 1);
    if(!name.endsWith(QStringLiteral(".tns"), Qt::CaseInsensitive))
    {
        report(tr("Choose a .tns file from a folder of the storage, not from Recent or Downloads."));
        return;
    }

    // Copy first, so that the document keeps its name
    QByteArray data;
    m_tmp.reset(new QTemporaryDir);
    if(!readFile(path, data) || !writeFile(m_tmp->filePath(name), data))
    {
        report(tr("Could not read the file."));
        return;
    }
    m_action = Send;
    report(tr("Sending..."), true);
    usblink_queue_put_file(m_tmp->filePath(name).toStdString(), m_folder.toStdString(), progressCb, this);
}

void DocTool::download(const QString &path, const QUrl &target)
{
    m_target = target;
    m_path = path;
    m_tmp.reset(new QTemporaryDir);
    m_action = Download;
    report(tr("Downloading..."), true);
    usblink_queue_download(path.toStdString(), m_tmp->filePath(QStringLiteral("download")).toStdString(), progressCb, this);
}

void DocTool::remove(const QString &path, bool isDir)
{
    m_action = Remove;
    report(tr("Deleting..."), true);
    usblink_queue_delete(path.toStdString(), isDir, progressCb, this);
}

void DocTool::openScript(const QString &path)
{
    m_path = path;
    m_problem.clear();
    m_tmp.reset(new QTemporaryDir);
    m_action = Open;
    report(tr("Reading document..."), true);
    usblink_queue_download(path.toStdString(), m_tmp->filePath(path.section(QLatin1Char('/'), -1)).toStdString(), progressCb, this);
}

bool DocTool::run(const QString &name, const QStringList &args, const QByteArray &input)
{
#ifdef Q_OS_ANDROID
    // Android only executes files that are in the native library directory
    const QString tool = QCoreApplication::applicationDirPath() + QStringLiteral("/lib") + name + QStringLiteral(".so");
#else
    QString tool = qEnvironmentVariable((QStringLiteral("FIREBIRD_") + name.toUpper()).toLatin1().constData());
    if(tool.isEmpty())
        tool = QStandardPaths::findExecutable(name, {QCoreApplication::applicationDirPath()});
    if(tool.isEmpty())
        tool = name;
#endif
    QProcess p;
    p.start(tool, args);
    if(p.waitForStarted())
    {
        p.write(input);
        p.closeWriteChannel();
        if(p.waitForFinished(30000) && p.exitStatus() == QProcess::NormalExit && p.exitCode() == 0)
            return true;
    }
    const QString error = QString::fromUtf8(p.readAllStandardError());
    report(error.isEmpty() ? tr("%1 failed: %2").arg(name, p.errorString()) : error);
    return false;
}

void DocTool::finished(int progress)
{
    const Action action = m_action;
    m_action = None;
    if(progress < 0)
    {
        report(tr("The transfer failed."));
        return;
    }

    if(action == Send || action == Remove)
        list(m_folder);
    else if(action == Set)
        report(tr("Sent. Open the document on the calculator again to run it."));
    else if(action == Download)
    {
        QByteArray data;
        const bool ok = readFile(m_tmp->filePath(QStringLiteral("download")), data) && writeFile(localPath(m_target), data);
        report(ok ? tr("Saved.") : tr("Could not save the file."));
    }
    else if(action == Open)
    {
        const QString name = m_path.section(QLatin1Char('/'), -1);
        const QString file = m_tmp->filePath(name);
        QByteArray data;
        if(!readFile(file, data))
            return report(tr("Could not read the document."));

        // Keep the original, in case the new document is rejected
        const QString backups = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QDir().mkpath(backups);
        if(!writeFile(backups + QDateTime::currentDateTime().toString(QStringLiteral("/yyyyMMdd-HHmmss-")) + name, data))
            return report(tr("Could not create a backup."));

        m_timlp = QString::fromLatin1(data.mid(6, 4)); // Header: *TIMLPxxxx
        if(!run(QStringLiteral("tns"), {QStringLiteral("unpack"), file, m_tmp->filePath(QStringLiteral("doc"))}))
            return;

        const QDir doc(m_tmp->filePath(QStringLiteral("doc")));
        QString code;
        m_problem = doc.filePath(QStringLiteral("Problem1.xml"));
        for(const QString &problem : doc.entryList({QStringLiteral("Problem*.xml")}))
        {
            QByteArray xml;
            int from, to;
            readFile(doc.filePath(problem), xml);
            if(luaRange(QString::fromUtf8(xml), from, to))
            {
                m_problem = doc.filePath(problem);
                code = luaRead(QString::fromUtf8(xml));
                break;
            }
        }
        report(tr("Ready."));
        emit scriptOpened(m_path, code);
    }
}

bool DocTool::setScript(const QString &code, bool replace)
{
    QByteArray data;
    if(m_busy || m_problem.isEmpty() || !readFile(m_problem, data))
    {
        report(tr("No document is open."), m_busy);
        return true;
    }

    QString xml = QString::fromUtf8(data);
    if(!luaWrite(xml, code))
    {
        // An empty page holds an empty Scratchpad: anything else is user content
        if(!replace && !xml.contains(QStringLiteral("type=\"TI.Scratchpad\"")))
            return false;
        if(!luaInsert(xml, QUuid::createUuid().toString(QUuid::Id128).toUpper()) || !luaWrite(xml, code))
        {
            report(tr("Could not insert a script into this document."));
            return true;
        }
    }

    const QString name = m_path.section(QLatin1Char('/'), -1);
    QDir().mkpath(m_tmp->filePath(QStringLiteral("out")));
    const QString out = m_tmp->filePath(QStringLiteral("out/") + name);
    if(!writeFile(m_problem, xml.toUtf8()))
        report(tr("Could not write the temporary file."));
    else if(run(QStringLiteral("tns"), {QStringLiteral("pack-xml"), m_tmp->filePath(QStringLiteral("doc")), out,
                                        QStringLiteral("--timlp"), m_timlp, QStringLiteral("--force")}))
    {
        m_action = Set;
        report(tr("Sending..."), true);
        usblink_queue_put_file(out.toStdString(), m_path.section(QLatin1Char('/'), 0, -2).toStdString(), progressCb, this);
    }
    return true;
}

QString DocTool::readLua(const QUrl &source)
{
    QByteArray data;
    if(!readFile(localPath(source), data) || data.size() > 1024 * 1024)
    {
        report(tr("Could not read the Lua file."));
        return QString();
    }
    report(tr("Lua file loaded. Press Set Script to put it into the document."));
    return QString::fromUtf8(data);
}

void DocTool::checkSyntax(const QString &code)
{
    if(run(QStringLiteral("luac"), {QStringLiteral("-p"), QStringLiteral("-")}, code.toUtf8()))
        report(tr("Syntax OK"));
}
