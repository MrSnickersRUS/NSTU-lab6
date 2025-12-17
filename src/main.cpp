#include "db_manager.h"
#include <iostream>
#include <limits>

using namespace std;

void clearInput() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

void printMenu() {
    cout << "\" << endl;
    cout << "БИРЖА ДОЛГОВ В ОБЩЕЖИТИИ - СИСТЕМА УПРАВЛЕНИЯ" << endl;
    cout << "1. Показать все активные долги" << endl;
    cout << "2. Показать долги студента" << endl;
    cout << "3. Показать черный список" << endl;
    cout << "4. Статистика по комнатам" << endl;
    cout << "5. Топ-5 популярных отмазок" << endl;
    cout << "6. Рейтинг надежности студентов" << endl;
    cout << "7. Список всех студентов" << endl;
    cout << "8. Список типов валют" << endl;
    cout << "9. Добавить нового студента" << endl;
    cout << "10. Добавить транзакцию (долг)" << endl;
    cout << "11. Отметить долг как возвращенный" << endl;
    cout << "12. Добавить студента в черный список" << endl;
    cout << "13. Удалить студента из черного списка" << endl;
    cout << "14. Выход" << endl;
    cout << "\nВыберите действие: ";
}

int main() {
    // Настройки подключения к базе данных
    string host = "localhost";
    string port = "5432";
    string dbname = "dorm_debts";
    string user = "postgres";
    string password;
    
    cout << "Лабораторная работа №6: База данных PostgreSQL" << endl;
    cout << "Тема: Биржа долгов в общежитии" << endl;
    cout << "\nВведите пароль для PostgreSQL (по умолчанию 'postgres'): ";
    getline(cin, password);
    if (password.empty()) {
        password = "postgres";
    }
    
    // Создание менеджера базы данных
    DatabaseManager db(host, port, dbname, user, password);
    
    // Подключение к базе данных
    if (!db.connect()) {
        cerr << "\nНе удалось подключиться к базе данных!" << endl;
        cerr << "Убедитесь, что:" << endl;
        cerr << "1. PostgreSQL запущен" << endl;
        cerr << "2. База данных 'dorm_debts' создана (выполните sql/schema.sql)" << endl;
        cerr << "3. Пароль указан правильно" << endl;
        return 1;
    }
    
    int choice;
    bool running = true;
    
    while (running) {
        printMenu();
        cin >> choice;
        
        if (cin.fail()) {
            clearInput();
            cout << "\nОшибка ввода! Введите число." << endl;
            continue;
        }
        
        clearInput();
        
        switch (choice) {
            case 1:
                db.showAllActiveDebts();
                break;
                
            case 2: {
                int debtor_id;
                cout << "Введите ID студента: ";
                cin >> debtor_id;
                clearInput();
                db.showDebtsByStudent(debtor_id);
                break;
            }
            
            case 3:
                db.showBlacklist();
                break;
                
            case 4:
                db.showStatsByRoom();
                break;
                
            case 5:
                db.showTopExcuses();
                break;
                
            case 6:
                db.showReliabilityRating();
                break;
                
            case 7:
                db.showAllStudents();
                break;
                
            case 8:
                db.showAllCurrencies();
                break;
                
            case 9: {
                string name, phone;
                int room;
                
                cout << "Введите ФИО студента: ";
                getline(cin, name);
                cout << "Введите номер комнаты: ";
                cin >> room;
                clearInput();
                cout << "Введите телефон: ";
                getline(cin, phone);
                
                db.addStudent(name, room, phone);
                break;
            }
            
            case 10: {
                int borrower_id, lender_id, currency_id;
                double amount;
                string notes;
                
                db.showAllStudents();
                cout << "\nВведите ID должника: ";
                cin >> borrower_id;
                cout << "Введите ID кредитора: ";
                cin >> lender_id;
                clearInput();
                
                db.showAllCurrencies();
                cout << "\nВведите ID валюты: ";
                cin >> currency_id;
                cout << "Введите сумму: ";
                cin >> amount;
                clearInput();
                cout << "Введите примечание: ";
                getline(cin, notes);
                
                db.addTransaction(borrower_id, lender_id, currency_id, amount, notes);
                break;
            }
            
            case 11: {
                int transaction_id;
                db.showAllActiveDebts();
                cout << "\nВведите ID транзакции для отметки как возвращенной: ";
                cin >> transaction_id;
                clearInput();
                db.markAsReturned(transaction_id);
                break;
            }
            
            case 12: {
                int debtor_id;
                string reason;
                
                db.showAllStudents();
                cout << "\nВведите ID студента для добавления в черный список: ";
                cin >> debtor_id;
                clearInput();
                cout << "Введите причину: ";
                getline(cin, reason);
                
                db.addToBlacklist(debtor_id, reason);
                break;
            }
            
            case 13: {
                int blacklist_id;
                db.showBlacklist();
                cout << "\nВведите ID записи в черном списке для удаления: ";
                cin >> blacklist_id;
                clearInput();
                db.removeFromBlacklist(blacklist_id);
                break;
            }
            
            case 0:
                cout << "\nЗавершение работы программы..." << endl;
                running = false;
                break;
                
            default:
                cout << "\nНеверный выбор! Попробуйте снова." << endl;
        }
        
        if (running && choice != 0) {
            cout << "\nНажмите Enter для продолжения...";
            cin.get();
        }
    }
    
    db.disconnect();
    
    return 0;
}
