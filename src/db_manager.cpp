#include "db_manager.h"
#include <iostream>
#include <iomanip>
#include <sstream>

using namespace std;

DatabaseManager::DatabaseManager(const string& host, const string& port,
                                 const string& dbname, const string& user,
                                 const string& password) {
    stringstream ss;
    ss << "host=" << host << " port=" << port << " dbname=" << dbname
       << " user=" << user << " password=" << password;
    connection_string = ss.str();
    conn = nullptr;
}

DatabaseManager::~DatabaseManager() {
    disconnect();
}

bool DatabaseManager::connect() {
    conn = PQconnectdb(connection_string.c_str());
    
    if (PQstatus(conn) != CONNECTION_OK) {
        cerr << "Ошибка подключения к базе данных: " << PQerrorMessage(conn) << endl;
        return false;
    }
    
    cout << "Успешное подключение к базе данных!" << endl;
    return true;
}

void DatabaseManager::disconnect() {
    if (conn != nullptr) {
        PQfinish(conn);
        conn = nullptr;
        cout << "Отключение от базы данных." << endl;
    }
}

bool DatabaseManager::checkConnection() {
    if (conn == nullptr || PQstatus(conn) != CONNECTION_OK) {
        cerr << "Нет подключения к базе данных!" << endl;
        return false;
    }
    return true;
}

void DatabaseManager::printError(const string& operation) {
    cerr << "Ошибка при выполнении операции '" << operation << "': "
         << PQerrorMessage(conn) << endl;
}

void DatabaseManager::showAllActiveDebts() {
    if (!checkConnection()) return;
    
    const char* query = 
        "SELECT t.transaction_id, d1.full_name AS borrower, d2.full_name AS lender, "
        "c.currency_name, t.amount, c.unit, t.transaction_date, t.due_date, "
        "CASE WHEN t.due_date < CURRENT_DATE THEN 'Просрочен' ELSE 'Активен' END AS status "
        "FROM transactions t "
        "INNER JOIN debtors d1 ON t.borrower_id = d1.debtor_id "
        "INNER JOIN debtors d2 ON t.lender_id = d2.debtor_id "
        "INNER JOIN currency_types c ON t.currency_id = c.currency_id "
        "WHERE t.is_returned = FALSE "
        "ORDER BY t.due_date";
    
    PGresult* res = PQexec(conn, query);
    
    if (PQresultStatus(res) != PGRES_TUPLES_OK) {
        printError("showAllActiveDebts");
        PQclear(res);
        return;
    }
    
    int rows = PQntuples(res);
    
    cout << "\nАКТИВНЫЕ ДОЛГИ\n" << endl;
    cout << left << setw(5) << "ID" << setw(25) << "Должник" << setw(25) << "Кредитор"
         << setw(20) << "Валюта" << setw(12) << "Сумма" << setw(15) << "Дата займа"
         << setw(15) << "Вернуть до" << "Статус" << endl;
    cout << string(130, '-') << endl;
    
    for (int i = 0; i < rows; i++) {
        cout << left << setw(5) << PQgetvalue(res, i, 0)
             << setw(25) << PQgetvalue(res, i, 1)
             << setw(25) << PQgetvalue(res, i, 2)
             << setw(20) << PQgetvalue(res, i, 3)
             << setw(8) << PQgetvalue(res, i, 4) << setw(4) << PQgetvalue(res, i, 5)
             << setw(15) << PQgetvalue(res, i, 6)
             << setw(15) << PQgetvalue(res, i, 7)
             << PQgetvalue(res, i, 8) << endl;
    }
    
    cout << "\nВсего активных долгов: " << rows << endl;
    PQclear(res);
}

void DatabaseManager::showDebtsByStudent(int debtor_id) {
    if (!checkConnection()) return;
    
    const char* query = 
        "SELECT d.full_name, d.room_number, COUNT(t.transaction_id) AS total_debts, "
        "SUM(CASE WHEN c.currency_name = 'Рубли' THEN t.amount ELSE 0 END) AS debt_rub "
        "FROM debtors d "
        "INNER JOIN transactions t ON d.debtor_id = t.borrower_id "
        "INNER JOIN currency_types c ON t.currency_id = c.currency_id "
        "WHERE d.debtor_id = $1 AND t.is_returned = FALSE "
        "GROUP BY d.debtor_id, d.full_name, d.room_number";
    
    const char* paramValues[1];
    string debtor_id_str = to_string(debtor_id);
    paramValues[0] = debtor_id_str.c_str();
    
    PGresult* res = PQexecParams(conn, query, 1, nullptr, paramValues, 
                                 nullptr, nullptr, 0);
    
    if (PQresultStatus(res) != PGRES_TUPLES_OK) {
        printError("showDebtsByStudent");
        PQclear(res);
        return;
    }
    
    int rows = PQntuples(res);
    
    if (rows == 0) {
        cout << "У студента с ID " << debtor_id << " нет активных долгов." << endl;
    } else {
        cout << "\n========== ИНФОРМАЦИЯ О ДОЛГАХ СТУДЕНТА ==========" << endl;
        cout << "Студент: " << PQgetvalue(res, 0, 0) << endl;
        cout << "Комната: " << PQgetvalue(res, 0, 1) << endl;
        cout << "Количество долгов: " << PQgetvalue(res, 0, 2) << endl;
        cout << "Общая сумма в рублях: " << PQgetvalue(res, 0, 3) << " руб." << endl;
    }
    
    PQclear(res);
}

void DatabaseManager::showBlacklist() {
    if (!checkConnection()) return;
    
    const char* query = 
        "SELECT d.full_name, d.room_number, b.blacklist_date, b.reason, "
        "e.excuse_text, e.creativity_level "
        "FROM blacklist b "
        "LEFT JOIN debtors d ON b.debtor_id = d.debtor_id "
        "LEFT JOIN excuses e ON b.excuse_id = e.excuse_id "
        "WHERE b.is_active = TRUE "
        "ORDER BY b.blacklist_date DESC";
    
    PGresult* res = PQexec(conn, query);
    
    if (PQresultStatus(res) != PGRES_TUPLES_OK) {
        printError("showBlacklist");
        PQclear(res);
        return;
    }
    
    int rows = PQntuples(res);
    
    cout << "\nЧЕРНЫЙ СПИСОК\n" << endl;
    
    for (int i = 0; i < rows; i++) {
        cout << "\n" << (i + 1) << ". " << PQgetvalue(res, i, 0)
             << " (комната " << PQgetvalue(res, i, 1) << ")" << endl;
        cout << "   Дата внесения: " << PQgetvalue(res, i, 2) << endl;
        cout << "   Причина: " << PQgetvalue(res, i, 3) << endl;
        if (!PQgetisnull(res, i, 4)) {
            cout << "   Отмазка: \"" << PQgetvalue(res, i, 4) << "\"" << endl;
            cout << "   Креативность отмазки: " << PQgetvalue(res, i, 5) << "/10" << endl;
        }
    }
    
    cout << "\nВсего в черном списке: " << rows << " студентов" << endl;
    PQclear(res);
}

void DatabaseManager::showStatsByRoom() {
    if (!checkConnection()) return;
    
    const char* query = 
        "SELECT d.room_number, COUNT(DISTINCT d.debtor_id) AS students, "
        "COUNT(t.transaction_id) AS total_debts, "
        "SUM(CASE WHEN t.is_returned THEN 0 ELSE 1 END) AS active_debts, "
        "SUM(CASE WHEN c.currency_name = 'Рубли' AND NOT t.is_returned THEN t.amount ELSE 0 END) AS debt_rub "
        "FROM debtors d "
        "LEFT JOIN transactions t ON d.debtor_id = t.borrower_id "
        "LEFT JOIN currency_types c ON t.currency_id = c.currency_id "
        "GROUP BY d.room_number "
        "HAVING COUNT(t.transaction_id) > 0 "
        "ORDER BY debt_rub DESC";
    
    PGresult* res = PQexec(conn, query);
    
    if (PQresultStatus(res) != PGRES_TUPLES_OK) {
        printError("showStatsByRoom");
        PQclear(res);
        return;
    }
    
    int rows = PQntuples(res);
    
    cout << "\nСТАТИСТИКА ПО КОМНАТАМ\n" << endl;
    cout << left << setw(10) << "Комната" << setw(15) << "Студентов"
         << setw(15) << "Всего долгов" << setw(18) << "Активных долгов"
         << "Долг (руб.)" << endl;
    cout << string(75, '-') << endl;
    
    for (int i = 0; i < rows; i++) {
        cout << left << setw(10) << PQgetvalue(res, i, 0)
             << setw(15) << PQgetvalue(res, i, 1)
             << setw(15) << PQgetvalue(res, i, 2)
             << setw(18) << PQgetvalue(res, i, 3)
             << PQgetvalue(res, i, 4) << endl;
    }
    
    PQclear(res);
}

void DatabaseManager::showTopExcuses() {
    if (!checkConnection()) return;
    
    const char* query = 
        "SELECT excuse_text, creativity_level, usage_count, "
        "CASE WHEN creativity_level >= 8 THEN 'Очень креативная' "
        "WHEN creativity_level >= 5 THEN 'Креативная' ELSE 'Банальная' END AS rating "
        "FROM excuses WHERE usage_count > 0 "
        "ORDER BY usage_count DESC, creativity_level DESC LIMIT 5";
    
    PGresult* res = PQexec(conn, query);
    
    if (PQresultStatus(res) != PGRES_TUPLES_OK) {
        printError("showTopExcuses");
        PQclear(res);
        return;
    }
    
    int rows = PQntuples(res);
    
    cout << "\nТОП-5 ПОПУЛЯРНЫХ ОТМАЗОК\n" << endl;
    
    for (int i = 0; i < rows; i++) {
        cout << "\n" << (i + 1) << ". \"" << PQgetvalue(res, i, 0) << "\"" << endl;
        cout << "   Креативность: " << PQgetvalue(res, i, 1) << "/10 ("
             << PQgetvalue(res, i, 3) << ")" << endl;
        cout << "   Использований: " << PQgetvalue(res, i, 2) << endl;
    }
    
    PQclear(res);
}

void DatabaseManager::showReliabilityRating() {
    if (!checkConnection()) return;
    
    const char* query = 
        "SELECT d.full_name, d.room_number, "
        "(SELECT COUNT(*) FROM transactions WHERE borrower_id = d.debtor_id) AS total, "
        "(SELECT COUNT(*) FROM transactions WHERE borrower_id = d.debtor_id AND is_returned = TRUE) AS returned, "
        "CASE WHEN (SELECT COUNT(*) FROM transactions WHERE borrower_id = d.debtor_id) = 0 THEN 100 "
        "ELSE ROUND((SELECT COUNT(*)::numeric FROM transactions WHERE borrower_id = d.debtor_id AND is_returned = TRUE) * 100.0 / "
        "(SELECT COUNT(*) FROM transactions WHERE borrower_id = d.debtor_id), 2) END AS reliability, "
        "CASE WHEN EXISTS(SELECT 1 FROM blacklist WHERE debtor_id = d.debtor_id AND is_active = TRUE) "
        "THEN 'В ЧС' ELSE 'OK' END AS status "
        "FROM debtors d WHERE d.is_active = TRUE "
        "ORDER BY reliability DESC, total DESC LIMIT 10";
    
    PGresult* res = PQexec(conn, query);
    
    if (PQresultStatus(res) != PGRES_TUPLES_OK) {
        printError("showReliabilityRating");
        PQclear(res);
        return;
    }
    
    int rows = PQntuples(res);
    
    cout << "\nРЕЙТИНГ НАДЕЖНОСТИ СТУДЕНТОВ\n" << endl;
    cout << left << setw(30) << "Студент" << setw(10) << "Комната"
         << setw(10) << "Всего" << setw(12) << "Вернул" << setw(15) << "Надежность %"
         << "Статус" << endl;
    cout << string(85, '-') << endl;
    
    for (int i = 0; i < rows; i++) {
        cout << left << setw(30) << PQgetvalue(res, i, 0)
             << setw(10) << PQgetvalue(res, i, 1)
             << setw(10) << PQgetvalue(res, i, 2)
             << setw(12) << PQgetvalue(res, i, 3)
             << setw(15) << PQgetvalue(res, i, 4)
             << PQgetvalue(res, i, 5) << endl;
    }
    
    PQclear(res);
}

bool DatabaseManager::addStudent(const string& name, int room, const string& phone) {
    if (!checkConnection()) return false;
    
    const char* query = "INSERT INTO debtors (full_name, room_number, phone) VALUES ($1, $2, $3)";
    
    const char* paramValues[3];
    string room_str = to_string(room);
    paramValues[0] = name.c_str();
    paramValues[1] = room_str.c_str();
    paramValues[2] = phone.c_str();
    
    PGresult* res = PQexecParams(conn, query, 3, nullptr, paramValues, 
                                 nullptr, nullptr, 0);
    
    if (PQresultStatus(res) != PGRES_COMMAND_OK) {
        printError("addStudent");
        PQclear(res);
        return false;
    }
    
    cout << "Студент успешно добавлен!" << endl;
    PQclear(res);
    return true;
}

bool DatabaseManager::addTransaction(int borrower_id, int lender_id, int currency_id,
                                     double amount, const string& notes) {
    if (!checkConnection()) return false;
    
    const char* query = 
        "INSERT INTO transactions (borrower_id, lender_id, currency_id, amount, notes, due_date) "
        "VALUES ($1, $2, $3, $4, $5, CURRENT_DATE + INTERVAL '14 days')";
    
    const char* paramValues[5];
    string borrower_str = to_string(borrower_id);
    string lender_str = to_string(lender_id);
    string currency_str = to_string(currency_id);
    string amount_str = to_string(amount);
    
    paramValues[0] = borrower_str.c_str();
    paramValues[1] = lender_str.c_str();
    paramValues[2] = currency_str.c_str();
    paramValues[3] = amount_str.c_str();
    paramValues[4] = notes.c_str();
    
    PGresult* res = PQexecParams(conn, query, 5, nullptr, paramValues, 
                                 nullptr, nullptr, 0);
    
    if (PQresultStatus(res) != PGRES_COMMAND_OK) {
        printError("addTransaction");
        PQclear(res);
        return false;
    }
    
    cout << "Транзакция успешно добавлена!" << endl;
    PQclear(res);
    return true;
}

bool DatabaseManager::addToBlacklist(int debtor_id, const string& reason) {
    if (!checkConnection()) return false;
    
    const char* query = "INSERT INTO blacklist (debtor_id, reason) VALUES ($1, $2)";
    
    const char* paramValues[2];
    string debtor_str = to_string(debtor_id);
    paramValues[0] = debtor_str.c_str();
    paramValues[1] = reason.c_str();
    
    PGresult* res = PQexecParams(conn, query, 2, nullptr, paramValues, 
                                 nullptr, nullptr, 0);
    
    if (PQresultStatus(res) != PGRES_COMMAND_OK) {
        printError("addToBlacklist");
        PQclear(res);
        return false;
    }
    
    cout << "Студент добавлен в черный список!" << endl;
    PQclear(res);
    return true;
}

// Отметить долг как возвращенный
bool DatabaseManager::markAsReturned(int transaction_id) {
    if (!checkConnection()) return false;
    
    const char* query = 
        "UPDATE transactions SET is_returned = TRUE, return_date = CURRENT_DATE WHERE transaction_id = $1";
    
    const char* paramValues[1];
    string id_str = to_string(transaction_id);
    paramValues[0] = id_str.c_str();
    
    PGresult* res = PQexecParams(conn, query, 1, nullptr, paramValues, 
                                 nullptr, nullptr, 0);
    
    if (PQresultStatus(res) != PGRES_COMMAND_OK) {
        printError("markAsReturned");
        PQclear(res);
        return false;
    }
    
    cout << "Долг отмечен как возвращенный!" << endl;
    PQclear(res);
    return true;
}

// Обновить счетчик отмазки
bool DatabaseManager::updateExcuseCount(int excuse_id) {
    if (!checkConnection()) return false;
    
    const char* query = "UPDATE excuses SET usage_count = usage_count + 1 WHERE excuse_id = $1";
    
    const char* paramValues[1];
    string id_str = to_string(excuse_id);
    paramValues[0] = id_str.c_str();
    
    PGresult* res = PQexecParams(conn, query, 1, nullptr, paramValues, 
                                 nullptr, nullptr, 0);
    
    if (PQresultStatus(res) != PGRES_COMMAND_OK) {
        printError("updateExcuseCount");
        PQclear(res);
        return false;
    }
    
    cout << "Счетчик отмазки обновлен!" << endl;
    PQclear(res);
    return true;
}

bool DatabaseManager::removeFromBlacklist(int blacklist_id) {
    if (!checkConnection()) return false;
    
    const char* query = "UPDATE blacklist SET is_active = FALSE WHERE blacklist_id = $1";
    
    const char* paramValues[1];
    string id_str = to_string(blacklist_id);
    paramValues[0] = id_str.c_str();
    
    PGresult* res = PQexecParams(conn, query, 1, nullptr, paramValues, 
                                 nullptr, nullptr, 0);
    
    if (PQresultStatus(res) != PGRES_COMMAND_OK) {
        printError("removeFromBlacklist");
        PQclear(res);
        return false;
    }
    
    cout << "Студент удален из черного списка!" << endl;
    PQclear(res);
    return true;
}

void DatabaseManager::showAllStudents() {
    if (!checkConnection()) return;
    
    const char* query = 
        "SELECT debtor_id, full_name, room_number, phone FROM debtors "
        "WHERE is_active = TRUE ORDER BY room_number";
    
    PGresult* res = PQexec(conn, query);
    
    if (PQresultStatus(res) != PGRES_TUPLES_OK) {
        printError("showAllStudents");
        PQclear(res);
        return;
    }
    
    int rows = PQntuples(res);
    
    cout << "\nСПИСОК СТУДЕНТОВ\n" << endl;
    cout << left << setw(5) << "ID" << setw(30) << "ФИО" << setw(10) << "Комната"
         << "Телефон" << endl;
    cout << string(70, '-') << endl;
    
    for (int i = 0; i < rows; i++) {
        cout << left << setw(5) << PQgetvalue(res, i, 0)
             << setw(30) << PQgetvalue(res, i, 1)
             << setw(10) << PQgetvalue(res, i, 2)
             << PQgetvalue(res, i, 3) << endl;
    }
    
    cout << "\nВсего студентов: " << rows << endl;
    PQclear(res);
}

void DatabaseManager::showAllCurrencies() {
    if (!checkConnection()) return;
    
    const char* query = "SELECT currency_id, currency_name, description, unit FROM currency_types";
    
    PGresult* res = PQexec(conn, query);
    
    if (PQresultStatus(res) != PGRES_TUPLES_OK) {
        printError("showAllCurrencies");
        PQclear(res);
        return;
    }
    
    int rows = PQntuples(res);
    
    cout << "\nТИПЫ ВАЛЮТ\n" << endl;
    
    for (int i = 0; i < rows; i++) {
        cout << PQgetvalue(res, i, 0) << ". " << PQgetvalue(res, i, 1)
             << " (" << PQgetvalue(res, i, 3) << ")" << endl;
        if (!PQgetisnull(res, i, 2)) {
            cout << "   " << PQgetvalue(res, i, 2) << endl;
        }
    }
    
    PQclear(res);
}

vector<Student> DatabaseManager::getAllStudents() {
    vector<Student> students;
    
    if (!checkConnection()) return students;
    
    const char* query = "SELECT debtor_id, full_name, room_number, phone FROM debtors WHERE is_active = TRUE";
    
    PGresult* res = PQexec(conn, query);
    
    if (PQresultStatus(res) != PGRES_TUPLES_OK) {
        printError("getAllStudents");
        PQclear(res);
        return students;
    }
    
    int rows = PQntuples(res);
    
    for (int i = 0; i < rows; i++) {
        Student s;
        s.debtor_id = atoi(PQgetvalue(res, i, 0));
        s.full_name = PQgetvalue(res, i, 1);
        s.room_number = atoi(PQgetvalue(res, i, 2));
        s.phone = PQgetvalue(res, i, 3);
        students.push_back(s);
    }
    
    PQclear(res);
    return students;
}
