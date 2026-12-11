# PinkRabbitMQ 2.2.0.53 — Windows x64

Репозиторий содержит исходный код компоненты 1С, изменения Publisher Confirms, воспроизводимую сборку MSVC v143 и интеграционные тесты RabbitMQ.

## Основные документы

- [Gate 1 — результаты проверки на PDM, ERP и EOR](GATE1_VERIFICATION.md)
- [Контракт BasicPublishConfirmed](PUBLISHER_CONFIRMS.md)
- [Происхождение исходников, зависимости и сборка](SOURCE_IMPORT.md)
- [Исходный код и проект Visual Studio](upstream/PinkRabbitMQ-v2.2.0.53/)
- [CI Windows x64 и интеграционные тесты](.github/workflows/windows-x64-build.yml)

## Важное замечание о DLL в корне

Файл `PinkRabbitMQ64.dll`, ранее сохранённый в корне репозитория, **не совпадает** с проверенным Gate 1 артефактом и не должен использоваться для установки.

Проверенная сборка Gate 1:
- SHA-256: `BA5CF3AF07CD7788047EAFB7F52233079481D71F9A108ECE426EB35E9662C69C`
- Размер: 5 951 488 байт
- GitHub Actions artifact ID: `16545241071`
- [Страница GitHub Actions](https://github.com/konturweld-sys/PinkRabbitMQ_v2.2.0.53/actions)

До замены корневого бинарного файла скачивайте DLL только из проверенного артефакта Gate 1. Контрольная сумма обязательна.

## Исходники

Исходный код импортирован из BITERP/PinkRabbitMQ, tag `prmq_53`, commit `44581f36257ac5d6cc9f23410e92b6ee932252a6`. Оригинальная лицензия и лицензии сторонних зависимостей сохранены в каталоге upstream.
