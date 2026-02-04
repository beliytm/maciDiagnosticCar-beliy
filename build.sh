#!/bin/bash

# Автоматически определяем директорию скрипта (работает при любом названии папки)
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$SCRIPT_DIR/build"
APP_PATH="$BUILD_DIR/bin/maciDiagnostic.app"

# Цвета для вывода
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

case "$1" in
    clean)
        echo -e "${YELLOW}Очистка build директории...${NC}"
        rm -rf "$BUILD_DIR"
        echo -e "${GREEN}Готово!${NC}"
        ;;
    configure)
        echo -e "${YELLOW}Конфигурация CMake...${NC}"
        mkdir -p "$BUILD_DIR"
        cd "$BUILD_DIR" && cmake ..
        echo -e "${GREEN}Готово!${NC}"
        ;;
    build|"")
        # Если build папки нет или CMakeCache.txt отсутствует - конфигурируем
        if [ ! -f "$BUILD_DIR/CMakeCache.txt" ]; then
            echo -e "${YELLOW}Build директория не найдена, запускаем configure...${NC}"
            mkdir -p "$BUILD_DIR"
            cd "$BUILD_DIR" && cmake ..
        fi
        
        echo -e "${YELLOW}Компиляция...${NC}"
        cd "$BUILD_DIR" && make
        echo -e "${GREEN}Готово!${NC}"
        ;;
    run)
        if [ -d "$APP_PATH" ]; then
            echo -e "${YELLOW}Запуск приложения...${NC}"
            open "$APP_PATH"
        else
            echo "Приложение не найдено. Сначала выполните: ./build.sh build"
        fi
        ;;
    rebuild)
        echo -e "${YELLOW}Полная пересборка...${NC}"
        rm -rf "$BUILD_DIR"
        mkdir -p "$BUILD_DIR"
        cd "$BUILD_DIR" && cmake .. && make
        echo -e "${GREEN}Готово!${NC}"
        ;;
    *)
        echo "Использование: ./build.sh [команда]"
        echo ""
        echo "Команды:"
        echo "  (пусто)    - Собрать проект (configure если нужно)"
        echo "  build      - Собрать проект"
        echo "  configure  - Только конфигурация CMake"
        echo "  clean      - Удалить build директорию"
        echo "  rebuild    - Полная пересборка (clean + configure + build)"
        echo "  run        - Запустить приложение"
        ;;
esac
