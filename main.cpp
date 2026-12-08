/*  Визуализация сортировок — Qt 5.15
    Односвязный список

    Наглядный сценарий:
        1. Индексы двигаются (зелёный = i, жёлтый = j)
        2. После перемещения — мигание (красные)
        3. Затем сравнение / обмен
        4. Индекс продолжает движение  */

#include <QApplication>
#include "mainWindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    MainWindow w;
    w.show();
    return app.exec(); }

#include "main.moc"