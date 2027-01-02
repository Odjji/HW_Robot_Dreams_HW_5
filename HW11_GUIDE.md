# 📚 Покроковий посібник та детальний розбір ДЗ 11: Тестовий застосунок на Qt/QML

## 1. Архітектурний огляд проєкту

Домашнє завдання 11 додає до наскрізного проєкту четвертого споживача бібліотеки ядра — **Графічний тестовий застосунок на Qt 6 / QML (`qt_test_app`)**.

### Головні архітектурні принципи:
1. **Чистота бібліотеки ядра (`core`):**
   - Бібліотека ядра залишається чистою C++17 бібліотекою без жодної залежності від Qt, графіки чи файлового вводу-виводу.
   - Бібліотека збирається та покривається юніт-тестами (`unit_test`) незалежно від наявності Qt у системі.
2. **C++ Адаптер (`CoreTestAdapter`):**
   - Усі зв'язки між QML та бібліотекою ядра відбуваються через клас-адаптер `CoreTestAdapter : public QObject`.
   - QML **не містить жодної формули** чи правила вибору — вся математика знаходиться виключно у ядрі.
   - Адаптер гарантує реактивну інвалідацію: будь-яка зміна вхідних даних ховає застарілий результат з екрана та схемы до наступного виклику розрахунку.
3. **Опціональний пошук Qt у CMake:**
   - Пошук Qt виконується через `find_package(Qt6 COMPONENTS Quick QuickControls2 QUIET)`.
   - Якщо Qt не знайдено (наприклад, у Docker-контейнері або на CI), збірка ядра, CLI-застосунку та тестів проходить успішно без помилок.

---

## 2. Структура файлів проєкту (`qt_test_app/`)

```text
E:\C++HW\HW_11\
├── include/                   (Чисті заголовки ядра: core.h, types.h, trajectory.h)
├── src/                       (Чистий C++ код ядра: core.cpp, main.cpp, adapter_logic.cpp)
├── tests/                     (Юніт-тести GoogleTest: test_main.cpp)
├── qt_test_app/               (НОВИЙ модуль ДЗ 11)
│   ├── CMakeLists.txt         (Налаштування Qt6 цілі qt_add_executable та qt_add_qml_module)
│   ├── core_test_adapter.h    (Заголовок C++ адаптера QObject із Q_PROPERTY та Q_INVOKABLE)
│   ├── core_test_adapter.cpp  (Реалізація валідації, розрахунку та передачі в QML)
│   ├── main.cpp               (Головна точка входу, реєстрація adapter у QQmlContext)
│   └── main.qml               (Графічний інтерфейс Qt Quick Controls + візуалізація Canvas)
├── CMakeLists.txt             (Головний CMake з необов'язковим find_package Qt6)
└── README.md                  (Оновлений опис залежностей та команд збірки)
```

---

## 3. Детальний розбір функцій та модулів коду

### A. C++ Адаптер (`qt_test_app/core_test_adapter.h` та `core_test_adapter.cpp`)

#### 1. Реактивні властивості `Q_PROPERTY`:
- `altitude`, `windX`, `windY`, `trajectoryModel` — вхідні дані з полем `NOTIFY inputDataChanged`.
- `hasResult` — прапорець наявності розрахованого результату (`NOTIFY hasResultChanged`).
- `errorMessage` — текст помилки валідації (`NOTIFY errorMessageChanged`).
- `calculationResult` — `QVariantMap` з результатами (точка влучання, точка скиду, боєприпас, знищені цілі, чистий виграш, радіус ураження).
- `targetList` — `QVariantList` структур `QVariantMap` із координатами та типом для відмалювання цілей у QML.

#### 2. Ключові методи класу:
- `bool addTarget(double x, double y, double hp, const QString &typeStr)`:
  - Валідує міцність `hp > 0`.
  - Конвертує текстовий тип (`"LOGISTICS"`, `"TANK"`...) у C++ enum `TargetType`.
  - Обчислює цінність цілі через `get_target_value(...)`.
  - Створює об'єкт `Target(Position_2D(x,y), hp, type, val)` і додає у вектор `m_targets`.
  - Скидає старий результат через `resetCalculationResult()`.
- `void clearTargets()`:
  - Очищає вектор `m_targets` та скидає результат.
- `bool calculate()`:
  - Перевіряє, чи є цілі у списку `m_targets`. Якщо ні — встановлює помилку `"Розрахунок неможливий: немає жодної цілі"`.
  - Формує вектор доступних боєприпасів (`Frag`, `HE`, `HEAT`).
  - Створює об'єкт балістики (`HoverTrajectory` або `ForwardTrajectory`).
  - Викликає `calculate_best_solution(...)` з ядра.
  - Формує `QVariantMap` для QML та випускає сигнали оновлення інтерфейсу.


---

### B. Точка входу C++ (`qt_test_app/main.cpp`)

```cpp
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include "core_test_adapter.h"

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;

    // Створюємо C++ Адаптер та реєструємо його у контексті QML під іменем "adapter"
    CoreTestAdapter adapter;
    engine.rootContext()->setContextProperty("adapter", &adapter);

    engine.loadFromModule("TestAppModule", "main");
    return app.exec();
}
```

---

### C. Інтерфейс користувача та Canvas (`qt_test_app/main.qml`)

#### 1. Форма введення (Ліва панель):
- `TextField` для висоти та складових вітру. Зв'язана з сетерами через `onEditingFinished`.
- `ComboBox` для вибору моделі траєкторії (`hover` / `forward`).
- Поля введення координат $X, Y, HP$ та `ComboBox` вибору типу цілі.
- Кнопки **"Додати ціль"**, **"Очистити цілі"** та **"РОЗРАХУВАТИ"**.
- `GroupBox` з текстовим виведенням результатів розрахунку (значення з 2 знаками після крапки через `.toFixed(2)`).

#### 2. Малювання на `Canvas` (Права панель):
- **Синхронізація:** Приймає сигнали `onInputDataChanged`, `onResultChanged`, `onTargetListChanged` та викликає `canvas.requestPaint()`.
- **Автомасштаб (Bounding Box):**
  - Обчислює мінімальні й максимальні координати всіх цілей, точки влучання з радіусом $R$ та точки скиду.
  - Обчислює єдиний масштабний коефіцієнт $S = \min(S_x, S_y)$, щоб коло ураження не перетворювалося на еліпс.
- **Інверсія осі Y:**
  - $Y_{screen} = \text{height} - \text{margin} - (Y_{meter} - Y_{min}) \cdot S$ (вісь $Y$ дивиться ВГОРУ).
- **Візуальні примітиви:**
  - **Цілі:** Малюються відповідними кольорами (помаранчеве коло для PERSONNEL, зелений квадрат для LOGISTICS, синій трикутник для APC, червоний квадрат для TANK, фіолетовий ромб для RADAR).
  - **Точка влучання:** Червоний хрестик.
  - **Коло ураження:** Напівпрозоре червоне коло радіусом $R \cdot S$.
  - **Точка скиду:** Синій маркер.
  - **Вітер:** Стрілка напрямку та величини вітру у лівому верхньому кутку.
  - **Легенда:** Прямокутник підказок типів у правому верхньому кутку.

---

## 4. Команди для збирання та запуску

```bash
# Збірка проєкту з Qt
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build

# Запуск Qt-застосунку під Windows / Linux
./build/qt_test_app/qt_test_app
```
