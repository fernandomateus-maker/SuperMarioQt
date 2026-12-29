#ifndef GAMEWIDGET_H
#define GAMEWIDGET_H

#include <QWidget>
#include <QTimer>
#include <QRectF>
#include <QVector>
#include <QKeyEvent>
#include <QPainter>

struct Platform {
    QRectF rect;
    bool isGround;
    Platform() : isGround(false) {}
    Platform(qreal x, qreal y, qreal w, qreal h, bool ground = false)
        : rect(x, y, w, h), isGround(ground) {}
};

struct Coin {
    QRectF rect;
    bool collected;
    Coin() : collected(false) {}
    Coin(qreal x, qreal y) : rect(x, y, 20, 20), collected(false) {}
};

struct Enemy {
    QRectF rect;
    qreal vx;
    qreal minX;
    qreal maxX;
    bool alive;
    Enemy() : vx(0), minX(0), maxX(0), alive(true) {}
    Enemy(qreal x, qreal y, qreal minBound, qreal maxBound)
        : rect(x, y, 30, 30), vx(2.0), minX(minBound), maxX(maxBound), alive(true) {}
};

class GameWidget : public QWidget {
    Q_OBJECT

public:
    explicit GameWidget(QWidget *parent = 0);

protected:
    void paintEvent(QPaintEvent *event);
    void keyPressEvent(QKeyEvent *event);
    void keyReleaseEvent(QKeyEvent *event);

private slots:
    void updateGame();

private:
    QTimer *timer;

    // Jogador
    QRectF playerRect;
    qreal playerVx;
    qreal playerVy;
    bool isOnGround;
    bool facingRight;

    // Controlos
    bool keyLeft;
    bool keyRight;
    bool keyJump;

    // Mundo e Câmara
    qreal cameraX;
    qreal levelWidth;
    QRectF goalFlag;
    QVector<Platform> platforms;
    QVector<Coin> coins;
    QVector<Enemy> enemies;

    // Estado do Jogo
    int score;
    bool gameOver;
    bool levelWon;

    void resetLevel();
    void handleHorizontalCollisions();
    void handleVerticalCollisions();
};

#endif // GAMEWIDGET_H
