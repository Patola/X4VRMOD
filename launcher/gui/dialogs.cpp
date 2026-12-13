// SPDX-License-Identifier: GPL-3.0-or-later WITH x4vrmod-linking-exception
#include "dialogs.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTextBrowser>
#include <QThread>
#include <QUrl>
#include <QVBoxLayout>

#include <iterator>

#include "i18n.hpp"

namespace x4vr::launcher::gui {

static QString q(const std::string &s) { return QString::fromStdString(s); }

// ---------------------------------------------------------------------- help
HelpWindow::HelpWindow(const std::string &helpDir, QWidget *parent)
    : QDialog(parent), m_view(new QTextBrowser(this)) {
    setWindowTitle(qtr("X4 VR Mod help"));
    resize(760, 640);
    auto *box = new QVBoxLayout(this);
    box->setContentsMargins(0, 0, 0, 0);
    box->addWidget(m_view);
    m_view->setOpenExternalLinks(true);
    // help/<language>/index.html when there's one, with its own pictures if it has
    // any; what it doesn't have comes from help/, in English.
    m_view->setSearchPaths({q(helpDir + "/" + current_language()), q(helpDir)});
    if (QFile::exists(q(helpDir) + "/index.html")) {
        m_view->setSource(QUrl("index.html"));
        m_loaded = true;
    } else {
        m_view->setPlainText(qtr("Help isn't installed with this copy of the mod."));
    }
}

void HelpWindow::show(const QString &anchor) {
    QDialog::show();
    raise();
    activateWindow();
    if (m_loaded && !anchor.isEmpty())
        m_view->scrollToAnchor(anchor);
}

// ----------------------------------------------------------------- uninstall
static QString listed(const std::vector<std::string> &paths) {
    QStringList l;
    for (const std::string &p : paths)
        l << q(p);
    return l.join('\n');
}

static QPlainTextEdit *pathList(const QString &text, QWidget *parent) {
    auto *e = new QPlainTextEdit(text, parent);
    e->setReadOnly(true);
    e->setLineWrapMode(QPlainTextEdit::NoWrap);
    e->setFixedHeight(96);
    return e;
}

UninstallDialog::UninstallDialog(const UninstallPlan &plan, QWidget *parent)
    : QDialog(parent), m_also(new QCheckBox(qtr("Also delete my VR settings"), this)) {
    setWindowTitle(qtr("Uninstall the mod"));
    setMinimumWidth(620);
    auto *box = new QVBoxLayout(this);
    box->addWidget(new QLabel(qtr("This removes:"), this));
    auto *mod = pathList(plan.mod.empty() ? qtr("Nothing of the mod's is installed.") : listed(plan.mod),
                         this);
    mod->setObjectName("mod-list");
    box->addWidget(mod);
    if (!plan.note.empty())
        box->addWidget(new QLabel(q(plan.note), this));
    auto *safe = new QLabel(qtr("X4's saves and its own settings are never touched."), this);
    box->addWidget(safe);

    box->addSpacing(8);
    m_also->setObjectName("also-settings");
    m_also->setChecked(false);
    box->addWidget(m_also);
    auto *warn = new QLabel(qtr("<b>This can't be undone.</b> Your resolution and upscaler "
                                "choices, and what you changed in X4 while in VR, are deleted:"),
                            this);
    warn->setWordWrap(true);
    warn->setObjectName("settings-warning");
    auto *settings = pathList(plan.settings.empty() ? qtr("No VR settings were found.")
                                                    : listed(plan.settings),
                              this);
    settings->setObjectName("settings-list");
    box->addWidget(warn);
    box->addWidget(settings);
    warn->hide();
    settings->hide();
    connect(m_also, &QCheckBox::toggled, this, [this, warn, settings](bool on) {
        warn->setVisible(on);
        settings->setVisible(on);
        adjustSize();
    });

    auto *buttons = new QDialogButtonBox(this);
    auto *cancel = buttons->addButton(QDialogButtonBox::Cancel);
    auto *go = buttons->addButton(qtr("Uninstall"), QDialogButtonBox::DestructiveRole);
    go->setObjectName("uninstall");
    go->setAutoDefault(false);
    cancel->setDefault(true);
    connect(go, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    box->addWidget(buttons);
}

bool UninstallDialog::alsoSettings() const { return m_also->isChecked(); }

// ------------------------------------------------------------- launch options
static QWidget *copyLine(const QString &line, const QString &name, QWidget *parent) {
    auto *row = new QWidget(parent);
    auto *h = new QHBoxLayout(row);
    h->setContentsMargins(0, 0, 0, 0);
    auto *edit = new QLineEdit(line, row);
    edit->setObjectName(name);
    edit->setReadOnly(true);
    auto *copy = new QPushButton(qtr("Copy"), row);
    QObject::connect(copy, &QPushButton::clicked, row, [edit, copy] {
        QApplication::clipboard()->setText(edit->text());
        copy->setText(qtr("Copied"));
    });
    h->addWidget(edit, 1);
    h->addWidget(copy);
    return row;
}

LaunchOptionsDialog::LaunchOptionsDialog(const QString &steamLine, const QString &terminalLine,
                                         const std::string &helpDir, QWidget *parent)
    : QDialog(parent) {
    setWindowTitle(qtr("Launch options"));
    setMinimumWidth(680);
    auto *box = new QVBoxLayout(this);
    auto *why = new QLabel(qtr("The Play button is one way to start the game. These are the "
                               "others. All of them run the mod the same way, with your settings "
                               "from this window."),
                           this);
    why->setWordWrap(true);
    box->addWidget(why);
    box->addSpacing(6);
    box->addWidget(new QLabel(qtr("<b>From Steam:</b> X4's launch options"), this));
    box->addWidget(copyLine(steamLine, "steam-line", this));
    QPixmap pic(q(helpDir) + "/steam-launch-options.png");
    if (!pic.isNull()) {
        auto *l = new QLabel(this);
        const qreal r = devicePixelRatioF();
        QPixmap s = pic.scaledToWidth(int(640 * r), Qt::SmoothTransformation);
        s.setDevicePixelRatio(r);
        l->setPixmap(s);
        box->addWidget(l);
    }
    auto *clear = new QLabel(qtr("Steam replaces %command% with its own command for X4, and the "
                                 "mod starts X4 with that. With the line set, Steam always starts "
                                 "X4 in VR. Clear it to play flat again."),
                             this);
    clear->setWordWrap(true);
    box->addWidget(clear);
    box->addSpacing(6);
    box->addWidget(new QLabel(qtr("<b>From a terminal:</b>"), this));
    box->addWidget(copyLine(terminalLine, "terminal-line", this));
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    box->addWidget(buttons);
}

// ----------------------------------------------------------------- bug reports
// Selected in the file manager, ready to drag, or else its folder opened.
static void showFile(const std::string &path) {
    QDBusMessage call = QDBusMessage::createMethodCall(
        "org.freedesktop.FileManager1", "/org/freedesktop/FileManager1",
        "org.freedesktop.FileManager1", "ShowItems");
    call << QStringList{QUrl::fromLocalFile(q(path)).toString()} << QString();
    const QDBusMessage reply = QDBusConnection::sessionBus().call(call, QDBus::Block, 3000);
    if (reply.type() != QDBusMessage::ReplyMessage)
        open_outside(QUrl::fromLocalFile(q(dir_name(path))));
}

ReportDialog::ReportDialog(const std::string &home, const std::string &game, QWidget *parent)
    : QDialog(parent), m_home(home), m_game(game), m_session(new QComboBox(this)),
      m_note(new QPlainTextEdit(this)), m_create(new QPushButton(qtr("Create report"), this)),
      m_files(new QPushButton(qtr("Show the files"), this)),
      m_issue(new QPushButton(qtr("Open a GitHub issue"), this)), m_outcome(new QLabel(this)) {
    setWindowTitle(qtr("Report a bug"));
    setMinimumWidth(640);
    auto *box = new QVBoxLayout(this);
    auto *why = new QLabel(qtr("This makes a report you can read through, then attach to an issue "
                               "on GitHub. <b>Nothing is sent by itself.</b> Your home folder, "
                               "user name, computer name and Steam account number are taken out "
                               "of it. The report itself is in English, for whoever reads it."),
                           this);
    why->setWordWrap(true);
    box->addWidget(why);
    box->addSpacing(6);

    box->addWidget(new QLabel(qtr("<b>Which session?</b>"), this));
    m_session->setObjectName("session");
    for (const SessionLog &l : session_logs(m_home)) {
        const QString when = QDateTime::fromSecsSinceEpoch(l.when).toString("yyyy-MM-dd hh:mm");
        const double mb = double(l.size) / (1024.0 * 1024.0);
        if (l.flat)
            m_session->addItem(qtr("%1, flatscreen: X4 without the mod, nothing logged").arg(when),
                               q(l.path));
        else
            m_session->addItem((l.debug ? qtr("%1, debug log, %2 MB") : qtr("%1, %2 MB"))
                                   .arg(when)
                                   .arg(mb, 0, 'f', 1),
                               q(l.path));
    }
    if (m_session->count() == 0)
        m_session->addItem(qtr("No session log yet: X4 hasn't got that far"), QString());
    box->addWidget(m_session);

    box->addWidget(new QLabel(qtr("<b>What happened?</b>"), this));
    m_note->setObjectName("note");
    m_note->setPlaceholderText(qtr("What you saw, and what you expected instead."));
    m_note->setFixedHeight(90);
    box->addWidget(m_note);

    auto *hint = new QLabel(qtr("Can you make it happen again? Tick <b>Debug log</b> beside Play, "
                                "make it happen, then report that session. It logs much more, "
                                "which often makes the difference."),
                            this);
    hint->setObjectName("debug-hint");
    hint->setWordWrap(true);
    box->addWidget(hint);

    m_outcome->setObjectName("outcome");
    m_outcome->setWordWrap(true);
    m_outcome->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_outcome->hide();
    box->addWidget(m_outcome);

    m_create->setObjectName("create");
    m_create->setDefault(true);
    m_files->setObjectName("files");
    m_files->setEnabled(false);
    m_issue->setObjectName("issue");
    m_issue->setEnabled(false);
    connect(m_create, &QPushButton::clicked, this, [this] { create(); });
    connect(m_files, &QPushButton::clicked, this, [this] { showFile(m_result.dir); });
    // GitHub takes attachments only from the person at the page, so the file comes along
    // ready to drag.
    connect(m_issue, &QPushButton::clicked, this, [this] {
        showFile(m_result.archive);
        open_outside(QUrl::fromEncoded(QByteArray::fromStdString(m_result.issue_url)));
    });
    auto *buttons = new QDialogButtonBox(this);
    buttons->addButton(m_create, QDialogButtonBox::ActionRole);
    buttons->addButton(m_files, QDialogButtonBox::ActionRole);
    buttons->addButton(m_issue, QDialogButtonBox::ActionRole);
    auto *close = buttons->addButton(QDialogButtonBox::Close);
    connect(close, &QPushButton::clicked, this, &QDialog::reject);
    box->addWidget(buttons);
}

ReportDialog::~ReportDialog() {
    if (m_worker)
        m_worker->wait();
}

void ReportDialog::create() {
    if (m_worker)
        return;
    ReportOptions o;
    o.home = m_home;
    o.game = m_game;
    o.log = m_session->currentData().toString().toStdString();
    o.note = m_note->toPlainText().toStdString();
    m_create->setEnabled(false);
    m_outcome->setText(qtr("Making the report..."));
    m_outcome->show();
    m_worker = QThread::create([this, o] {
        const ReportResult r = make_report(o);
        QMetaObject::invokeMethod(
            this,
            [this, r] {
                m_result = r;
                m_hasResult = true;
                m_create->setEnabled(true);
                if (!r.ok) {
                    m_outcome->setText(q(r.error));
                    return;
                }
                QString text = qtr("<b>Saved:</b> %1<br>Read it first if you like, with "
                                   "<b>Show the files</b>. <b>Open a GitHub issue</b> opens the "
                                   "page and selects this file in your file manager: drag it "
                                   "into the page, because GitHub doesn't let a program attach "
                                   "it. A short video helps with anything visual.")
                                   .arg(q(r.archive).toHtmlEscaped());
                if (r.too_big)
                    text += "<br>" + qtr("<b>It's over GitHub's 25 MB limit for an attachment.</b> "
                                         "Share it another way and put the link in the issue.");
                m_outcome->setText(text);
                m_files->setEnabled(true);
                m_issue->setEnabled(true);
                m_issue->setDefault(true);
            },
            Qt::QueuedConnection);
    });
    connect(m_worker.data(), &QThread::finished, m_worker.data(), &QObject::deleteLater);
    m_worker->start();
}

// ------------------------------------------------------------------- advanced
// The choices a player might need (Patola, 2026-11-19: the free-text field is
// useful, but nobody can tell what goes in it, or what values a variable takes).
// Only what a player may really want to change: a fix behind a variable is not a
// choice. Each row names its variable and lists its values, saying what each does,
// the default marked. It is a line of that field: the default writes none, another
// value writes NAME=value, and a line typed there moves the row -- read the way the
// mod reads it -- so the field stays the one place they live.
namespace {
struct EnvValue {
    const char *value;
    const char *desc;
};
struct EnvChoice {
    const char *name;  // the variable
    const char *label; // what it is about
    bool zero_off;     // read as the mod reads it: "0..." is the second value, else the
                       // first; otherwise only an exact value counts
    EnvValue values[2];
};
const EnvChoice kChoices[] = {
    {"X4VR_SPACE", N_("Where forward is"), false,
     {{"local", N_("the headset's seated forward, which its recentre moves")},
      {"stage", N_("the play area's, which recentring doesn't move (up to 1.0.0-rc6)")}}},
    {"X4VR_LOADING_PANEL", N_("Loading panel in the headset"), true,
     {{"1", N_("shown while X4 starts")}, {"0", N_("nothing in the headset while X4 starts")}}},
    {"X4VR_HEADLOOK_FOOT", N_("Looking around while walking"), true,
     {{"1", N_("turning your head turns the view")},
      {"0", N_("only the mouse and keys turn it")}}},
    {"X4VR_HEADLOOK_EXTERNAL", N_("Head tracking in the external views (F2, F3, F4)"), true,
     {{"1", N_("turning your head turns the view")},
      {"0", N_("the views stay where X4 points them")}}},
    // After take 493 (Patola): our clouds by default, X4's own one choice away.
    {"X4VR_NEBULA", N_("Nebulae"), false,
     {{"volumetric", N_("the mod's own clouds, fixed in space, which drift and change shape")},
      {"vanilla", N_("X4's own, whose cloud shapes turn with your head")}}},
};

// Which of a choice's values a line's value is, as the mod would read it.
int choice_index(const EnvChoice &c, const QString &value) {
    if (c.zero_off)
        return value.startsWith('0') ? 1 : 0;
    for (int i = 0; i < 2; i++)
        if (value == QLatin1String(c.values[i].value))
            return i;
    return 0; // the mod reads anything else as the first
}
} // namespace

void AdvancedDialog::syncChoices() {
    m_syncing = true;
    const QStringList lines = m_env->toPlainText().split('\n');
    for (size_t i = 0; i < m_choices.size(); i++) {
        const EnvChoice &c = kChoices[i];
        const QString prefix = QString::fromLatin1(c.name) + "=";
        int at = 0;
        for (const QString &raw : lines) {
            const QString l = raw.trimmed();
            if (l.startsWith(prefix))
                at = choice_index(c, l.mid(prefix.size()));
        }
        m_choices[i]->setCurrentIndex(at);
    }
    m_syncing = false;
}

void AdvancedDialog::choiceChanged(size_t i, int at) {
    if (m_syncing || at < 0)
        return;
    const EnvChoice &c = kChoices[i];
    const QString prefix = QString::fromLatin1(c.name) + "=";
    QStringList keep;
    for (const QString &raw : m_env->toPlainText().split('\n', Qt::SkipEmptyParts))
        if (!raw.trimmed().startsWith(prefix))
            keep << raw;
    if (at != 0)
        keep << prefix + QString::fromLatin1(c.values[at].value);
    m_syncing = true;
    m_env->setPlainText(keep.join('\n'));
    m_syncing = false;
}

// What the field of view is when it's off: fitted to the headset (core/field.cpp).
static QString fov_auto_text(const std::string &headset, const FovChoice &c) {
    const QString deg = QString::number(fov_degrees(c.fov), 'f', 1);
    if (headset.empty())
        return qtr("Off: fitted to your headset, from its last session, where it's narrower "
                   "than X4's 110 degrees.");
    if (c.system.empty())
        return qtr("Off: X4's 110 degrees for now. After a session with the %1, fitted to it "
                   "if it's narrower.")
            .arg(q(headset));
    if (c.fov == kDefaultFov)
        return qtr("Off: X4's 110 degrees, all of which the %1 shows.").arg(q(headset));
    return qtr("Off: %1 degrees, fitted to the %2 from its last session, instead of X4's 110: "
               "the same eye resolution, sharper.")
        .arg(deg, q(headset));
}

AdvancedDialog::AdvancedDialog(const Profile &profile, QWidget *parent, const std::string &headset,
                               const std::vector<HeadsetField> &fields, double fit_margin)
    : QDialog(parent), m_fov(new QDoubleSpinBox(this)),
      m_fovSet(new QCheckBox(qtr("Field of view"), this)), m_env(new QPlainTextEdit(this)) {
    setWindowTitle(qtr("Advanced"));
    setMinimumWidth(520);
    auto *box = new QVBoxLayout(this);
    auto *fovRow = new QHBoxLayout;
    const FovChoice fit = choose_fov(fields, headset, fit_margin);
    m_fovAuto = fit.fov;
    m_fov->setRange(0.5, 2.5);
    m_fov->setDecimals(4);
    m_fov->setSingleStep(0.01);
    m_fov->setObjectName("fov");
    m_fovSet->setObjectName("fov-set");
    // X4's own measure, not an angle: the degrees beside it say what it draws.
    auto *fovDeg = new QLabel(this);
    fovDeg->setObjectName("fov-degrees");
    connect(m_fov, qOverload<double>(&QDoubleSpinBox::valueChanged), fovDeg, [fovDeg](double v) {
        fovDeg->setText(qtr("%1 degrees").arg(QString::number(fov_degrees(v), 'f', 1)));
    });
    const std::string f = profile.get("fov");
    m_fovSet->setChecked(!f.empty());
    double stored = 0.0; // with a dot, whatever the locale: this window runs under the player's
    m_fov->setValue(!f.empty() && parse_number(f, &stored) ? stored : m_fovAuto);
    fovDeg->setText(qtr("%1 degrees").arg(QString::number(fov_degrees(m_fov->value()), 'f', 1)));
    m_fov->setEnabled(!f.empty());
    connect(m_fovSet, &QCheckBox::toggled, this, [this](bool on) {
        m_fov->setEnabled(on);
        if (!on)
            m_fov->setValue(m_fovAuto);
    });
    fovRow->addWidget(m_fovSet);
    fovRow->addWidget(m_fov, 1);
    fovRow->addWidget(fovDeg);
    box->addLayout(fovRow);
    auto *fovWhy = new QLabel(fov_auto_text(headset, fit) + " " +
                                  qtr("On: this one, which a bug report may ask for."),
                              this);
    fovWhy->setObjectName("fov-why");
    fovWhy->setWordWrap(true);
    box->addWidget(fovWhy);
    box->addSpacing(8);
    auto *form = new QFormLayout;
    for (size_t i = 0; i < std::size(kChoices); i++) {
        const EnvChoice &c = kChoices[i];
        auto *name = new QLabel(QString("%1<br><tt>%2</tt>")
                                    .arg(qtr(c.label).toHtmlEscaped(), QString::fromLatin1(c.name)),
                                this);
        auto *combo = new QComboBox(this);
        combo->setObjectName(QString("choice-%1").arg(QString::fromLatin1(c.name)));
        for (int v = 0; v < 2; v++) {
            const QString text = QString("%1 — %2").arg(QString::fromLatin1(c.values[v].value),
                                                        qtr(c.values[v].desc));
            combo->addItem(v == 0 ? qtr("%1 (default)").arg(text) : text,
                           QString::fromLatin1(c.values[v].value));
        }
        connect(combo, qOverload<int>(&QComboBox::currentIndexChanged), this,
                [this, i](int at) { choiceChanged(i, at); });
        m_choices.push_back(combo);
        form->addRow(name, combo);
    }
    box->addLayout(form);
    box->addSpacing(8);
    auto *envWhy = new QLabel(qtr("Extra environment variables, one <tt>NAME=value</tt> per line; "
                                  "a choice above other than its default writes its line here. "
                                  "They go to the game and the mod, for trying things a bug "
                                  "report asks for."),
                              this);
    envWhy->setWordWrap(true);
    box->addWidget(envWhy);
    QStringList lines;
    for (const auto &[k, v] : profile.values)
        if (k.rfind("env.", 0) == 0)
            lines << q(k.substr(4)) + "=" + q(v);
    m_env->setPlainText(lines.join('\n'));
    m_env->setObjectName("env");
    box->addWidget(m_env);
    syncChoices();
    connect(m_env, &QPlainTextEdit::textChanged, this, [this] {
        if (!m_syncing)
            syncChoices();
    });
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    box->addWidget(buttons);
}

QString AdvancedDialog::apply(Profile &p) const {
    Profile next = p;
    next.values.erase("fov");
    for (auto it = next.values.begin(); it != next.values.end();)
        it = it->first.rfind("env.", 0) == 0 ? next.values.erase(it) : std::next(it);
    if (m_fovSet->isChecked()) {
        const std::string e = profile_set(next, "fov", QString::number(m_fov->value(), 'f', 4).toStdString());
        if (!e.empty())
            return q(e);
    }
    for (const QString &raw : m_env->toPlainText().split('\n', Qt::SkipEmptyParts)) {
        const QString line = raw.trimmed();
        const int eq = line.indexOf('=');
        if (eq <= 0)
            return qtr("Not NAME=value: %1").arg(line);
        const std::string e = profile_set(next, "env." + line.left(eq).toStdString(),
                                          line.mid(eq + 1).toStdString());
        if (e.rfind("error: ", 0) == 0)
            return q(e.substr(7));
    }
    p = next;
    return "";
}

} // namespace x4vr::launcher::gui
