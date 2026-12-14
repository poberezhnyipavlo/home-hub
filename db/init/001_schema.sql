-- Схема хабу. Виконується лише при першому старті з порожньою .data/db
-- (змінив файл — make db-reset).

CREATE
EXTENSION IF NOT EXISTS timescaledb;

-- Плата (вузол). name — те, що вузол сам про себе каже, напр. "bath-1".
CREATE TABLE devices
(
    id               BIGINT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    name             TEXT        NOT NULL UNIQUE,
    firmware_version TEXT,
    last_seen_at     TIMESTAMPTZ,
    created_at       TIMESTAMPTZ NOT NULL DEFAULT now()
);

-- Фізичний датчик на платі: "radar", "light", "dht".
-- На одній платі імена датчиків унікальні, на різних — можуть повторюватися.
CREATE TABLE sensors
(
    id         BIGINT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    device_id  BIGINT      NOT NULL REFERENCES devices (id),
    name       TEXT        NOT NULL,
    model      TEXT,
    created_at TIMESTAMPTZ NOT NULL DEFAULT now(),
    UNIQUE (device_id, name)
);

-- Виміри: кожне число — окремий рядок.
-- Первинний ключ (sensor_id, name, time):
--   * той самий вимір двічі не запишеться (повтор повідомлення при QoS 1);
--   * він же — індекс під типовий запит «метрика датчика за період»;
--   * TimescaleDB вимагає, щоб унікальні ключі містили колонку часу — вона тут є.
CREATE TABLE metrics
(
    time      TIMESTAMPTZ      NOT NULL,
    sensor_id BIGINT           NOT NULL REFERENCES sensors (id),
    name      TEXT             NOT NULL,
    value     DOUBLE PRECISION NOT NULL,
    PRIMARY KEY (sensor_id, name, time)
);

-- Перетворюємо на hypertable: дані автоматично діляться на шматки (chunks) за часом.
SELECT create_hypertable('metrics', by_range('time', INTERVAL '7 days'));
