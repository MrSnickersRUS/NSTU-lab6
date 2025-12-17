#ifndef DB_MANAGER_H
#define DB_MANAGER_H

#include <string>
#include <vector>
#include <memory>
#include <libpq-fe.h>

using namespace std;

struct DebtInfo {
    int transaction_id;
    string borrower_name;
    string lender_name;
    string currency_name;
    double amount;
    string transaction_date;
    string due_date;
    bool is_returned;
};

struct Student {
    int debtor_id;
    string full_name;
    int room_number;
    string phone;
};

class DatabaseManager {
private:
    PGconn* conn;
    string connection_string;
    
    bool checkConnection();
    void printError(const string& operation);
    
public:
    DatabaseManager(const string& host, const string& port,
                    const string& dbname, const string& user,
                    const string& password);
    ~DatabaseManager();
    
    bool connect();
    void disconnect();
    
    void showAllActiveDebts();
    void showDebtsByStudent(int debtor_id);
    void showBlacklist();
    void showStatsByRoom();
    void showTopExcuses();
    void showReliabilityRating();
    
    bool addStudent(const string& name, int room, const string& phone);
    bool addTransaction(int borrower_id, int lender_id, int currency_id, 
                       double amount, const string& notes);
    bool addToBlacklist(int debtor_id, const string& reason);
    
    bool markAsReturned(int transaction_id);
    bool updateExcuseCount(int excuse_id);
    
    bool removeFromBlacklist(int blacklist_id);
    
    void showAllStudents();
    void showAllCurrencies();
    vector<Student> getAllStudents();
};

#endif // DB_MANAGER_H
