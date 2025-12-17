-- 10 различных SQL-запросов к базе данных "Биржа долгов в общежитии"

\c dorm_debts;

-- Запрос 1: Список всех активных долгов с именами должников и кредиторов (INNER JOIN)
-- Показывает кто, кому, что и сколько должен
SELECT 
    t.transaction_id,
    d1.full_name AS borrower_name,
    d1.room_number AS borrower_room,
    d2.full_name AS lender_name,
    d2.room_number AS lender_room,
    c.currency_name,
    t.amount,
    c.unit,
    t.transaction_date,
    t.due_date,
    CASE 
        WHEN t.due_date < CURRENT_DATE THEN 'Просрочен'
        ELSE 'Активен'
    END AS status
FROM transactions t
INNER JOIN debtors d1 ON t.borrower_id = d1.debtor_id
INNER JOIN debtors d2 ON t.lender_id = d2.debtor_id
INNER JOIN currency_types c ON t.currency_id = c.currency_id
WHERE t.is_returned = FALSE
ORDER BY t.due_date;

-- Запрос 2: Общая сумма долгов по каждому студенту в рублях (GROUP BY + агрегатная функция SUM)
SELECT 
    d.debtor_id,
    d.full_name,
    d.room_number,
    COUNT(t.transaction_id) AS total_debts,
    SUM(t.amount) AS total_amount_rub
FROM debtors d
INNER JOIN transactions t ON d.debtor_id = t.borrower_id
INNER JOIN currency_types c ON t.currency_id = c.currency_id
WHERE t.is_returned = FALSE AND c.currency_name = 'Рубли'
GROUP BY d.debtor_id, d.full_name, d.room_number
HAVING SUM(t.amount) > 0
ORDER BY total_amount_rub DESC;

-- Запрос 3: Студенты, которые больше дают в долг, чем берут (подзапрос)
SELECT 
    d.full_name,
    d.room_number,
    (SELECT COUNT(*) FROM transactions WHERE lender_id = d.debtor_id) AS loans_given,
    (SELECT COUNT(*) FROM transactions WHERE borrower_id = d.debtor_id) AS loans_taken
FROM debtors d
WHERE (SELECT COUNT(*) FROM transactions WHERE lender_id = d.debtor_id) > 
      (SELECT COUNT(*) FROM transactions WHERE borrower_id = d.debtor_id)
ORDER BY loans_given DESC;

-- Запрос 4: Список студентов из черного списка с их отмазками (LEFT JOIN)
SELECT 
    d.full_name,
    d.room_number,
    b.blacklist_date,
    b.reason,
    e.excuse_text,
    e.creativity_level,
    CASE 
        WHEN b.is_active THEN 'Активен'
        ELSE 'Снят'
    END AS blacklist_status
FROM blacklist b
LEFT JOIN debtors d ON b.debtor_id = d.debtor_id
LEFT JOIN excuses e ON b.excuse_id = e.excuse_id
WHERE b.is_active = TRUE
ORDER BY b.blacklist_date DESC;

-- Запрос 5: Топ-5 самых популярных отмазок (ORDER BY + LIMIT)
SELECT 
    excuse_text,
    creativity_level,
    usage_count,
    CASE 
        WHEN creativity_level >= 8 THEN 'Очень креативная'
        WHEN creativity_level >= 5 THEN 'Креативная'
        ELSE 'Банальная'
    END AS creativity_rating
FROM excuses
WHERE usage_count > 0
ORDER BY usage_count DESC, creativity_level DESC
LIMIT 5;

-- Запрос 6: Статистика по типам валют (GROUP BY + множественные агрегатные функции)
SELECT 
    c.currency_name,
    c.unit,
    COUNT(t.transaction_id) AS total_transactions,
    SUM(t.amount) AS total_amount,
    AVG(t.amount) AS avg_amount,
    MIN(t.amount) AS min_amount,
    MAX(t.amount) AS max_amount,
    COUNT(CASE WHEN t.is_returned THEN 1 END) AS returned_count,
    COUNT(CASE WHEN NOT t.is_returned THEN 1 END) AS active_count
FROM currency_types c
LEFT JOIN transactions t ON c.currency_id = t.currency_id
GROUP BY c.currency_id, c.currency_name, c.unit
ORDER BY total_transactions DESC;

-- Запрос 7: Студенты с просроченными долгами (WHERE с датами)
SELECT 
    d.full_name,
    d.room_number,
    d.phone,
    t.amount,
    c.currency_name,
    t.due_date,
    CURRENT_DATE - t.due_date AS days_overdue
FROM transactions t
INNER JOIN debtors d ON t.borrower_id = d.debtor_id
INNER JOIN currency_types c ON t.currency_id = c.currency_id
WHERE t.is_returned = FALSE 
    AND t.due_date < CURRENT_DATE
ORDER BY days_overdue DESC;

-- Запрос 8: Анализ долгов по комнатам (GROUP BY с HAVING)
SELECT 
    d.room_number,
    COUNT(DISTINCT d.debtor_id) AS students_in_room,
    COUNT(t.transaction_id) AS total_debts,
    SUM(CASE WHEN t.is_returned THEN 0 ELSE 1 END) AS active_debts,
    SUM(CASE WHEN c.currency_name = 'Рубли' AND NOT t.is_returned THEN t.amount ELSE 0 END) AS total_debt_rub
FROM debtors d
LEFT JOIN transactions t ON d.debtor_id = t.borrower_id
LEFT JOIN currency_types c ON t.currency_id = c.currency_id
GROUP BY d.room_number
HAVING COUNT(t.transaction_id) > 0
ORDER BY total_debt_rub DESC;

-- Запрос 9: Полная история транзакций с дополнительной информацией (множественные JOIN + CASE)
SELECT 
    t.transaction_id,
    d1.full_name || ' (к.' || d1.room_number || ')' AS borrower,
    d2.full_name || ' (к.' || d2.room_number || ')' AS lender,
    t.amount || ' ' || c.unit AS debt_amount,
    c.currency_name,
    t.transaction_date,
    t.due_date,
    CASE 
        WHEN t.is_returned THEN 'Возвращено ' || t.return_date::text
        WHEN t.due_date < CURRENT_DATE THEN 'Просрочено на ' || (CURRENT_DATE - t.due_date)::text || ' дн.'
        ELSE 'Активно (осталось ' || (t.due_date - CURRENT_DATE)::text || ' дн.)'
    END AS status,
    COALESCE(t.notes, 'Без комментариев') AS notes
FROM transactions t
INNER JOIN debtors d1 ON t.borrower_id = d1.debtor_id
INNER JOIN debtors d2 ON t.lender_id = d2.debtor_id
INNER JOIN currency_types c ON t.currency_id = c.currency_id
ORDER BY t.transaction_date DESC, t.transaction_id;

-- Запрос 10: Сложный аналитический запрос - рейтинг надежности студентов
-- (подзапросы, агрегатные функции, CASE)
SELECT 
    d.debtor_id,
    d.full_name,
    d.room_number,
    (SELECT COUNT(*) FROM transactions WHERE borrower_id = d.debtor_id) AS total_borrowed,
    (SELECT COUNT(*) FROM transactions WHERE borrower_id = d.debtor_id AND is_returned = TRUE) AS returned,
    (SELECT COUNT(*) FROM transactions WHERE borrower_id = d.debtor_id AND is_returned = FALSE) AS not_returned,
    CASE 
        WHEN (SELECT COUNT(*) FROM transactions WHERE borrower_id = d.debtor_id) = 0 THEN 100
        ELSE ROUND(
            (SELECT COUNT(*)::numeric FROM transactions WHERE borrower_id = d.debtor_id AND is_returned = TRUE) * 100.0 / 
            (SELECT COUNT(*) FROM transactions WHERE borrower_id = d.debtor_id)
        , 2)
    END AS reliability_percent,
    CASE 
        WHEN EXISTS(SELECT 1 FROM blacklist WHERE debtor_id = d.debtor_id AND is_active = TRUE) THEN 'В черном списке'
        ELSE 'Надежный'
    END AS trust_status,
    CASE 
        WHEN (SELECT COUNT(*) FROM transactions WHERE borrower_id = d.debtor_id AND is_returned = FALSE AND due_date < CURRENT_DATE) > 0 
        THEN 'Есть просрочки'
        ELSE 'Нет просрочек'
    END AS overdue_status
FROM debtors d
WHERE d.is_active = TRUE
ORDER BY reliability_percent DESC, total_borrowed DESC;
