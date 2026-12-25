#include "scripteditor.h"
#include "luaxml.h"
#include "core/usblink_queue.h"

#include <QtWidgets>

static QByteArray readAll(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

ScriptEditor::ScriptEditor(const QString &path, QWidget *parent)
    : QDialog(parent), calcPath(path), name(path.section(QLatin1Char('/'), -1)), tmp(new QTemporaryDir)
{
    setWindowTitle(tr("Script Editor - %1").arg(path));
    resize(640, 480);

    auto *layout = new QVBoxLayout(this);
    auto *bar = new QHBoxLayout;
    auto *check = new QPushButton(tr("Check Syntax"), this);
    set = new QPushButton(tr("Set Script (Ctrl+S)"), this);
    set->setShortcut(QKeySequence::Save);
    set->setEnabled(false);
    bar->addWidget(check);
    bar->addWidget(set);
    bar->addStretch();
    edit = new QPlainTextEdit(this);
    edit->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    edit->setLineWrapMode(QPlainTextEdit::NoWrap);
    status = new QLabel(tr("Reading document from calculator..."), this);
    status->setWordWrap(true);
    layout->addLayout(bar);
    layout->addWidget(edit);
    layout->addWidget(status);

    connect(set, &QPushButton::clicked, this, [this] { setScript(); });
    connect(check, &QPushButton::clicked, this, [this] { checkSyntax(); });

    usblink_queue_download(calcPath.toStdString(), tmp->filePath(name).toStdString(), downloadCb, this);
}

// Called on the emulator thread: hop to the GUI thread
void ScriptEditor::downloadCb(int progress, void *self)
{
    auto *e = static_cast<ScriptEditor*>(self);
    if(progress < 0 || progress == 100)
        QMetaObject::invokeMethod(e, [e, progress] { e->downloaded(progress); }, Qt::QueuedConnection);
}

void ScriptEditor::uploadCb(int progress, void *self)
{
    auto *e = static_cast<ScriptEditor*>(self);
    if(progress < 0 || progress == 100)
        QMetaObject::invokeMethod(e, [e, progress] { e->uploaded(progress); }, Qt::QueuedConnection);
}

bool ScriptEditor::tns(const QStringList &args)
{
    QProcess p;
    // FIREBIRD_TNS, else the tns tool next to the emulator, else the one in PATH
    QString tool = qEnvironmentVariable("FIREBIRD_TNS");
    if(tool.isEmpty())
        tool = QStandardPaths::findExecutable(QStringLiteral("tns"), {QCoreApplication::applicationDirPath()});
    if(tool.isEmpty())
        tool = QStringLiteral("tns");
    p.start(tool, args);
    if(p.waitForFinished(15000) && p.exitStatus() == QProcess::NormalExit && p.exitCode() == 0)
        return true;

    status->setText(tr("tns tool failed: %1").arg(p.errorString() + QLatin1Char(' ')
                    + QString::fromUtf8(p.readAllStandardError())));
    return false;
}

void ScriptEditor::downloaded(int progress)
{
    if(progress < 0) {
        status->setText(tr("Could not read the document."));
        return;
    }

    // Keep the original, in case the new document is rejected
    QString backupDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(backupDir);
    QString backup = backupDir + QLatin1Char('/') + QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss-")) + name;
    if(!QFile::copy(tmp->filePath(name), backup)) {
        status->setText(tr("Could not create a backup."));
        return;
    }

    // Header: *TIMLPxxxx
    timlp = QString::fromLatin1(readAll(tmp->filePath(name)).mid(6, 4));

    if(!tns({QStringLiteral("unpack"), tmp->filePath(name), tmp->filePath(QStringLiteral("doc"))}))
        return;

    QDir doc(tmp->filePath(QStringLiteral("doc")));
    problem = doc.filePath(QStringLiteral("Problem1.xml"));
    for(const QString &file : doc.entryList({QStringLiteral("Problem*.xml")})) {
        QString xml = QString::fromUtf8(readAll(doc.filePath(file)));
        int from, to;
        if(luaRange(xml, from, to)) {
            problem = doc.filePath(file);
            edit->setPlainText(luaRead(xml));
            break;
        }
    }

    set->setEnabled(true);
    status->setText(tr("Ready. Backup: %1").arg(backup));
}

void ScriptEditor::checkSyntax()
{
    QProcess p;
    p.start(QStringLiteral("luac"), {QStringLiteral("-p"), QStringLiteral("-")});
    if(!p.waitForStarted()) {
        status->setText(tr("luac is not installed."));
        return;
    }
    p.write(edit->toPlainText().toUtf8());
    p.closeWriteChannel();
    p.waitForFinished();
    status->setText(p.exitCode() == 0 ? tr("Syntax OK") : QString::fromUtf8(p.readAllStandardError()));
}

void ScriptEditor::setScript()
{
    QString xml = QString::fromUtf8(readAll(problem));

    if(!luaWrite(xml, edit->toPlainText())) {
        // No script yet. An empty page holds an empty Scratchpad: anything else is user content.
        if(!xml.contains(QStringLiteral("type=\"TI.Scratchpad\""))
                && QMessageBox::question(this, windowTitle(), tr("This page is not empty. Inserting a script replaces its first application. Continue?")) != QMessageBox::Yes)
            return;

        const QString guid = QUuid::createUuid().toString(QUuid::Id128).toUpper();
        if(!luaInsert(xml, guid) || !luaWrite(xml, edit->toPlainText())) {
            status->setText(tr("Could not insert a script into this document."));
            return;
        }
    }

    QFile f(problem);
    QByteArray data = xml.toUtf8();
    if(!f.open(QIODevice::WriteOnly) || f.write(data) != data.size()) {
        status->setText(tr("Could not write the temporary file."));
        return;
    }
    f.close();

    // Same file name, so it replaces the same document
    QDir().mkpath(tmp->filePath(QStringLiteral("out")));
    QString out = tmp->filePath(QStringLiteral("out/") + name);
    if(!tns({QStringLiteral("pack-xml"), tmp->filePath(QStringLiteral("doc")), out,
             QStringLiteral("--timlp"), timlp, QStringLiteral("--force")}))
        return;

    set->setEnabled(false);
    status->setText(tr("Sending..."));
    usblink_queue_put_file(out.toStdString(), calcPath.section(QLatin1Char('/'), 0, -2).toStdString(), uploadCb, this);
}

void ScriptEditor::uploaded(int progress)
{
    set->setEnabled(true);
    status->setText(progress == 100 ? tr("Sent. Close and reopen the document on the calculator to run it.")
                                    : tr("Sending failed."));
}
