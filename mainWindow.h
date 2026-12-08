#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
#include <QSpinBox>
#include <QSlider>
#include <QPainter>
#include <QPaintEvent>
#include <QTimer>

#include "sorting.h"

// ============================================================================
//                              РИСОВАНИЕ СТОЛБИКОВ
// ============================================================================

inline void drawBars(QPainter &p, int w, int h) {
    p.fillRect(0, 0, w, h, QColor(24, 24, 30));
    if (!g.head || g.size == 0)
        return;
    int gap = 3;
    int barW = (w - 24) / g.size - gap;
    if (barW < 6) barW = 6;
    int maxH = h - 52;
    int x = 12;
    bool blinkOn = (g.blinkLeft % 2 == 1);
    for (Node* node = g.head; node; node = node->next) {
        int barH = (node->value * maxH) / g.maxValue;
        if (barH < 4) barH = 4;
        int y = h - barH - 32;
        QColor color(55, 140, 210);    // обычный

        // жёлтый — внутренний индекс j
        if (node == g.jNode)
            color = QColor(240, 190, 40);

        // зелёный — внешний индекс i (приоритет выше)
        if (node == g.iNode)
            color = QColor(45, 185, 85);

        // красный — сравнение / мигание (самый высокий приоритет)
        if (node == g.comparing1 || node == g.comparing2) {
            if (g.phase == PhaseBlink && g.blinkLeft > 0)
                color = blinkOn ? QColor(255, 65, 65) : QColor(90, 30, 30);
            else
                color = QColor(230, 60, 60); }

        p.setBrush(color);
        p.setPen(Qt::NoPen);
        p.drawRoundedRect(x, y, barW, barH, 4, 4);

        // значение
        p.setPen(QColor(220, 220, 220));
        p.setFont(QFont("Segoe UI", 9));
        p.drawText(x - 1, h - 24, barW + 2, 18,
                   Qt::AlignHCenter | Qt::AlignTop,
                   QString::number(node->value));

        x += barW + gap; }

    // легенда
    p.setPen(QColor(160, 160, 160));
    p.setFont(QFont("Segoe UI", 10));
    p.drawText(12, 18, "Зелёный = i (внешний)    Жёлтый = j (внутренний)    Красный + мигание = сравнение"); }

// ============================================================================
//                            ВИДЖЕТЫ И ИНТЕРФЕЙС
// ============================================================================

class Canvas : public QWidget {
    Q_OBJECT
public:
    explicit Canvas(QWidget *parent = nullptr) : QWidget(parent) {
        setMinimumHeight(330);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding); }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        drawBars(p, width(), height()); } };

class MainWindow : public QWidget {
    Q_OBJECT
public:
    // создание окна и интерфейса
    MainWindow(QWidget *parent = nullptr) : QWidget(parent) {
        setWindowTitle("Визуализация сортировок — наглядные индексы (Qt 5.15)");
        resize(960, 660);

        comboAlgo = new QComboBox;
        comboAlgo->addItem("Bubble Sort");
        comboAlgo->addItem("Insertion Sort");

        comboType = new QComboBox;
        comboType->addItem("Случайный");
        comboType->addItem("Обратный порядок");
        comboType->addItem("Почти отсортированный");
        comboType->addItem("Мало уникальных");

        spinMin = new QSpinBox;
        spinMin->setRange(1, 999);
        spinMin->setValue(5);
        spinMin->setPrefix("от ");

        spinMax = new QSpinBox;
        spinMax->setRange(1, 999);
        spinMax->setValue(99);
        spinMax->setPrefix("до ");

        btnGenerate = new QPushButton("Сгенерировать");

        sliderSpeed = new QSlider(Qt::Horizontal);
        sliderSpeed->setRange(50, 800);
        sliderSpeed->setValue(220);
        sliderSpeed->setMinimumWidth(150);
        lblSpeed = new QLabel("220 мс");

        btnStart = new QPushButton("Старт");
        btnPause = new QPushButton("Пауза");
        btnReset = new QPushButton("Сброс");

        statsLabel = new QLabel;
        statsLabel->setStyleSheet("font-size: 14px; color: #e0e0e0; padding: 4px;");

        canvas = new Canvas;

        QHBoxLayout *row1 = new QHBoxLayout;
        row1->addWidget(new QLabel("Алгоритм:"));
        row1->addWidget(comboAlgo);
        row1->addSpacing(12);
        row1->addWidget(new QLabel("Тип:"));
        row1->addWidget(comboType);
        row1->addSpacing(8);
        row1->addWidget(spinMin);
        row1->addWidget(spinMax);
        row1->addWidget(btnGenerate);
        row1->addStretch();

        QHBoxLayout *row2 = new QHBoxLayout;
        row2->addWidget(new QLabel("Скорость:"));
        row2->addWidget(sliderSpeed);
        row2->addWidget(lblSpeed);
        row2->addSpacing(20);
        row2->addWidget(btnStart);
        row2->addWidget(btnPause);
        row2->addWidget(btnReset);
        row2->addStretch();

        QVBoxLayout *mainLay = new QVBoxLayout(this);
        mainLay->addLayout(row1);
        mainLay->addLayout(row2);
        mainLay->addWidget(statsLabel);
        mainLay->addWidget(canvas, 1);

        timer = new QTimer(this);

        connect(timer, &QTimer::timeout, this, &MainWindow::onTimer);

        connect(btnStart,    &QPushButton::clicked, this, &MainWindow::onStart);
        connect(btnPause,    &QPushButton::clicked, this, &MainWindow::onPause);
        connect(btnReset,    &QPushButton::clicked, this, &MainWindow::onReset);
        connect(btnGenerate, &QPushButton::clicked, this, &MainWindow::onGenerate);
        connect(comboAlgo,   QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, &MainWindow::onAlgoChanged);
        connect(sliderSpeed, &QSlider::valueChanged, this, &MainWindow::onSpeedChanged);

        g.head = nullptr;
        g.genMin = 5;
        g.genMax = 99;
        g.arrayType = 0;
        g.speedMs = 220;
        g.algo = 0;

        generateNewData();
        resetAlgorithmState();
        updateStats();
        canvas->update(); }

    ~MainWindow() { clearList(&(g.head)); clearList(&(g.savedHead)); }

private slots:
    void onTimer() {
        if (!g.running || g.finished)
            return;

        // ----- Фаза мигания -----
        if (g.phase == PhaseBlink) {
            if (g.blinkLeft > 0) {
                g.blinkLeft--;
                canvas->update();
                return; }

            // мигание закончилось -> переходим к действию
            // сразу выполняем действие в этом же тике
            g.phase = PhaseAction; }

        // ----- Движение индексов или действие -----
        bool done = false;

        switch (g.algo) {
        case 0: done = stepBubble();     break;
        case 1: done = stepInsertion();  break; }

        updateStats();
        canvas->update();

        if (done) {
            g.finished = true;
            g.running  = false;
            timer->stop();
            btnStart->setText("Старт");
            statsLabel->setText(statsLabel->text() + "   Готово"); } }

    void onStart() {
        if (g.finished) {
            resetAlgorithmState();
            canvas->update(); }
        g.running  = true;
        g.finished = false;
        timer->start(g.speedMs);
        btnStart->setText("Идёт..."); }

    void onPause() {
        if (!g.running) return;
        g.running = false;
        timer->stop();
        btnStart->setText("Старт"); }

    void onReset() {
        timer->stop();
        restoreSavedData();
        resetAlgorithmState();
        updateStats();
        canvas->update();
        btnStart->setText("Старт"); }

    void onGenerate() {
        timer->stop();
        g.genMin    = spinMin->value();
        g.genMax    = spinMax->value();
        g.arrayType = comboType->currentIndex();
        generateNewData();
        resetAlgorithmState();
        updateStats();
        canvas->update();
        btnStart->setText("Старт"); }

    void onAlgoChanged(int index) {
        g.algo = index;
        onReset(); }

    void onSpeedChanged(int value) {
        g.speedMs = value;
        lblSpeed->setText(QString("%1 мс").arg(value));
        if (g.running)
            timer->setInterval(value); }

private:
    // обновление статуса
    void updateStats() {
        // два массива-словаря: имена алгоритмов и названия их счётчиков;
        // индексируются текущим g.algo, чтобы не плодить ветвлений через if в строке статуса
        const char* names[]        = {"Bubble", "Insertion"};
        const char* counterNames[] = {"Обменов", "Вставок"};

        statsLabel->setText(
            QString("[%1]   Сравнений: %2    %3: %4    Элементов: %5")
                .arg(names[g.algo])
                .arg(g.comparisons)
                .arg(counterNames[g.algo])
                .arg(g.swaps)
                .arg(g.size)); }

    // указатели на виджеты
    QComboBox   *comboAlgo;
    QComboBox   *comboType;
    QSpinBox    *spinMin;
    QSpinBox    *spinMax;
    QPushButton *btnGenerate;
    QSlider     *sliderSpeed;
    QLabel      *lblSpeed;
    QPushButton *btnStart;
    QPushButton *btnPause;
    QPushButton *btnReset;
    QLabel      *statsLabel;
    Canvas      *canvas;
    QTimer      *timer; };

#endif // MAINWINDOW_H