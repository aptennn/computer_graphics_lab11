# Быстрый старт для команды: C++ / CLion

Склонируйте общий репозиторий и откройте его папку в CLion.
У каждого свои зависимости и папка сборки: готовые DLL и exe пересылать не нужно.

## Windows: MinGW + vcpkg

1. Установите Git и CLion. В **Settings → Build, Execution, Deployment →
   Toolchains** выберите **MinGW**, поставляемый с CLion.
2. В терминале PowerShell из корня проекта выполните:

   ```powershell
   powershell -ExecutionPolicy Bypass -File scripts/setup.ps1
   ```

   Если CLion установлен не в `C:\Program Files\JetBrains`:

   ```powershell
   powershell -ExecutionPolicy Bypass -File scripts/setup.ps1 -ClionHome 'D:\Apps\CLion'
   ```

3. Дождитесь окончания установки, выполните **Reload CMake Project** и
   запустите цель **lab11_graphics**. Первая установка может занять несколько минут.

Скрипт устанавливает SFML 3, GLEW и пакет OpenGL через vcpkg.
Используется `x64-mingw-dynamic`; библиотеки Visual Studio с MinGW смешивать нельзя.
Если остался кэш старого пустого проекта, выберите **Reset Cache and Reload Project**.

## Mac с Apple Silicon: Apple Clang + Homebrew

1. Установите CLion и инструменты компилятора. В Terminal:

   ```bash
   xcode-select --install
   ```

   Если инструменты уже установлены, повторная установка не нужна.
2. Установите [Homebrew](https://brew.sh/), выполните предложенные установщиком
   шаги добавления `brew` в PATH, затем:

   ```bash
   brew install cmake sfml glew
   ```

   Нужна SFML **3**, а не `sfml@2`. OpenGL отдельно не устанавливается:
   CMake использует системный framework macOS.
3. В CLion выберите системный toolchain **Apple Clang**. В настройках
   **CMake → CMake options** укажите:

   ```text
   -DCMAKE_PREFIX_PATH=/opt/homebrew -DCMAKE_OSX_ARCHITECTURES=arm64
   ```

4. Выполните **Reload CMake Project**, затем запустите **lab11_graphics**.
   CLion и Homebrew должны работать нативно под ARM, без Rosetta.

Проверка из Terminal в корне проекта:

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="$(brew --prefix)" -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build build
./build/lab11_graphics --check
./build/lab11_graphics
```

**Почему на Mac другие шейдеры:** macOS поддерживает OpenGL 2.1 legacy либо
новый Core-профиль, но не Compatibility 3.3. Поэтому CMake автоматически включает
`LAB11_LEGACY_GL`: OpenGL 2.1 и GLSL 1.20 (`attribute`/`varying`).
VBO, uniform, интерполяция цветов и `glDrawArrays` сохраняются; VAO и `glBegin/glEnd`
не используются. Пояснение профилей: [документация SFML](https://www.sfml-dev.org/documentation/3.1.0/structsf_1_1ContextSettings.html).
На Mac с Apple M1 проверены все три режима для четырёхугольника и веера.

## Управление и проверка

Без аргументов откроется четырёхугольник. Для веера укажите `--fan`
в **Run Configuration → Program arguments**.

- `1` — цвет константой в шейдере.
- `2` — цвет через uniform из C++.
- `3` — градиент по цветам вершин.
- `Esc` — выход.

Для проверки добавьте `--check` в **Run Configuration → Program arguments**:
ожидаются три строки `PASS`. Для веера вместе укажите `--fan --check`.
Для обычного запуска уберите только `--check`.

## Что хранить в Git

Коммитим `.cpp`, `.h`, папку `shaders` целиком (включая `legacy`), `CMakeLists.txt`,
`vcpkg.json`, `scripts` и инструкции.
Минимальный `.gitignore` уже исключает зависимости, сборки, локальные настройки
CLion и `.DS_Store`. Настройки Windows и Mac в `.idea` друг другу не пересылаем.

Справка по пакетам Mac: [SFML](https://formulae.brew.sh/formula/sfml),
[GLEW](https://formulae.brew.sh/formula/glew).
