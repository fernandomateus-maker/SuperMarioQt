#include "GameWidget.h"
#include <QFont>

GameWidget::GameWidget(QWidget *parent)
    : QWidget(parent) {
    setFixedSize(800, 480);
    setWindowTitle("Super Arcade Qt - C++");
    setFocusPolicy(Qt::StrongFocus);

    timer = new QTimer(this);
    connect(timer, SIGNAL(timeout()), this, SLOT(updateGame()));

    resetLevel();
    timer->start(16); // ~60 FPS
}

void GameWidget::resetLevel() {
    playerRect = QRectF(60, 300, 30, 40);
    playerVx = 0.0;
    playerVy = 0.0;
    isOnGround = false;
    facingRight = true;

    keyLeft = false;
    keyRight = false;
    keyJump = false;

    cameraX = 0.0;
    levelWidth = 2600.0;
    score = 0;
    gameOver = false;
    levelWon = false;

    platforms.clear();
    coins.clear();
    enemies.clear();

    // Chão principal (com buracos)
    platforms.append(Platform(0, 420, 750, 60, true));
    platforms.append(Platform(850, 420, 650, 60, true));
    platforms.append(Platform(1620, 420, 980, 60, true));

    // Plataformas elevadas / Tijolos
    platforms.append(Platform(250, 320, 120, 24, false));
    platforms.append(Platform(450, 240, 120, 24, false));
    platforms.append(Platform(650, 300, 90, 24, false));

    // Tubos verdes (obstáculos altos)
    platforms.append(Platform(980, 350, 50, 70, false));
    platforms.append(Platform(1280, 320, 50, 100, false));

    // Plataformas na segunda metade
    platforms.append(Platform(1480, 280, 110, 24, false));
    platforms.append(Platform(1750, 310, 140, 24, false));
    platforms.append(Platform(1980, 230, 140, 24, false));

    // Escadaria final antes da bandeira
    platforms.append(Platform(2200, 380, 40, 40, false));
    platforms.append(Platform(2240, 340, 40, 80, false));
    platforms.append(Platform(2280, 300, 40, 120, false));

    // Bandeira de Meta
    goalFlag = QRectF(2460, 220, 20, 200);

    // Moedas
    coins.append(Coin(270, 285));
    coins.append(Coin(300, 285));
    coins.append(Coin(330, 285));

    coins.append(Coin(470, 205));
    coins.append(Coin(500, 205));
    coins.append(Coin(530, 205));

    coins.append(Coin(790, 280)); // Por cima do 1º buraco

    coins.append(Coin(1100, 380));
    coins.append(Coin(1140, 380));
    coins.append(Coin(1180, 380));

    coins.append(Coin(1780, 275));
    coins.append(Coin(1820, 275));
    coins.append(Coin(2010, 195));
    coins.append(Coin(2050, 195));

    // Inimigos (patrulha entre minX e maxX)
    enemies.append(Enemy(420, 390, 350, 700));
    enemies.append(Enemy(1060, 390, 1040, 1240));
    enemies.append(Enemy(1800, 390, 1650, 2150));
}

void GameWidget::keyPressEvent(QKeyEvent *event) {
    if (event->isAutoRepeat()) return;

    int key = event->key();
    if (key == Qt::Key_Left || key == Qt::Key_A) {
        keyLeft = true;
    } else if (key == Qt::Key_Right || key == Qt::Key_D) {
        keyRight = true;
    } else if (key == Qt::Key_Space || key == Qt::Key_Up || key == Qt::Key_W) {
        keyJump = true;
    } else if (key == Qt::Key_R && (gameOver || levelWon)) {
        resetLevel();
    }
}

void GameWidget::keyReleaseEvent(QKeyEvent *event) {
    if (event->isAutoRepeat()) return;

    int key = event->key();
    if (key == Qt::Key_Left || key == Qt::Key_A) {
        keyLeft = false;
    } else if (key == Qt::Key_Right || key == Qt::Key_D) {
        keyRight = false;
    } else if (key == Qt::Key_Space || key == Qt::Key_Up || key == Qt::Key_W) {
        keyJump = false;
    }
}

void GameWidget::updateGame() {
    if (gameOver || levelWon) {
        update();
        return;
    }

    // Movimento horizontal do jogador
    const qreal moveSpeed = 5.0;
    if (keyLeft && !keyRight) {
        playerVx = -moveSpeed;
        facingRight = false;
    } else if (keyRight && !keyLeft) {
        playerVx = moveSpeed;
        facingRight = true;
    } else {
        playerVx = 0.0;
    }

    // Salto
    if (keyJump && isOnGround) {
        playerVy = -13.5;
        isOnGround = false;
    }

    // Gravidade
    const qreal gravity = 0.65;
    playerVy += gravity;
    if (playerVy > 15.0) {
        playerVy = 15.0;
    }

    // Aplicar movimento X e resolver colisões
    playerRect.translate(playerVx, 0);
    if (playerRect.left() < 0) {
        playerRect.moveLeft(0);
    }
    if (playerRect.right() > levelWidth) {
        playerRect.moveRight(levelWidth);
    }
    handleHorizontalCollisions();

    // Aplicar movimento Y e resolver colisões
    isOnGround = false;
    playerRect.translate(0, playerVy);
    handleVerticalCollisions();

    // Verificar queda em buraco
    if (playerRect.top() > height()) {
        gameOver = true;
    }

    // Apanhar moedas
    for (int i = 0; i < coins.size(); ++i) {
        if (!coins[i].collected && playerRect.intersects(coins[i].rect)) {
            coins[i].collected = true;
            score += 100;
        }
    }

    // Atualizar inimigos e verificar colisões
    for (int i = 0; i < enemies.size(); ++i) {
        if (!enemies[i].alive) continue;

        enemies[i].rect.translate(enemies[i].vx, 0);
        if (enemies[i].rect.left() <= enemies[i].minX ||
            enemies[i].rect.right() >= enemies[i].maxX) {
            enemies[i].vx = -enemies[i].vx;
        }

        if (playerRect.intersects(enemies[i].rect)) {
            // Se o jogador está a cair em cima do inimigo, derrota-o
            if (playerVy > 0 && (playerRect.bottom() - playerVy) <= enemies[i].rect.top() + 10) {
                enemies[i].alive = false;
                playerVy = -9.0; // Pequeno impulso para cima
                score += 200;
            } else {
                gameOver = true;
            }
        }
    }

    // Verificar chegada à bandeira
    if (playerRect.intersects(goalFlag)) {
        levelWon = true;
        score += 500;
    }

    // Atualizar câmara para seguir o jogador
    cameraX = playerRect.center().x() - (width() / 2.0);
    if (cameraX < 0) cameraX = 0;
    if (cameraX > levelWidth - width()) cameraX = levelWidth - width();

    update();
}

void GameWidget::handleHorizontalCollisions() {
    for (int i = 0; i < platforms.size(); ++i) {
        if (playerRect.intersects(platforms[i].rect)) {
            if (playerVx > 0) {
                playerRect.moveRight(platforms[i].rect.left());
            } else if (playerVx < 0) {
                playerRect.moveLeft(platforms[i].rect.right());
            }
        }
    }
}

void GameWidget::handleVerticalCollisions() {
    for (int i = 0; i < platforms.size(); ++i) {
        if (playerRect.intersects(platforms[i].rect)) {
            if (playerVy > 0) {
                playerRect.moveBottom(platforms[i].rect.top());
                playerVy = 0;
                isOnGround = true;
            } else if (playerVy < 0) {
                playerRect.moveTop(platforms[i].rect.bottom());
                playerVy = 0;
            }
        }
    }
}

void GameWidget::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // Céu azul estilo clássico
    painter.fillRect(rect(), QColor(92, 148, 252));

    // Aplicar deslocamento da câmara
    painter.save();
    painter.translate(-cameraX, 0);

    // Nuvens decorativas no fundo
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(255, 255, 255, 210));
    for (int x = 120; x < levelWidth; x += 380) {
        painter.drawEllipse(x, 70, 70, 35);
        painter.drawEllipse(x + 25, 55, 65, 45);
        painter.drawEllipse(x + 55, 70, 70, 35);
    }

    // Desenhar Plataformas
    for (int i = 0; i < platforms.size(); ++i) {
        const Platform &p = platforms[i];
        if (p.isGround) {
            // Terra castanha + relva verde no topo
            painter.fillRect(p.rect, QColor(168, 92, 32));
            painter.fillRect(QRectF(p.rect.x(), p.rect.y(), p.rect.width(), 12), QColor(56, 176, 0));
        } else if (p.rect.height() >= 60) {
            // Tubo verde
            painter.setPen(QPen(Qt::black, 2));
            painter.setBrush(QColor(0, 184, 0));
            painter.drawRect(p.rect);
            painter.drawRect(QRectF(p.rect.x() - 4, p.rect.y(), p.rect.width() + 8, 18));
        } else {
            // Bloco tijolo
            painter.setPen(QPen(QColor(90, 40, 10), 2));
            painter.setBrush(QColor(200, 76, 12));
            painter.drawRect(p.rect);
        }
    }

    // Desenhar Bandeira de Meta
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(230, 230, 230));
    painter.drawRect(QRectF(goalFlag.x() + 6, goalFlag.y(), 8, goalFlag.height()));
    painter.setBrush(QColor(255, 215, 0));
    painter.drawEllipse(QPointF(goalFlag.x() + 10, goalFlag.y()), 10, 10);
    // Bandeira verde
    QPolygonF flagPoly;
    flagPoly << QPointF(goalFlag.x() + 14, goalFlag.y() + 12)
             << QPointF(goalFlag.x() + 64, goalFlag.y() + 30)
             << QPointF(goalFlag.x() + 14, goalFlag.y() + 48);
    painter.setBrush(QColor(0, 200, 0));
    painter.drawPolygon(flagPoly);

    // Desenhar Moedas
    painter.setPen(QPen(QColor(180, 130, 0), 2));
    painter.setBrush(QColor(255, 215, 0));
    for (int i = 0; i < coins.size(); ++i) {
        if (!coins[i].collected) {
            painter.drawEllipse(coins[i].rect);
        }
    }

    // Desenhar Inimigos (estilo Goomba)
    for (int i = 0; i < enemies.size(); ++i) {
        if (!enemies[i].alive) continue;
        QRectF er = enemies[i].rect;
        painter.setPen(QPen(Qt::black, 1.5));
        painter.setBrush(QColor(140, 70, 20));
        painter.drawRoundedRect(er, 8, 8);

        // Olhos
        painter.setBrush(Qt::white);
        painter.drawEllipse(QRectF(er.x() + 6, er.y() + 8, 6, 8));
        painter.drawEllipse(QRectF(er.x() + 18, er.y() + 8, 6, 8));
        painter.setBrush(Qt::black);
        painter.drawEllipse(QRectF(er.x() + 8, er.y() + 10, 3, 4));
        painter.drawEllipse(QRectF(er.x() + 20, er.y() + 10, 3, 4));
    }

    // Desenhar Jogador (estilo Mario)
    painter.setPen(QPen(Qt::black, 1.5));
    // Corpo / Macacão azul
    painter.setBrush(QColor(20, 60, 210));
    painter.drawRect(QRectF(playerRect.x() + 4, playerRect.y() + 18, 22, 16));
    // Camisola vermelha
    painter.setBrush(QColor(220, 20, 20));
    painter.drawRect(QRectF(playerRect.x() + 2, playerRect.y() + 14, 26, 10));
    // Cabeça
    painter.setBrush(QColor(255, 200, 150));
    painter.drawEllipse(QRectF(playerRect.x() + 5, playerRect.y() + 2, 20, 16));
    // Boné vermelho
    painter.setBrush(QColor(220, 20, 20));
    painter.drawRect(QRectF(playerRect.x() + 4, playerRect.y(), 22, 6));
    if (facingRight) {
        painter.drawRect(QRectF(playerRect.x() + 14, playerRect.y() + 4, 15, 3));
    } else {
        painter.drawRect(QRectF(playerRect.x() + 1, playerRect.y() + 4, 15, 3));
    }
    // Sapatos castanhos
    painter.setBrush(QColor(110, 50, 10));
    painter.drawRect(QRectF(playerRect.x() + 3, playerRect.y() + 34, 10, 6));
    painter.drawRect(QRectF(playerRect.x() + 17, playerRect.y() + 34, 10, 6));

    painter.restore();

    // HUD (Pontuação e Instruções)
    painter.setPen(Qt::white);
    QFont hudFont("Arial", 14, QFont::Bold);
    painter.setFont(hudFont);
    painter.drawText(20, 30, QString("PONTOS: %1").arg(score));

    QFont helpFont("Arial", 10);
    painter.setFont(helpFont);
    painter.drawText(20, 50, "Controlos: Setas / WASD para mover | Espaco para saltar");

    // Ecrãs de Game Over ou Vitória
    if (gameOver || levelWon) {
        painter.fillRect(rect(), QColor(0, 0, 0, 160));
        painter.setPen(Qt::white);

        QFont bigFont("Arial", 28, QFont::Bold);
        painter.setFont(bigFont);
        QString msg = levelWon ? "NIVEL CONCLUIDO!" : "GAME OVER";
        painter.drawText(rect(), Qt::AlignCenter, msg);

        QFont subFont("Arial", 14);
        painter.setFont(subFont);
        QRect subRect = rect().adjusted(0, 90, 0, 0);
        painter.drawText(subRect, Qt::AlignCenter,
                         QString("Pontuacao Final: %1  |  Prima 'R' para jogar novamente").arg(score));
    }
}
