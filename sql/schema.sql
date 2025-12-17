-- Лабораторная работа №6: База данных "Биржа долгов в общежитии"
-- Создание базы данных и таблиц

-- Удаляем базу данных если существует и создаем заново
DROP DATABASE IF EXISTS dorm_debts;
CREATE DATABASE dorm_debts;

-- Подключаемся к базе данных
\c dorm_debts;

-- Таблица 1: Студенты (должники)
CREATE TABLE debtors (
    debtor_id SERIAL PRIMARY KEY,
    full_name VARCHAR(100) NOT NULL,
    room_number INTEGER NOT NULL CHECK (room_number > 0 AND room_number < 1000),
    phone VARCHAR(20),
    registration_date DATE DEFAULT CURRENT_DATE,
    is_active BOOLEAN DEFAULT TRUE
);

-- Таблица 2: Типы валют (чем можно занять)
CREATE TABLE currency_types (
    currency_id SERIAL PRIMARY KEY,
    currency_name VARCHAR(50) NOT NULL UNIQUE,
    description TEXT,
    unit VARCHAR(20) NOT NULL -- единица измерения (шт, руб, кг и т.д.)
);

-- Таблица 3: Справочник отмазок
CREATE TABLE excuses (
    excuse_id SERIAL PRIMARY KEY,
    excuse_text VARCHAR(200) NOT NULL UNIQUE,
    creativity_level INTEGER CHECK (creativity_level >= 1 AND creativity_level <= 10),
    usage_count INTEGER DEFAULT 0
);

-- Таблица 4: Транзакции (кто, кому, что занял)
CREATE TABLE transactions (
    transaction_id SERIAL PRIMARY KEY,
    borrower_id INTEGER NOT NULL REFERENCES debtors(debtor_id) ON DELETE CASCADE,
    lender_id INTEGER NOT NULL REFERENCES debtors(debtor_id) ON DELETE CASCADE,
    currency_id INTEGER NOT NULL REFERENCES currency_types(currency_id) ON DELETE RESTRICT,
    amount DECIMAL(10, 2) NOT NULL CHECK (amount > 0),
    transaction_date DATE NOT NULL DEFAULT CURRENT_DATE,
    due_date DATE,
    is_returned BOOLEAN DEFAULT FALSE,
    return_date DATE,
    notes TEXT,
    CONSTRAINT different_persons CHECK (borrower_id != lender_id),
    CONSTRAINT valid_return_date CHECK (return_date IS NULL OR return_date >= transaction_date)
);

-- Таблица 5: Черный список
CREATE TABLE blacklist (
    blacklist_id SERIAL PRIMARY KEY,
    debtor_id INTEGER NOT NULL REFERENCES debtors(debtor_id) ON DELETE CASCADE,
    excuse_id INTEGER REFERENCES excuses(excuse_id) ON DELETE SET NULL,
    blacklist_date DATE NOT NULL DEFAULT CURRENT_DATE,
    reason TEXT NOT NULL,
    unrestricted_date DATE,
    is_active BOOLEAN DEFAULT TRUE,
    CONSTRAINT valid_unrestricted_date CHECK (unrestricted_date IS NULL OR unrestricted_date > blacklist_date)
);

-- Создание индексов для улучшения производительности
CREATE INDEX idx_transactions_borrower ON transactions(borrower_id);
CREATE INDEX idx_transactions_lender ON transactions(lender_id);
CREATE INDEX idx_transactions_date ON transactions(transaction_date);
CREATE INDEX idx_blacklist_debtor ON blacklist(debtor_id);
CREATE INDEX idx_debtors_room ON debtors(room_number);

-- Комментарии к таблицам
COMMENT ON TABLE debtors IS 'Студенты, живущие в общежитии';
COMMENT ON TABLE currency_types IS 'Типы валют: деньги, еда, услуги';
COMMENT ON TABLE transactions IS 'Записи о займах между студентами';
COMMENT ON TABLE excuses IS 'Каталог популярных отмазок';
COMMENT ON TABLE blacklist IS 'Студенты, которым больше не занимают';
