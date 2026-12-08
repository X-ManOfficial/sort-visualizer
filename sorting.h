#ifndef SORTING_H
#define SORTING_H

#include <QRandomGenerator>
#include <algorithm>

#include "node.h"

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
inline State g;

// Восстановление исходных данных из копии, сделанной при последней генерации
inline void restoreSavedData() {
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
inline int* createArray(int size, int minVal, int maxVal, int type) {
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
inline void generateNewData() {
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
inline void resetAlgorithmState() {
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
inline void startBlink(Node* a, Node* b) {
    g.comparing1 = a;
    g.comparing2 = b;
    g.blinkLeft  = 5;        // количество переключений
    g.phase      = PhaseBlink; }

// ---------- Bubble Sort ----------
inline bool stepBubble() {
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
inline bool stepInsertion() {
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

#endif // SORTING_H