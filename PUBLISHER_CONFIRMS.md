# Publisher Confirms, mandatory и Basic.Return

## Назначение

Для надёжной публикации добавлен отдельный метод Native API 1С:

`BasicPublishConfirmed(exchange, routingKey, message, livingTime, persist, arguments, mandatory)`

Старый `BasicPublish` сохранён без изменения поведения. Он продолжает использовать транзакционный канал. Новый метод использует канал чтения/потребителя, отдельный от транзакционного канала старого BasicPublish. Это позволяет совместно использовать publisher confirms и BasicConsume, не смешивая AMQP transactions и publisher confirms.

## Параметры

| Параметр | Тип | Описание |
|---|---|---|
| `exchange` | Строка | Имя exchange; пустая строка — default exchange |
| `routingKey` | Строка | Ключ маршрутизации |
| `message` | Строка | Тело сообщения |
| `livingTime` | Число | Зарезервированный параметр, как в BasicPublish |
| `persist` | Булево | Сохранять сообщение на диске |
| `arguments` | Строка | Необязательные заголовки в JSON |
| `mandatory` | Булево | Требовать маршрутизацию минимум в одну очередь; по умолчанию Истина |

Метод вызывается как функция и возвращает JSON-строку с результатом публикации.

## Пример на встроенном языке 1С

Передавать собственный стабильный MessageId предпочтительно: для каждой новой логической публикации задавайте новый уникальный ID, а при повторе той же публикации после неопределённого исхода используйте прежний ID.

```bsl
Клиент.MessageId = "PDM:073d8012-f419-11f1-b9bd-0ae0afe901b3:v1";

РезультатJSON = Клиент.BasicPublishConfirmed(
    ИмяОбмена,
    КлючМаршрутизации,
    ТелоСообщения,
    0,
    Истина,
    "{}",
    Истина
);
```

Если свойство `MessageId` не задано, компонента создаёт уникальный идентификатор и возвращает его в JSON как `messageId`.

## Формат результата

Успешная публикация с обязательной маршрутизацией:

```json
{
  "status": "confirmed",
  "messageId": "PDM:...:v1",
  "mandatory": true,
  "publisherConfirmed": true,
  "routed": true,
  "outcomeCertain": true,
  "returnCode": null,
  "returnText": "",
  "connectionLost": false
}
```

### Значения status

| status | Значение | Можно считать опубликованным? |
|---|---|---|
| `confirmed` | Получен Publisher ACK. При mandatory=true сообщение не было возвращено и маршрутизировано минимум в одну очередь. | Да |
| `returned` | Получен Publisher ACK, но брокер вернул сообщение через Basic.Return: нет подходящей очереди. | Нет |
| `nack` | Брокер явно отклонил публикацию через Publisher NACK. | Нет |
| `lost` | Подтверждение потеряно из-за ошибки канала/соединения. Исход неопределён. | Нет |
| `timeout` | Подтверждение не получено за timeout соединения. Исход неопределён. | Нет |
| `error` | Ошибка ожидания подтверждения. Исход неопределён. | Нет |
| `confirm_select_error` | Не удалось включить confirm mode. | Нет |

Дополнительные поля:

- `publisherConfirmed`: `true` при ACK, включая случай `returned`; `false` при NACK; `null`, если подтверждение не получено.
- `routed`: `true` при ACK и mandatory=true без Basic.Return; `false` при Basic.Return; `null`, если маршрутизация не проверялась или результат неизвестен.
- `returnCode`, `returnText`: код и текст AMQP Basic.Return, например `312 / NO_ROUTE`.
- `outcomeCertain`: указывает, получен ли однозначный ACK/NACK.
- `connectionLost`: признак потери канала/соединения.

## Правила интерпретации

1. Publisher ACK означает, что RabbitMQ принял публикацию. Он сам по себе не означает, что потребитель получил или обработал сообщение.
2. Сочетание Publisher ACK + mandatory=true + отсутствие Basic.Return означает, что сообщение маршрутизировано минимум в одну очередь.
3. `returned` — это не NACK: брокер принял публикацию, но не нашёл подходящую очередь.
4. После `lost`, `timeout` или `error` состояние канала подтверждений считается неопределённым. До следующей публикации необходимо повторно вызвать `Connect`.
5. При повторе после неопределённого исхода следует передавать тот же MessageId и обеспечивать идемпотентность на стороне потребителя. Не следует помечать такую запись как Published.
6. При `mandatory=false` ACK не доказывает маршрутизацию; поле `routed` будет `null`.

## Проверки

GitHub Actions выполняет:

- сборку Windows x64 Release с MSVC v143;
- интеграционные тесты на RabbitMQ 4.3.2;
- проверки ACK, Basic.Return / NO_ROUTE, NACK при reject-publish, а также совместимости старого BasicPublish после использования нового метода.
- совместимости publisher confirms с уже активным BasicConsume на том же канале чтения.

Результаты последнего прогона фиксируются в [GitHub Actions](https://github.com/konturweld-sys/PinkRabbitMQ_v2.2.0.53/actions).
