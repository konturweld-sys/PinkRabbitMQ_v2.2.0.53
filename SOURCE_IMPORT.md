# PinkRabbitMQ 2.2.0.53 — исходники и сборка

## Происхождение

- Upstream: https://github.com/BITERP/PinkRabbitMQ
- Tag: `prmq_53`
- Неизменяемый upstream commit: `44581f36257ac5d6cc9f23410e92b6ee932252a6`
- Лицензия upstream: MIT — `upstream/PinkRabbitMQ-v2.2.0.53/LICENSE`
- Оригинальные уведомления об авторских правах и лицензии сторонних библиотек сохранены.

## Состав

- C++ реализация Native API 1С: `src/`
- Заголовки 1C Native API: `src/addin/`
- AMQP-CPP: `src/amqpcpp/`
- Используемые заголовки JSON и date: `src/nlohmann/`, `src/date/`
- Windows adapter и проект Visual Studio: `src/windows/`, `windows/`
- Исходные тесты и конфигурационные шаблоны: `test/`, `windows/tests/`
- Лицензии: `LICENSE`, `licenses/`

## Восстановление зависимостей Windows x64

Проект использует POCO headers, OpenSSL 3.3.0 headers и 18 библиотек из того же upstream tag. Они не дублируются в Git, а восстанавливаются скриптом:

```powershell
./scripts/Restore-PinkRabbitMQ-prmq_53-Dependencies.ps1
```

Скрипт проверяет, что tag `prmq_53` разрешается строго в commit `44581f36257ac5d6cc9f23410e92b6ee932252a6`, затем получает только необходимые каталоги. Восстановленные зависимости исключены из Git.

## Сборка

GitHub Actions workflow: `.github/workflows/windows-x64-build.yml`.

- Windows Server 2022
- MSVC v143
- Release / x64
- Версия компоненты: 2.2.0.53
- Проверка результата компиляции и SHA-256
- Интеграционные тесты на RabbitMQ 4.3.2

Последний зафиксированный Gate 1 build:
- Source commit: `4981c1239ecc4bf0125161161155a0c65987ae39`
- DLL SHA-256: `BA5CF3AF07CD7788047EAFB7F52233079481D71F9A108ECE426EB35E9662C69C`
- Размер DLL: 5 951 488 байт
- Artifact ID: `16545241071`
- ZIP SHA-256: `b10c290b8c90bb9de28b0cf2ea63a58ca690f58c2acf8127ff823252ee376403`
- Сборка: успешна; 0 ошибок компилятора, 57 предупреждений.
- Linux integration suite: 32 passed, 2 TLS skipped, 0 failed.

## Gate 1 — фактический runtime

По подтверждению пользователя Gate 1 закрыт на всех трёх целевых платформах:
- PDM — 1С 8.3.12.1529
- EOR — 1С 8.3.27.1859
- ERP — 1С 8.3.27.1859

Проверены локальные подключения сервисных учётных записей к тестовому RabbitMQ vhost и практические сценарии:
- Publisher Confirm: `BasicPublishConfirmed`
- `mandatory=true` и `Basic.Return` с результатом `NO_ROUTE`
- ручное подтверждение доставки `BasicAck`
- корректная UTF-8 кодировка.

Это пользовательское подтверждение фактических проверок в средах PDM, ERP и EOR. Оно не является результатом повторного запуска этих проверок из GitHub Actions.

## Важное замечание о корневом DLL

Корневой `PinkRabbitMQ64.dll` в текущем дереве Git имеет другой Git blob SHA и размер, чем проверенный Gate 1 артефакт. Не использовать его для установки. До замены бинарного файла брать DLL только из artifact ID `16545241071` и проверять SHA-256 по этому документу.

## Publisher Confirms

Контракт метода, параметры, JSON статусы, правила повторной публикации и семантика mandatory описаны в [PUBLISHER_CONFIRMS.md](PUBLISHER_CONFIRMS.md).
