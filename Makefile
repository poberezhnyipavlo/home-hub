DC        := docker compose
DEV       := $(DC) exec hub-dev
BUILD_DIR := .data/build
BIN       := ./$(BUILD_DIR)/hub

.PHONY: help up down logs dev-up configure build run debug shell psql mqtt-sub db-reset

help: ## список команд
	@grep -E '^[a-zA-Z_-]+:.*## ' $(MAKEFILE_LIST) | awk -F':.*## ' '{printf "  %-10s %s\n", $$1, $$2}'

# ---- повний запуск (як на Pi) ----

up: ## зібрати й запустити все: db + mqtt + hub
	$(DC) up -d --build

down: ## зупинити все
	$(DC) --profile dev down

logs: ## логи хабу
	$(DC) logs -f hub

# ---- розробка ----

dev-up: ## db + mqtt + контейнер для розробки
	$(DC) --profile dev up -d db mqtt --build hub-dev

$(BUILD_DIR)/build.ninja:
	$(DEV) cmake -S . -B $(BUILD_DIR) -G Ninja -DCMAKE_BUILD_TYPE=Debug

configure: ## примусово переконфігурувати cmake
	$(DEV) cmake -S . -B $(BUILD_DIR) -G Ninja -DCMAKE_BUILD_TYPE=Debug

build: $(BUILD_DIR)/build.ninja ## зібрати (cmake сам, якщо ще не було)
	$(DEV) cmake --build $(BUILD_DIR)

run: build ## зібрати й запустити (Ctrl+C — зупинка)
	$(DEV) $(BIN)

debug: build ## зібрати й запустити під gdb
	$(DEV) gdb $(BIN)

shell: ## консоль у контейнері розробки
	$(DEV) bash

# ---- дані ----

psql: ## консоль бази
	$(DC) exec db psql -U hub -d hub

mqtt-sub: ## дивитися все, що летить у home/#
	$(DC) exec mqtt mosquitto_sub -v -t 'home/#'

db-reset: ## ВИДАЛИТИ всі дані бази й створити схему наново
	@read -p "Видалити .data/db? [y/N] " answer && [ "$$answer" = "y" ]
	$(DC) --profile dev down
	rm -rf .data/db
	$(DC) up -d db