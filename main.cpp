/*  Визуализация сортировок — Qt 5.15
    Односвязный список

    Наглядный сценарий:
        1. Индексы двигаются (зелёный = i, жёлтый = j)
        2. После перемещения — мигание (красные)
        3. Затем сравнение / обмен
        4. Индекс продолжает движение  */

#include <QApplication>
#include <QWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
#include <QSpinBox>
#include <QSlider>
#include <QPainter>
#include <QPaintEvent>
#include <QRandomGenerator>
#include <algorithm>

// ============================================================================
struct Node {
    int   value;
    Node* next; };

// Фазы визуализации одного шага
enum VisPhase {
    PhaseMove,     // индекс(ы) только что переместились
    PhaseBlink,    // мигаем сравниваемые элементы
    PhaseAction    // выполняем сравнение / обмен
};

// ============================================================================
//                                  ДАННЫЕ
// ============================================================================

// Структура, которая описывает текущее состояние шага
struct State {
    Node* head;
    int   size;
    int   maxValue;

    int   algo;                // 0 Bubble, 1 Insertion

    int   genMin;
    int   genMax;
    int   arrayType;

    // индексы алгоритма
    int   pass;
    Node* iNode;               // внешний индекс -> ЗЕЛЁНЫЙ
    Node* jNode;               // внутренний индекс -> ЖЁЛТЫЙ
    Node* holeNode;            // для Insertion
    int   key;
    bool  innerStarted;

    // подсветка сравнения
    Node* comparing1;
    Node* comparing2;

    // управление фазами
    VisPhase phase;
    int      blinkLeft;        // сколько тиков мигания осталось

    int   comparisons;
    int   swaps;

    bool  running;
    bool  finished;

    // копия исходных данных — для кнопки «Сброс»
    Node* savedHead;
    int   savedSize;
    int   savedMaxValue;
    int   speedMs; };

// Состояние — глобальное: к нему обращаются и алгоритмы, и интерфейс
State g;

// ============================================================================
//                            ОПЕРАЦИИ СО СПИСКОМ
// ============================================================================

Node* createNode(int value) {
    Node* n = new Node;
    n->value = value;
    n->next  = nullptr;
    return n; }

// Почему двойной указатель: функция должна обнулить сам указатель head
// у вызывающего, а не свою локальную копию. Если бы параметром был Node* head,
// внутри мы освободили бы узлы, но снаружи head остался бы висячим указателем.
// Node** даёт доступ к самой переменной вызывающего: *head = nullptr
void clearList(Node** head) {
    Node* p = *head;
    while (p) {
        Node* next = p->next;
        delete p;
        p = next; }
    *head = nullptr; }

// Создание списка из массива: узлы добавляются в конец, поэтому держим указатель на хвост и не пробегаем список заново
void buildListFromArray(Node** head, int *mas, int size) {
    clearList(head);               // старое содержимое освобождаем
    if (size <= 0)
        return;
    Node* tail = nullptr;
    for (int i = 0; i < size; i++) {
        Node* n = createNode(mas[i]);
        if (!*head)
            *head = n;             // первый узел становится головой
        else
            tail->next = n;        // цепляем к хвосту
        tail = n; } }

// Полная копия списка: независимые узлы с теми же значениями
Node* copyList(Node* src) {
    Node* dst  = nullptr;
    Node* tail = nullptr;
    for (Node* p = src; p; p = p->next) {
        Node* n = createNode(p->value);
        if (!dst)
            dst = n;
        else
            tail->next = n;
        tail = n; }
    return dst; }

int findMax(Node* head) {
    if (!head)
        return 1;
    int m = head->value;
    for (Node* p = head->next; p; p = p->next)
        if (p->value > m) m = p->value;
    return m; }

// Восстановление исходных данных из копии, сделанной при последней генерации
void restoreSavedData() {
    if (!g.savedHead)
        return;
    clearList(&g.head);
    g.head     = copyList(g.savedHead);
    g.size     = g.savedSize;
    g.maxValue = g.savedMaxValue; }

// ============================================================================
//                              ГЕНЕРАЦИЯ ДАННЫХ
// ============================================================================

// Генерация массива заданного типа: 0 — случайный, 1 — обратный порядок,
// 2 — почти отсортированный, 3 — мало уникальных значений
int* createArray(int size, int minVal, int maxVal, int type) {
    if (minVal > maxVal)                      // перепутаны границы — меняем местами,
        std::swap(minVal, maxVal);            // вместо падения считаем корректно
    int* mas = new int[size];
    for (int i = 0; i < size; i++)
        mas[i] = (int)QRandomGenerator::global()->bounded(minVal, maxVal + 1);
    if (type == 1) {

        // обратный порядок: сортируем по убыванию
        std::sort(mas, mas + size, std::greater<int>()); }
    else if (type == 2) {

        // почти отсортированный: сортируем по возрастанию,
        // затем путаем местами небольшое число пар
        std::sort(mas, mas + size);
        for (int k = 0; k < size / 10 + 1; k++) {
            int a = (int)QRandomGenerator::global()->bounded(size);
            int b = (int)QRandomGenerator::global()->bounded(size);
            std::swap(mas[a], mas[b]); } }
    else if (type == 3) {

        // мало уникальных: значения из узкого диапазона,
        // количество уникальных значений ограничено его размером
        int uniq = std::min(maxVal - minVal + 1, std::max(3, size / 4));
        for (int i = 0; i < size; i++)
            mas[i] = minVal + (int)QRandomGenerator::global()->bounded(uniq); }
    return mas; }

// Генерация нового набора данных и сохранение снимка для кнопки «Сброс»
void generateNewData() {
    const int SIZE = 16;                           // размер набора данных
    int* arr = createArray(SIZE, g.genMin, g.genMax, g.arrayType);
    buildListFromArray(&g.head, arr, SIZE);        // именно &g.head, не g.head
    delete[] arr;                                  // список хранит свои копии значений
    g.size     = SIZE;
    g.maxValue = findMax(g.head);

    // сохраняем копию исходных данных для «Сброса»
    clearList(&g.savedHead);
    g.savedHead     = copyList(g.head);
    g.savedSize     = SIZE;
    g.savedMaxValue = g.maxValue;

    if (g.maxValue < 1)
        g.maxValue = 1; }

// ============================================================================
//                               СОСТОЯНИЕ ШАГА
// ============================================================================

// Полный сброс состояния алгоритма: индексы, фазы, счётчики, флаги
void resetAlgorithmState() {
    g.pass         = 0;
    g.iNode        = g.head;
    g.jNode        = nullptr;
    g.holeNode     = nullptr;
    g.key          = 0;
    g.innerStarted = false;

    g.comparing1   = nullptr;
    g.comparing2   = nullptr;

    g.phase        = PhaseMove;
    g.blinkLeft    = 0;

    g.comparisons  = 0;
    g.swaps        = 0;

    g.running      = false;
    g.finished     = false; }

// ============================================================================
//                   АЛГОРИТМЫ С ФАЗАМИ ВИЗУАЛИЗАЦИИ
//
// Типичный цикл одного сравнения:
//    PhaseMove   -> показали, куда переехали индексы (зелёный/жёлтый)
//    PhaseBlink  -> мигаем пару красным
//    PhaseAction -> делаем сравнение/обмен и готовим следующий ход
// ============================================================================

// Запуск мигания для пары сравниваемых узлов
void startBlink(Node* a, Node* b) {
    g.comparing1 = a;
    g.comparing2 = b;
    g.blinkLeft  = 5;        // количество переключений
    g.phase      = PhaseBlink; }

// ---------- Bubble Sort ----------
bool stepBubble() {
    if (!g.head || g.size < 2)
        return true;

    // --- PhaseMove: двигаем j ---
    if (g.phase == PhaseMove) {
        if (!g.innerStarted) {
            g.jNode = g.head;
            g.innerStarted = true;

            // показали начальное положение j
            return false; }
        if (g.jNode && g.jNode->next) {

            // готовимся сравнивать текущую пару -> запускаем мигание
            startBlink(g.jNode, g.jNode->next);
            return false; }

        // конец прохода
        g.pass++;
        g.innerStarted = false;
        g.jNode = nullptr;
        g.comparing1 = g.comparing2 = nullptr;
        if (g.pass >= g.size - 1)
            return true;
        g.phase = PhaseMove;
        return false; }

    // --- PhaseBlink обрабатывается в onTimer (просто мигаем) ---

    // --- PhaseAction: реальное сравнение ---
    if (g.phase == PhaseAction) {
        g.comparing1 = g.jNode;
        g.comparing2 = g.jNode->next;
        g.comparisons++;
        if (g.jNode->value > g.jNode->next->value) {
            std::swap(g.jNode->value, g.jNode->next->value);
            g.swaps++; }

        // сдвигаем j дальше
        g.jNode = g.jNode->next;
        g.comparing1 = g.comparing2 = nullptr;
        g.phase = PhaseMove;            // следующий тик покажет новое положение j
        return false; }
    return false; }

// ---------- Insertion Sort ----------
bool stepInsertion() {
    if (!g.head || g.size < 2)
        return true;

    // --- PhaseMove: показываем индексы / готовим следующий шаг ---
    if (g.phase == PhaseMove) {
        if (!g.innerStarted) {
            if (!g.iNode)
                return true;                    // все позиции обработаны
            if (g.iNode == g.head)              // сброс ставит i на голову,
                g.iNode = g.head->next;         // для вставок начинаем со 2-го
            if (!g.iNode)
                return true;
            g.key     = g.iNode->value;         // вставляемое значение
            g.holeNode = g.iNode;               // «дырка» — куда встанет key
            Node* prev = g.head;                // в односвязном списке нет prev,
            while (prev->next != g.iNode)       // ищем предыдущий от головы
                prev = prev->next;
            g.jNode = prev;                     // жёлтый идёт назад от i
            g.innerStarted = true;
            return false; }
        if (g.jNode)
            g.comparisons++;
        if (g.jNode && g.jNode->value > g.key) {
            startBlink(g.jNode, g.holeNode);    // мигаем: j и дырка
            return false; }

        // сдвиг закончен -> ставим key в дырку
        g.holeNode->value = g.key;
        g.swaps++;                              // завершена одна вставка
        g.comparing1 = g.comparing2 = nullptr;
        g.jNode = nullptr;
        g.iNode = g.iNode->next;                // следующий элемент
        g.innerStarted = false;
        g.phase = PhaseMove;
        return !g.iNode; }

    // --- PhaseAction: сдвигаем большие значения вправо ---
    if (g.phase == PhaseAction) {
        g.holeNode->value = g.jNode->value;     // значение уезжает в дырку
        g.holeNode = g.jNode;                   // дырка переезжает на место j
        if (g.jNode == g.head) {
            g.jNode = nullptr;                  // дошли до головы
        } else {
            Node* prev = g.head;
            while (prev->next != g.jNode)
                prev = prev->next;
            g.jNode = prev;                     // шаг назад
        }
        g.comparing1 = g.comparing2 = nullptr;
        g.phase = PhaseMove;
        return false; }
    return false; }

// ============================================================================
//                              РИСОВАНИЕ СТОЛБИКОВ
// ============================================================================

void drawBars(QPainter &p, int w, int h) {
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

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    MainWindow w;
    w.show();
    return app.exec(); }

#include "main.moc"