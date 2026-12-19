# Схеми

Нотатка з пінами, таймінгами 1-Wire і формулою такту: [README.md](README.md).

## Хто з ким говорить

Датчик і екран сидять на різних шинах. Майстер лише пише в SSD1306. Зворотного читання регістрів панелі в прошивці немає.

```mermaid
flowchart LR
  sensor["DS18B20"]
  mcu["STM32F446RET6"]
  subgraph i2cbus["I2C1, 400 кГц, PB8 SCL, PB9 SDA"]
    oled["SSD1306<br/>128×64, адреса 0x3C"]
  end
  mcu -->|"скидання, біти, команди 0xCC 0x44 0xBE<br/>1-Wire, PA10"| sensor
  sensor -->|"presence і байти scratchpad<br/>1-Wire, PA10"| mcu
  mcu -->|"команди 0x00 і дані 0x40, I2C"| oled
```

`PA10` — відкритий стік. Відпущена лінія читається як одиниця, коли її тримає зовнішня підтяжка.

## Один прохід циклу

Після `No sensor` цикл чекає 1 с і починає знову. Після вдалого читання або `Read error` пауза 250 мс.

```mermaid
flowchart TD
  start["Початок ітерації"]
  conv["ds18b20_start_conversion"]
  present{"Presence?"}
  nosensor["Екран: DS18B20 / No sensor<br/>HAL_Delay 1000 мс"]
  wait750["HAL_Delay 750 мс"]
  read["ds18b20_read_raw"]
  ok{"Presence і CRC?"}
  show["Екран: Temperature / рядок °C"]
  rderr["Екран: DS18B20 / Read error"]
  wait250["HAL_Delay 250 мс"]
  start --> conv --> present
  present -->|"ні"| nosensor --> start
  present -->|"так"| wait750 --> read --> ok
  ok -->|"так"| show --> wait250 --> start
  ok -->|"ні"| rderr --> wait250 --> start
```

На старті, до циклу, екран уже показує `DS18B20` / `Wait...`. Цей кадр діаграма не повторює.

## Читання температури

Умова діаграми: presence є і на старті перетворення, і на читанні, CRC восьми байт збігається з дев’ятим. Шлях `No sensor` і `Read error` тут не показані. Помилка запису в SSD1306 теж не показана: код її не читає і чекає `HAL_MAX_DELAY`.

```mermaid
sequenceDiagram
  participant App as "main"
  participant OW as "ds18b20, PA10"
  participant S as "DS18B20"
  participant OLED as "SSD1306"
  App->>OW: start_conversion, IRQ вимкнені
  OW->>S: reset 480 мкс, presence
  OW->>S: 0xCC Skip ROM, 0x44 CONVERT T
  OW-->>App: true, IRQ відновлені
  App->>App: HAL_Delay 750 мс
  App->>OW: read_raw, IRQ вимкнені
  OW->>S: reset, presence
  OW->>S: 0xCC, 0xBE, 9 байт
  OW-->>App: raw, CRC ок
  App->>App: tenths = raw * 10 / 16
  App->>OLED: Temperature і рядок, I2C1
```

Сире `raw` — два молодші байти scratchpad, молодший байт першим. У рядок воно йде як `raw * 10 / 16`: цілі градуси і одна десята.
