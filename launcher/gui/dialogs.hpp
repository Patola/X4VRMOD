// SPDX-License-Identifier: GPL-3.0-or-later WITH x4vrmod-linking-exception
//
// dialogs.hpp -- the window's dialogs. Uninstall is the one with a rule of its own:
// the player's VR settings go only if asked, and it says that can't be undone.
#pragma once

#include <QComboBox>
#include <QDialog>
#include <QPointer>
#include <QString>

#include <vector>

#include "x4vr_launcher.hpp"

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QTextBrowser;
class QThread;

namespace x4vr::launcher::gui {

class HelpWindow : public QDialog {
public:
    HelpWindow(const std::string &helpDir, QWidget *parent);
    void show(const QString &anchor);

private:
    QTextBrowser *m_view;
    bool m_loaded = false;
};

class UninstallDialog : public QDialog {
public:
    // `withSettings` is the same plan with the player's VR settings in it.
    UninstallDialog(const UninstallPlan &withSettings, QWidget *parent);
    bool alsoSettings() const;

private:
    QCheckBox *m_also;
};

class LaunchOptionsDialog : public QDialog {
public:
    LaunchOptionsDialog(const QString &steamLine, const QString &terminalLine,
                        const std::string &helpDir, QWidget *parent);
};

// Makes the report on a worker thread, because asking the VR runtime can take seconds,
// then offers the files and a new GitHub issue. Nothing goes anywhere by itself.
class ReportDialog : public QDialog {
public:
    ReportDialog(const std::string &home, const std::string &game, QWidget *parent);
    ~ReportDialog() override;
    void create();
    bool hasResult() const { return m_hasResult; }
    const ReportResult &result() const { return m_result; }

private:
    std::string m_home, m_game;
    QComboBox *m_session;
    QPlainTextEdit *m_note;
    QPushButton *m_create, *m_files, *m_issue;
    QLabel *m_outcome;
    QPointer<QThread> m_worker;
    ReportResult m_result;
    bool m_hasResult = false;
};

class AdvancedDialog : public QDialog {
public:
    // `headset`: the system name the VR runtime last gave, or ""; `fields`: what earlier
    // sessions' headsets showed (past_fields), for what the field of view is when it's off.
    // `fit_margin`: how far past the headset's field X4's is fitted (kReprojectMarginDeg where
    // the mod turns each picture itself), as `x4vrmod run` will.
    AdvancedDialog(const Profile &profile, QWidget *parent, const std::string &headset = "",
                   const std::vector<HeadsetField> &fields = {},
                   double fit_margin = kFitMarginDeg);
    // Applies to `p`, returning "" or what was wrong; `p` is unchanged on an error.
    QString apply(Profile &p) const;

private:
    QDoubleSpinBox *m_fov;
    QCheckBox *m_fovSet;
    double m_fovAuto = kDefaultFov;
    QPlainTextEdit *m_env;
    // The choices above the field, one per variable in its table (dialogs.cpp,
    // kChoices): each writes or removes its line there.
    std::vector<QComboBox *> m_choices;
    bool m_syncing = false;
    void choiceChanged(size_t i, int at);
    void syncChoices();
};

} // namespace x4vr::launcher::gui
