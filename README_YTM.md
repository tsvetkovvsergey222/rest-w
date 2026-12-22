# Калькулятор доходности облигаций к погашению
Учебный проект на C++17 на основе mal-corp/rest-c (коммит ecd9a1734ce8bc9ba4f27c028f2a1679d1aed6f4). Исходная лицензия сохранена. 
ВАЖНО: это учебный сервер, не используйте его в интернете и не вводите реальные пароли. В исходнике имеются преднамеренные недостатки RBAC. При запуске он слушает 0.0.0.0:8080; используйте изолированную сеть.

## Сборка
Из корня проекта:
macOS: установить Xcode Command Line Tools (xcode-select --install); при наличии CMake 3.14+:
```sh
cmake -S . -B build
cmake --build build
./build/rest_server
```
Без CMake на Mac: `clang++ -std=c++17 -pthread main.cpp -lsqlite3 -o rest_server && ./rest_server`.
Windows: установить Visual Studio Build Tools с C++ и CMake, затем в Developer PowerShell:
```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\Release\rest_server.exe
```
Если SQLite не загрузилась, использовать 64-разрядную sqlite3.dll соответствующей архитектуры рядом с exe; Windows 10+ также поддерживается встроенная winsqlite3.dll исходным загрузчиком. Запускать из корня проекта для data/rest.db.
Linux: необходимы компилятор C++17, CMake, libsqlite3-dev. 
Открыть frontend/index.html в браузере (локальный файл), выбрать Login, затем «calc individual»; заменить входные параметры, отправить. Сайт обращается по HTTP на localhost:8080.
Сервер создаёт демонстрационные учётные записи (имя равно паролю): user1, admin1, owner1. Только для локального учебного запуска.

## Параметры
Режим 1 — расчет номинальной годовой YTM в процентах по цене. Режим 2 — расчет цены по YTM. Общие поля: mode (1/2), face_value [0.01; 10^9], coupon_rate_percent [0;100], payments_per_year (1,2,4,12), periods (целое 1..120). Дополнительно ровно одно поле: purchase_price (режим 1; в интервале цен при YTM −50..100%), target_ytm_percent (режим 2, −50..100). Результат: mode, bond_price, ytm_percent, coupon_payment. Фиксированный купон, равные периоды, покупка на купонную дату, без налогов, комиссий, НКД, амортизации. Не инвестиционная рекомендация.
Пример:
```json
{"mode":1,"face_value":1000,"coupon_rate_percent":8,"payments_per_year":2,"periods":4,"purchase_price":964.5404949583764}
```
POST /api/v1.1/works/calc-individual (Bearer token), результат YTM ≈ 10%.
GET /api/v1.1/works/history-individual — история пользователя (в исходной архитектуре обе истории используют общую таблицу works).
GET /api/v1.1/admin/run-tests — 20 исходных + 20 собственных тестов (admin/owner).
Самостоятельные тесты: `g++ -std=c++17 tests/test_ytm.cpp -o test_ytm && ./test_ytm` либо Clang; MSVC: `cl /std:c++17 /EHsc tests\test_ytm.cpp /Fe:test_ytm.exe`.
HTTP тесты: остановить сервер, затем `python3 tests/http_checks.py /абсолютный/путь/rest_server ytm evidence`; создаётся временная БД, существующие данные не затрагиваются. Не использовать на уже работающем сервере.
