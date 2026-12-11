# Исходники PinkRabbitMQ 2.2.0.53

## Назначение

Здесь находится поддерживаемая нами исходная база компоненты внешнего соединения 1С с RabbitMQ для Windows x64. В проект внесены изменения для надёжной публикации сообщений с Publisher Confirms и обязательной маршрутизацией.

## Что реализовано

- Сохранён прежний метод `BasicPublish` без изменения его поведения.
- Добавлен `BasicPublishConfirmed(exchange, routingKey, message, flags, persist, arguments, mandatory)`.
- Новый метод использует publisher confirms и обрабатывает `Basic.Return` при `mandatory=true`.
- Возвращается JSON-результат: `confirmed`, `returned`, `nack`, `lost`, `timeout`, `error` и другие диагностические статусы.
- Поддерживаются `MessageId` и `CorrelationId`; UTF-8 проверен.
- Сохранены тесты, проект Visual Studio, исходники зависимостей-заголовков и лицензии.

## Структура

- `src/` — C++ реализация Native API 1С и AMQP-клиент.
- `src/addin/` — интерфейсы и заголовки Native API 1С.
- `src/amqpcpp/` — AMQP-CPP.
- `src/date/`, `src/nlohmann/` — используемые заголовочные библиотеки.
- `src/windows/`, `windows/` — Windows-адаптер и проект Visual Studio.
- `test/`, `windows/tests/` — тесты.
- `linux/` — сборочная конфигурация для интеграционных тестов.
- `package/MANIFEST.XML` — манифест поставки Windows x64.
- `LICENSE`, `licenses/` — лицензии исходного проекта и сторонних компонентов.

## Происхождение

Базовый проект: https://github.com/BITERP/PinkRabbitMQ  
Тег: `prmq_53`  
Зафиксированный upstream commit: `44581f36257ac5d6cc9f23410e92b6ee932252a6`.

Это импортированная и поддерживаемая копия исходников с нашими изменениями. Сторонние лицензии сохранены. Документация исходного проекта, не относящаяся к сборке и поддержке нашей версии, удалена.

## Сборка Windows x64

Требуются Windows Server 2022/Windows 10 или новее, Visual Studio Build Tools с MSVC v143 и Git.

Из корня репозитория выполните в PowerShell:

```powershell
./Исходники/Restore-PinkRabbitMQ-prmq_53-Dependencies.ps1
msbuild ./Исходники/windows/WindowsAddin/WindowsAddin.vcxproj /m /v:minimal /p:Configuration=Release /p:Platform=x64 /p:VersionDef=2.2.0.53 '/p:CompName='
```

Сборка создаёт `Исходники/package/PinkRabbitMQ64.dll`. Скрипт восстанавливает строго зафиксированные зависимости из upstream tag и проверяет commit и состав библиотек.

## Проверка Gate 1

По подтверждению пользователя от 11.12.2026 Gate 1 пройден на:
- PDM — 1С 8.3.12.1529;
- EOR — 1С 8.3.27.1859;
- ERP — 1С 8.3.27.1859.

Проверялись Publisher ACK через `BasicPublishConfirmed`, `mandatory=true` с `Basic.Return / NO_ROUTE`, ручной `BasicAck` потребителя и UTF-8. Это подтверждение пользовательских испытаний в целевых средах, а не утверждение о повторном запуске этих испытаний в CI.

## Проверенная сборка Gate 1

- Конфигурация: Release / x64, MSVC v143.
- Размер DLL: 5 951 488 байт.
- SHA-256 DLL: `BA5CF3AF07CD7788047EAFB7F52233079481D71F9A108ECE426EB35E9662C69C`.
- ZIP SHA-256 предыдущего проверенного артефакта: `b10c290b8c90bb9de28b0cf2ea63a58ca690f58c2acf8127ff823252ee376403`.

При изменении исходников контрольная сумма DLL должна быть проверена заново; нельзя считать новый бинарный файл проверенным только по совпадению номера версии.
