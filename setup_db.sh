#!/bin/bash

# Скрипт автоматической установки и настройки БД для Лаб. работы №6

echo "Лабораторная работа №6: Установка базы данных"
echo "Тема: Биржа долгов в общежитии"
echo ""

# Проверка, запущен ли PostgreSQL
echo "Проверка статуса PostgreSQL..."
if ! systemctl is-active --quiet postgresql; then
    echo "⚠ PostgreSQL не запущен. Попытка запуска..."
    sudo systemctl start postgresql
    if [ $? -ne 0 ]; then
        echo "❌ Не удалось запустить PostgreSQL. Проверьте установку."
        exit 1
    fi
fi

echo "✅ PostgreSQL запущен"

# Создание базы данных
echo ""
echo "Создание базы данных и таблиц..."
sudo -u postgres psql -f sql/schema.sql

if [ $? -ne 0 ]; then
    echo "❌ Ошибка при создании схемы БД"
    exit 1
fi

echo "✅ Схема базы данных создана"

# Заполнение тестовыми данными
echo ""
echo "Заполнение базы данных тестовыми данными..."
sudo -u postgres psql -f sql/seed_data.sql

if [ $? -ne 0 ]; then
    echo "❌ Ошибка при заполнении данными"
    exit 1
fi

echo "✅ Тестовые данные добавлены"

# Проверка таблиц
echo ""
echo "Проверка созданных таблиц..."
sudo -u postgres psql -d dorm_debts -c "\dt"

echo ""
echo "База данных успешно настроена!"
echo ""
echo "Теперь можно скомпилировать и запустить программу:"
echo "  cd build"
echo "  cmake .."
echo "  make"
echo "  ./dorm_debts"
echo ""
