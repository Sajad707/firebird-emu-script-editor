#pragma once
#include <QDialog>
#include <QTemporaryDir>
#include <memory>

class QPlainTextEdit;
class QPushButton;
class QLabel;

// Script editor bound to one document on the emulated calculator
class ScriptEditor : public QDialog
{
    Q_OBJECT
public:
    ScriptEditor(const QString &calcPath, QWidget *parent);

private:
    void setScript();
    void checkSyntax();
    void downloaded(int progress);
    void uploaded(int progress);
    bool tns(const QStringList &args);
    static void downloadCb(int progress, void *self);
    static void uploadCb(int progress, void *self);

    QString calcPath, name, problem, timlp;
    std::unique_ptr<QTemporaryDir> tmp;
    QPlainTextEdit *edit;
    QPushButton *set;
    QLabel *status;
};
