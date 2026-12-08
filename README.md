# Sorting Algorithms Visualizer

A desktop application that visualizes sorting algorithms running on a singly linked list, written in C++ with Qt 6.

## Implemented Algorithms
- **Bubble sort** — repeatedly compares adjacent elements and swaps them if they are out of order, bubbling the largest value to the end of each pass.
- **Insertion sort** — builds a sorted portion of the list by inserting each element into its appropriate position.

## Features
- Step-by-step visualization driven by a timer: index movement, blinking of the compared pair, then the comparison/shift action.
- Color-coded indices: green for the outer index `i`, yellow for the inner index `j`, red (with blinking) for the elements being compared.
- Live statistics: number of comparisons, swaps (Bubble sort) or insertions (Insertion sort), and the number of elements.
- Random data generation with a user-defined value range and four presets: random, reverse-sorted, nearly sorted, and few unique values.
- Input validation: swapped lower and upper bounds are exchanged automatically instead of crashing.
- Adjustable animation speed (50–800 ms per tick).
- Start, pause and reset controls; reset restores the original unsorted data, so both algorithms can be compared on the same input.

## Requirements
- Qt 6.2 or later (Widgets module).
- A compiler with C++17 support or later.

## Build and Run
```bash
qmake sort-visualizer.pro
make           # on Windows with MinGW: mingw32-make
./SortVisualizerQt
```

On Windows (MinGW), the executable is created as `release\SortVisualizerQt.exe`; run:

```bat
release\SortVisualizerQt.exe
```

To make the build folder portable on Windows (copies the required Qt DLLs next to the exe):

```bat
windeployqt release\SortVisualizerQt.exe
```

The `Q_OBJECT` classes live in `mainWindow.h`, which is listed in `HEADERS`, so moc runs automatically as part of the standard qmake build.

## Usage
The main window provides:
1. **Algorithm selector** — Bubble Sort or Insertion Sort.
2. **Data type selector** — random, reverse order, nearly sorted, or few unique values.
3. **Range spinboxes** — lower and upper bounds of the generated values.
4. **Generate button** — builds a new 16-element singly linked list.
5. **Speed slider** — sets the delay between animation steps.
6. **Start / Pause / Reset** — playback control; Reset returns the exact original data.

The statistics label shows the live counters and the number of elements, and reports when the sorting is finished.

## Color Legend
```text
Зелёный = i (внешний)    Жёлтый = j (внутренний)    Красный + мигание = сравнение
(Green = i (outer)       Yellow = j (inner)         Red + blinking = comparison)
```

## Implementation Details
- The list is built manually as `Node { value, next }` structures; no standard containers are used for the data.
- Functions that may change the head of the list (`clearList`, `buildListFromArray`) take a `Node**` — a double pointer is required to modify the head itself rather than a local copy of it.
- Insertion Sort works on a singly linked list without `prev` pointers: the previous node is found by walking from the head.
- Each algorithm is implemented as a state machine with three visualization phases (`PhaseMove`, `PhaseBlink`, `PhaseAction`), so pausing and resuming work at any point of any step.
- For 16 elements, Bubble Sort performs 15 passes of 15 comparisons each (225 comparisons total); Insertion Sort in the worst case performs 1 + 2 + … + 15 = 120 comparisons and exactly 15 insertions.
- The original data is kept as an independent deep copy of the list, which makes Reset and cross-algorithm comparison possible without regenerating values.
