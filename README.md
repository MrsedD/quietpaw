<a name="english"></a>

<p align="center">
  <img src="./quietpaw.png" width="96" height="96" alt="A smiling gray pixel cat">
</p>

<h1 align="center">QuietPaw</h1>

<p align="center">
  A Windows utility that turns down loud audio peaks and gradually restores the previous volume.
</p>

<p align="center">
  <a href="#english">English</a> / <a href="#russian">Русский</a>
</p>

## How it works

QuietPaw monitors audio peaks on the selected output device. When a peak crosses the threshold, the app lowers that device's overall volume. Once the peak subsides, it gradually restores the previous level.

The threshold measures signal amplitude. The resulting Windows volume depends on how far the peak exceeds that threshold and on the volume before QuietPaw stepped in.

## Features

- **Adjust the threshold with the slider or keyboard.** Click the percentage to type a value. Press Enter to apply or Esc to cancel.
- **Blue peak meter.** The bar beneath the threshold slider shows the audio peak while the limiter is on. Under **Settings → Level meter**, choose the incoming peak or the peak after attenuation by QuietPaw.
- **Choose what to monitor.** Pick the default Windows output or a specific device. Monitor the highest peak across all channels or a single channel. QuietPaw adjusts the overall volume of the selected device.
- **Save threshold presets.** Save the current threshold and give it a name such as Night or Day. Right-click a preset to rename or delete it. Deletion requires confirmation. Each preset stores only the threshold.
- **Control QuietPaw from the system tray.** Open the panel, toggle the limiter, or exit from the cat icon.
- **Position the panel.** Drag it, keep it on top, or dock it to the taskbar.
- **Choose how it starts.** In **Settings**, you can start QuietPaw with Windows and separately choose whether the limiter turns on when the app launches.

## Release 0.1.3

The release includes two ZIPs, each with Standard and P builds. See [release notes](./Release-v0.1.3.md).

- **C#** fixes repeated attenuation caused by rounded volume updates from YASB.
- **C++ x64** is experimental. In the idle test, private working set was about 3.2 MiB versus 7.6 MiB for C#. Some controls and dialog frames differ visually. See [C++ source and build instructions](./C%2B%2B%20release/README.md).

## Choose a version

| Version | Peak threshold range | When to use it |
| --- | --- | --- |
| **0.1.3** | 1–100% of maximum amplitude, linear scale | When you want the full threshold range |
| **0.1.3P** | 0.1–25% of maximum amplitude, logarithmic scale | When the standard range is too high and you want finer control at low peak levels |

Both versions show **1–100** on the slider. In 0.1.3P, those positions cover a quieter range. Position **50** corresponds to a threshold of about **1.54%** of maximum amplitude in 0.1.3P and **50%** in 0.1.3.

## Interface languages

**English** is the default. Choose **Русский** under **Settings → Language** to switch to Russian. The change takes effect immediately and is kept after restart.

## Getting started

1. Run the EXE for your preferred version. The app does not require a separate installer.
2. Select an audio output and set the threshold.
3. Click **On** to enable the limiter.

When switching builds, exit the running copy from the system tray first.

**Platform:** Windows. C# was tested on Windows 10 22H2 with .NET Framework 4.8.1. C++ requires Windows x64 with UCRT. QuietPaw uses Windows Core Audio.

## Credits

QuietPaw was inspired by [Sound Lock 1.3.2](https://www.3appes.com/sound-lock/), the original Windows volume limiter by **3 APPES Ltd.** QuietPaw is an independent implementation.

---

<a name="russian"></a>

## Русский

[English](#english) / [Русский](#russian)

## Как это работает

QuietPaw следит за пиками сигнала на выбранном устройстве вывода. Когда пик превышает заданный порог, приложение снижает общую громкость этого устройства. После пика оно постепенно возвращает её к прежнему уровню.

Порог задаётся по амплитуде аудиосигнала. Процент громкости в микшере Windows зависит от того, насколько сильно пик превысил порог, и от уровня устройства до срабатывания.

## Возможности

- **Порог с клавиатуры или ползунком.** Нажмите на число рядом с порогом и введите значение. Enter применяет его, Esc отменяет ввод.
- **Синяя шкала пика.** Полоса под ползунком показывает пиковый уровень, пока ограничитель включён. В **Настройки → Шкала уровня** можно выбрать исходящий пик или пик с учётом приглушения QuietPaw.
- **Выбор устройства вывода.** Можно следить за устройством Windows по умолчанию или выбрать конкретные наушники, колонки либо другой доступный выход.
- **Выбор канала.** Можно учитывать самый громкий пик среди всех каналов или следить за одним каналом. Ограничение применяется к общей громкости выбранного устройства.
- **Пресеты порога.** Сохраните текущий порог под названием «Пресет 1», «Пресет 2» и так далее. Например, можно сделать отдельные настройки «Ночной» и «Дневной». Правый клик по пресету открывает переименование и удаление с подтверждением. Из параметров звука пресет запоминает только порог.
- **Управление из трея.** Через значок кота можно открыть панель, переключить ограничитель или выйти из приложения.
- **Режим окна.** Панель можно перетаскивать, закрепить поверх окон или привязать к панели задач.
- **Настройки запуска.** В меню **Settings** можно включить запуск вместе с Windows и отдельно выбрать, должен ли ограничитель включаться при старте приложения.

## Релиз 0.1.3

Подготовлены два ZIP, в каждом обычная и P-версия. Подробнее в [описании релиза](./Release-v0.1.3.md).

- **C#** исправляет повторное приглушение из-за округлённых значений громкости от YASB.
- **C++ x64** — экспериментальная сборка. В простое приватная физическая память на стенде составила около 3,2 МиБ против 7,6 МиБ у C#. Есть визуальные отличия элементов и рамок диалогов. См. [исходники и инструкцию сборки](./C%2B%2B%20release/README.md).

## Какую версию выбрать

У обеих версий одинаковые возможности. Отличается чувствительность шкалы порога.

| Версия | Диапазон порога | Когда выбрать |
| --- | --- | --- |
| **0.1.3** | 1–100% максимальной амплитуды, линейная шкала | Если нужен полный диапазон порогов |
| **0.1.3P** | 0,1–25% максимальной амплитуды, логарифмическая шкала | Если обычный диапазон для вас слишком высокий и нужна более точная настройка при низких пиках |

Обе версии показывают на ползунке значения от **1 до 100**. В P-версии эти положения распределены по более тихому диапазону. Например, положение **50** соответствует пику около **1,54%** максимальной амплитуды, а в обычной версии — **50%**.

## Языки интерфейса

- **English** — язык по умолчанию.
- **Русский** — выбирается в **Settings → Language**.

Язык применяется сразу и запоминается после перезапуска.

## Запуск

1. Запустите EXE выбранной версии. Отдельный установщик приложения не нужен.
2. Выберите устройство вывода и задайте порог.
3. Нажмите **On**, чтобы включить ограничитель.

При переходе на другую сборку сначала закройте текущую через **Exit** в трее.

**Платформа:** Windows. C# проверен на Windows 10 22H2 с .NET Framework 4.8.1. Для C++ нужна Windows x64 с UCRT. Для работы со звуком QuietPaw использует Windows Core Audio.

## Благодарности

Идею QuietPaw подсказал [Sound Lock 1.3.2](https://www.3appes.com/sound-lock/) — оригинальный ограничитель громкости Windows от **3 APPES Ltd.** QuietPaw разработан отдельно.

