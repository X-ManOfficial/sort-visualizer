#ifndef NODE_H
#define NODE_H

struct Node {
    int   value;
    Node* next; };

inline Node* createNode(int value) {
    Node* n = new Node;
    n->value = value;
    n->next  = nullptr;
    return n; }

// Почему двойной указатель: функция должен обнулить сам указатель head
// у вызывающего, а не свою локальную копию. Если бы параметром был Node* head,
// внутри мы освободили бы узлы, но снаружи head остался бы висячим указателем.
// Node** даёт доступ к самой переменной вызывающего: *head = nullptr
inline void clearList(Node** head) {
    Node* p = *head;
    while (p) {
        Node* next = p->next;
        delete p;
        p = next; }
    *head = nullptr; }

// Создание списка из массива: узлы добавляются в конец, поэтому держим указатель на хвост и не пробегаем список заново
inline void buildListFromArray(Node** head, int *mas, int size) {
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
inline Node* copyList(Node* src) {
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

inline int findMax(Node* head) {
    if (!head)
        return 1;
    int m = head->value;
    for (Node* p = head->next; p; p = p->next)
        if (p->value > m) m = p->value;
    return m; }

#endif // NODE_H