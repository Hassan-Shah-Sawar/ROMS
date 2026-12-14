#include "LoginDialog.h"
#include "StyleSheet.h"
#include "database/DatabaseManager.h"

#include <QVBoxLayout>
#include <QFrame>
#include <QPushButton>
#include <QTimer>
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QtMath>

namespace {

    // Animated vector logo widget (live pulse waveform inside the ROMS emblem)
    class AnimatedLogoWidget : public QWidget {
    public:
        explicit AnimatedLogoWidget(QWidget* parent = nullptr) : QWidget(parent) {
            setFixedSize(64, 64);
            auto* timer = new QTimer(this);
            connect(timer, &QTimer::timeout, this, [this]() {
                m_phase += 0.09;
                if (m_phase > 2.0 * M_PI) {
                    m_phase -= 2.0 * M_PI;
                }
                update();
                });
            timer->start(16); // ~60 FPS
        }

    protected:
        void paintEvent(QPaintEvent*) override {
            QPainter p(this);
            p.setRenderHint(QPainter::Antialiasing, true);

            const qreal s = width();
            const qreal pad = s * 0.06;
            const qreal radius = s * 0.24;

            QLinearGradient grad(0, 0, s, s);
            grad.setColorAt(0.0, QColor("#0f172a"));
            grad.setColorAt(0.55, QColor("#1e293b"));
            grad.setColorAt(1.0, QColor("#0d9488"));

            p.setPen(Qt::NoPen);
            p.setBrush(grad);
            p.drawRoundedRect(QRectF(pad, pad, s - 2 * pad, s - 2 * pad), radius, radius);

            p.setPen(QPen(QColor(255, 255, 255, 45), s * 0.025));
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(QRectF(pad + s * 0.02, pad + s * 0.02,
                s - 2 * pad - s * 0.04, s - 2 * pad - s * 0.04),
                radius * 0.9, radius * 0.9);

            // Cloche dome
            p.setPen(Qt::NoPen);
            p.setBrush(QColor("#f8fafc"));
            p.drawEllipse(QPointF(s * 0.50, s * 0.27), s * 0.045, s * 0.045);

            QPainterPath dome;
            const QRectF domeRect(s * 0.24, s * 0.30, s * 0.52, s * 0.44);
            dome.moveTo(s * 0.24, s * 0.52);
            dome.arcTo(domeRect, 0, 180);
            dome.closeSubpath();
            p.drawPath(dome);

            // Teal tray bar
            p.setBrush(QColor("#2dd4bf"));
            p.drawRoundedRect(QRectF(s * 0.20, s * 0.56, s * 0.60, s * 0.065), s * 0.03, s * 0.03);

            // Smooth animated waveform beneath tray
            QPen chartPen(QColor("#5eead4"), s * 0.038, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
            p.setPen(chartPen);
            QPainterPath wave;
            const qreal startX = s * 0.25;
            const qreal endX = s * 0.75;
            const qreal baseY = s * 0.73;
            const int steps = 24;

            for (int i = 0; i <= steps; ++i) {
                const qreal t = static_cast<qreal>(i) / steps;
                const qreal x = startX + t * (endX - startX);
                const qreal envelope = qSin(t * M_PI); // Taper at ends
                const qreal y = baseY - envelope * (s * 0.055) * qSin(t * 2.5 * M_PI - m_phase);
                if (i == 0) wave.moveTo(x, y);
                else wave.lineTo(x, y);
            }
            p.drawPath(wave);
        }

    private:
        qreal m_phase = 0.0;
    };

} // namespace

LoginDialog::LoginDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle("ROMS - Sign In");
    setMinimumWidth(410);

    auto* outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(28, 28, 28, 28);

    auto* card = new QFrame(this);
    card->setObjectName("CardFrame");
    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(28, 28, 28, 28);
    cardLayout->setSpacing(14);

    // Animated Brand Logo
    auto* logoRow = new QHBoxLayout();
    logoRow->addStretch();
    logoRow->addWidget(new AnimatedLogoWidget(card));
    logoRow->addStretch();
    cardLayout->addLayout(logoRow);

    auto* titleLabel = new QLabel("Welcome to ROMS", card);
    titleLabel->setObjectName("PageTitle");
    titleLabel->setAlignment(Qt::AlignCenter);
    cardLayout->addWidget(titleLabel);

    auto* subtitleLabel = new QLabel("Restaurant Operations Management System", card);
    subtitleLabel->setObjectName("PageSubtitle");
    subtitleLabel->setAlignment(Qt::AlignCenter);
    cardLayout->addWidget(subtitleLabel);

    cardLayout->addSpacing(6);

    auto* userLbl = new QLabel("Username", card);
    userLbl->setObjectName("SectionTitle");
    m_usernameEdit = new QLineEdit(card);
    m_usernameEdit->setPlaceholderText("Enter your username");
    cardLayout->addWidget(userLbl);
    cardLayout->addWidget(m_usernameEdit);

    auto* passLbl = new QLabel("Password", card);
    passLbl->setObjectName("SectionTitle");
    m_passwordEdit = new QLineEdit(card);
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setPlaceholderText("Enter your password");
    cardLayout->addWidget(passLbl);
    cardLayout->addWidget(m_passwordEdit);

    m_statusLabel = new QLabel(card);
    m_statusLabel->setStyleSheet("color: #b91c1c; font-weight: 500;");
    m_statusLabel->setWordWrap(true);
    m_statusLabel->setAlignment(Qt::AlignCenter);
    m_statusLabel->hide();
    cardLayout->addWidget(m_statusLabel);

    cardLayout->addSpacing(4);

    auto* loginBtn = new QPushButton("Sign In", card);
    loginBtn->setObjectName("PrimaryBtn");
    loginBtn->setMinimumHeight(38);
    loginBtn->setDefault(false);
    loginBtn->setAutoDefault(false);
    cardLayout->addWidget(loginBtn);

    outerLayout->addWidget(card);

    // Enter in Username -> jump to Password; Enter in Password -> Sign In
    connect(m_usernameEdit, &QLineEdit::returnPressed, this, [this]() {
        if (!m_usernameEdit->text().trimmed().isEmpty()) {
            m_passwordEdit->setFocus();
        }
        });
    connect(m_passwordEdit, &QLineEdit::returnPressed, this, &LoginDialog::handleLogin);
    connect(loginBtn, &QPushButton::clicked, this, &LoginDialog::handleLogin);

    m_usernameEdit->setFocus();
    adjustSize();
}

void LoginDialog::handleLogin() {
    const QString username = m_usernameEdit->text().trimmed();
    const QString password = m_passwordEdit->text();

    if (username.isEmpty() || password.isEmpty()) {
        m_statusLabel->setText("Please enter both username and password.");
        m_statusLabel->show();
        adjustSize();
        return;
    }

    auto userOpt = DatabaseManager::instance().authenticateUser(username, password);
    if (userOpt.has_value()) {
        m_statusLabel->hide();
        m_user = userOpt.value();
        accept();
    }
    else {
        m_statusLabel->setText("Invalid username or password.");
        m_statusLabel->show();
        m_passwordEdit->clear();
        m_passwordEdit->setFocus();
        adjustSize();
    }
}