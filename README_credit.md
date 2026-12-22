# Модель расчета платежей по кредитным продуктам
Глазунов Илья Александрович, УИБО-04-25. Учебный модуль C++17 для mal-corp/rest-c.
Исходная версия: ecd9a1734ce8bc9ba4f27c028f2a1679d1aed6f4 (MIT).

## Сборка
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```
macOS без CMake: `xcrun clang++ -std=c++17 -pthread main.cpp -lsqlite3 -o rest_server`.
Windows: CMake + MSVC и Windows 10/11 SDK. Сервер компонуется с winsqlite3.lib и использует системную winsqlite3.dll. При использовании другого компилятора требуется установленный пакет SQLite3 с заголовками и CMake-конфигурацией. Для запуска сервера запустите build/rest_server (Windows build/Release/rest_server.exe) из корня проекта. Сервер слушает только 127.0.0.1:8080. Откройте frontend/index.html. Учебные логины user1/user1, admin1/admin1, owner1/owner1. Используйте изолированную локальную БД; не размещайте исходный учебный сервер в интернете.

## API
POST /api/v1.1/works/calc-individual (Bearer-токен).
Аннуитет: `{"mode":1,"payment_type":1,"principal":120000,"annual_rate_percent":12,"term_months":12}`.
Дифференцированные: замените payment_type на 2.
Обратный расчёт: `{"mode":2,"payment_type":2,"max_monthly_payment":11200,"annual_rate_percent":12,"term_months":12}`.
mode по умолчанию 1; допустимы только 1 и 2. Сумма 0,01–1e9, лимит 1–1e9, срок 1–360 целых месяцев, ставка 0 или 0,01–100% годовых. Строгий плоский JSON из числовых полей, не более 4096 байт. HTTP 400 для некорректных данных, 401 без токена.
Результат: первый и последний платёж, полная сумма выплат, переплата; в обратном режиме — максимальная сумма с ограничением 1e9 и признаком principal_capped.
Расчёт теоретический: постоянная номинальная ставка, равные периоды, без страхования, комиссий, досрочного погашения и помесячного округления. Не банковский офер.
## Проверка отдельно от REST
```sh
c++ -std=c++17 tests/test_credit.cpp -o credit_tests
./credit_tests
c++ -std=c++17 tests/credit_cli.cpp -o credit_cli
echo '{"payment_type":1,"principal":120000,"annual_rate_percent":12,"term_months":12}' | ./credit_cli
```
GET /api/v1.1/admin/run-tests: 20 исходных + 43 модульных проверки; доступ admin/owner.
GitHub Actions: каждый push/PR проверяется на Linux и Windows. Ручной запуск workflow_dispatch включает также macOS. Выполняются сборка CMake, CTest (43 проверки) и HTTP-проверка через tests/ci_smoke.py: запуск сервера с новой БД, проверка доступности, авторизации, корректных и ошибочных расчётов, встроенных 63 тестов. Результаты CI доступны на вкладке Actions.

Для самостоятельного запуска HTTP-проверки после сборки: `python tests/ci_smoke.py build`. Требуется свободный порт 8080. Скрипт использует временную БД.
