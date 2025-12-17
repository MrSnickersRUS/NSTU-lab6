<div align="center">

# 🏢 Биржа Долгов в Общежитии
### Dormitory Debt Exchange System

[![PostgreSQL](https://img.shields.io/badge/PostgreSQL-16+-316192?style=for-the-badge&logo=postgresql&logoColor=white)](https://www.postgresql.org/)
[![C++](https://img.shields.io/badge/C++-17-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)](https://isocpp.org/)
[![CMake](https://img.shields.io/badge/CMake-3.10+-064F8C?style=for-the-badge&logo=cmake&logoColor=white)](https://cmake.org/)
[![License](https://img.shields.io/badge/License-MIT-green?style=for-the-badge)](LICENSE)

*Полнофункциональная база данных для учета долгов между студентами с C++ приложением*

[Быстрый старт](#-быстрый-старт) • [Функции](#-основные-функции) • [Установка](#-установка) • [Документация](#-документация) • [Схема БД](#-схема-базы-данных)

</div>

---

## 📖 О проекте

**Биржа Долгов в Общежитии** - это учебный проект лабораторной работы №6 по базам данных, представляющий собой систему учета займов между студентами общежития. Проект демонстрирует практические навыки работы с PostgreSQL, проектирования реляционных баз данных и разработки C++ приложений.

### 🎯 Особенности

- 🗄️ **5 нормализованных таблиц** с правильными связями
- 🔐 **Защита от SQL-инъекций** через prepared statements
- 📊 **10 сложных SQL-запросов** с JOIN, GROUP BY, подзапросами
- 🎨 **Интуитивный консольный интерфейс** с 13 функциями
- 📈 **Аналитика и статистика** долгов, рейтинги надежности
- 🚀 **Автоматическая установка** одной командой
- 📚 **Полная документация** с диаграммами и примерами

---

## ✨ Основные функции

<table>
<tr>
<td width="50%">

### 👀 Просмотр данных
- 📋 Все активные долги
- 👤 Долги конкретного студента
- 🚫 Черный список должников
- 📊 Статистика по комнатам
- 🏆 Топ-5 популярных отмазок
- ⭐ Рейтинг надежности студентов
- 📖 Списки студентов и валют

</td>
<td width="50%">

### 🛠️ Управление данными
- ➕ Добавление студентов
- 💰 Создание транзакций
- ✅ Отметка возврата долга
- 🚫 Управление черным списком
- 📝 Обновление статистики
- 🔄 Полная CRUD функциональность

</td>
</tr>
</table>

---

## 🚀 Быстрый старт

### Предварительные требования

```bash
# Ubuntu/Debian
sudo apt-get update
sudo apt-get install postgresql postgresql-contrib libpq-dev cmake g++

# Fedora/RHEL
sudo dnf install postgresql-server postgresql-contrib libpq-devel cmake gcc-c++
```

### Установка за 3 команды

```bash
# 1. Клонировать репозиторий
git clone https://github.com/yourusername/dorm-debt-exchange.git
cd dorm-debt-exchange

# 2. Настроить базу данных
./setup_db.sh

# 3. Собрать и запустить
mkdir -p build && cd build && cmake .. && make && ./dorm_debts
```

<details>
<summary>📹 Видео-демонстрация установки</summary>

```bash
$ ./setup_db.sh
Лабораторная работа №6: Установка базы данных
✅ PostgreSQL запущен
✅ Схема базы данных создана
✅ Тестовые данные добавлены
База данных успешно настроена!

$ cd build && cmake .. && make
-- Build files have been written to: build
[100%] Built target dorm_debts

$ ./dorm_debts
=== Система учета долгов в общежитии ===
Введите пароль PostgreSQL: *******
✅ Подключение успешно!
```

</details>

---

## 🗄️ Схема базы данных

### Связи между таблицами

- **debtors → transactions** (1:N) - один студент может брать/давать во многих транзакциях
- **currency_types → transactions** (1:N) - одна валюта используется в множестве займов
- **debtors → blacklist** (1:N) - студент может попасть в ЧС несколько раз
- **excuses → blacklist** (1:N) - одна отмазка применяется разными должниками

**Подробные схемы:** [DB_DIAGRAMS.md](DB_DIAGRAMS.md) | [DATABASE_SCHEMA.txt](DATABASE_SCHEMA.txt) | [PlantUML диаграммы](diagrams/)

---

## 📊 Примеры SQL-запросов

### 1️⃣ Активные долги с JOIN

```sql
SELECT 
    t.transaction_id,
    d1.full_name AS borrower,
    d2.full_name AS lender,
    c.currency_name,
    t.amount,
    CASE WHEN t.due_date < CURRENT_DATE THEN 'Просрочен' ELSE 'Активен' END AS status
FROM transactions t
INNER JOIN debtors d1 ON t.borrower_id = d1.debtor_id
INNER JOIN debtors d2 ON t.lender_id = d2.debtor_id
INNER JOIN currency_types c ON t.currency_id = c.currency_id
WHERE t.is_returned = FALSE
ORDER BY t.due_date;
```

### 2️⃣ Топ должников с агрегацией

```sql
SELECT 
    d.full_name,
    SUM(t.amount) AS total_debt,
    COUNT(*) AS debt_count
FROM debtors d
JOIN transactions t ON d.debtor_id = t.borrower_id
JOIN currency_types c ON t.currency_id = c.currency_id
WHERE c.currency_name = 'Рубли' AND t.is_returned = FALSE
GROUP BY d.debtor_id, d.full_name
HAVING SUM(t.amount) > 1000
ORDER BY total_debt DESC;
```

### 3️⃣ Студенты, которые больше дают, чем берут (подзапросы)

```sql
SELECT full_name
FROM debtors d
WHERE (SELECT COUNT(*) FROM transactions WHERE lender_id = d.debtor_id) >
      (SELECT COUNT(*) FROM transactions WHERE borrower_id = d.debtor_id);
```

**Все 10 запросов:** [sql/queries.sql](sql/queries.sql)

---

## 📁 Структура проекта

```
labs/lab6/
├── 📂 sql/                      # SQL скрипты
│   ├── schema.sql               # Схема БД (5 таблиц)
│   ├── seed_data.sql            # Тестовые данные
│   └── queries.sql              # 10 SQL-запросов
│
├── 📂 src/                      # Исходный код C++
│   ├── main.cpp                 # Главная программа (170 строк)
│   ├── db_manager.h             # Заголовочный файл (93 строки)
│   └── db_manager.cpp           # Реализация (550+ строк)
│
├── 📄 CMakeLists.txt            # Конфигурация сборки
├── 📄 setup_db.sh               # Скрипт установки БД
```

---

## 🔧 Технологический стек

<div align="center">

| Категория | Технологии |
|-----------|-----------|
| **База данных** | PostgreSQL 16, SQL |
| **Язык программирования** | C++17 |
| **Библиотеки** | libpq (PostgreSQL C API) |
| **Сборка** | CMake 3.10+, GNU Make |
| **Компилятор** | GCC 7+ / Clang 5+ |
| **Диаграммы** | PlantUML, Mermaid |
| **Операционная система** | Linux (Ubuntu/Debian/Fedora) |
| **Автоматизация** | Bash scripts |

</div>

---

## 📚 Документация

| Документ | Описание |
|----------|----------|
| [INSTALL.md](INSTALL.md) | Пошаговая инструкция по установке для разных ОС |
| [CONCLUSION.md](CONCLUSION.md) | Выводы и результаты лабораторной работы |
| [DB_DIAGRAMS.md](DB_DIAGRAMS.md) | Интерактивные Mermaid диаграммы |
| [DATABASE_SCHEMA.txt](DATABASE_SCHEMA.txt) | ASCII-схемы и структуры таблиц |
| [PROJECT_STRUCTURE.txt](PROJECT_STRUCTURE.txt) | Полная структура проекта |
| [QUERY_EXAMPLES.sh](QUERY_EXAMPLES.sh) | 40+ готовых SQL-запросов |
| [docs/ER_DIAGRAM.md](docs/ER_DIAGRAM.md) | ER-диаграмма с описаниями |
| [docs/THEORY_ANSWERS.md](docs/THEORY_ANSWERS.md) | Ответы на теоретические вопросы |
| [diagrams/README.md](diagrams/README.md) | Инструкции по PlantUML |

---

## 🧪 Тестирование

### Запуск тестовых запросов

```bash
# Все запросы из queries.sql
sudo -u postgres psql -d dorm_debts -f sql/queries.sql

# Интерактивный режим
sudo -u postgres psql -d dorm_debts

# Пример запроса
dorm_debts=# SELECT COUNT(*) FROM debtors;
 count 
-------
    10
(1 row)
```

---

## 📈 Статистика проекта

<div align="center">

| Метрика | Значение |
|---------|----------|
| **Строк кода C++** | 750+ |
| **SQL-запросов** | 10 сложных + 40 примеров |
| **Таблиц в БД** | 5 |
| **Тестовых записей** | 48 |
| **Функций в меню** | 13 |
| **Документов** | 10+ |
| **Диаграмм** | 15 (Mermaid + PlantUML) |

</div>

---

### Требования выполнены

- ✅ 5+ связанных таблиц
- ✅ 10 различных SQL-запросов
- ✅ Интеграция с C++ приложением
- ✅ JOIN, GROUP BY, подзапросы
- ✅ Агрегатные функции
- ✅ ER-диаграмма
- ✅ Полная документация
- ✅ Защита от SQL-инъекций

</div>
