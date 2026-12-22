#include "KVStore.h"
#include <iostream>

namespace {

// SQLITE_STATIC: metin kopyalanmaz; value, sorgu bitene kadar yaşamalıdır.
int bindText(sqlite3_stmt* stmt, int index, const std::string& value) {
    return sqlite3_bind_text(stmt, index, value.data(), static_cast<int>(value.size()), SQLITE_STATIC);
}

// Hazırlık (prepare/bind) başarılıysa sorguyu çalıştırır, hatayı loglar, stmt'yi serbest bırakır.
void runAndFinalize(sqlite3* db, sqlite3_stmt* stmt, int rc) {
    if (rc == SQLITE_OK) rc = sqlite3_step(stmt);
    if (rc != SQLITE_OK && rc != SQLITE_DONE) {
        // sqlite3_errmsg belleği SQLite'a aittir, sqlite3_free çağrılmaz.
        std::cerr << "[SQL ERROR] " << sqlite3_errmsg(db) << std::endl;
    }
    sqlite3_finalize(stmt);
}

} // namespace

void KVStore::checkDBError(int rc, char* errMsg) {
    if (rc != SQLITE_OK) {
        std::cerr << "[SQL ERROR] " << errMsg << std::endl;
        sqlite3_free(errMsg);
    }
}

KVStore::KVStore() {
    // 1. Veritabanını Aç (yoksa oluşturur)
    int rc = sqlite3_open("database.db", &db);
    if (rc) {
        std::cerr << "[ERROR] Veritabani acilamadi: " << sqlite3_errmsg(db) << std::endl;
        return;
    } else {
        std::cout << "[LOG] Veritabani baglantisi basarili." << std::endl;
    }

    // 2. Tabloyu Oluştur (Eğer yoksa)
    const char* sql_create = "CREATE TABLE IF NOT EXISTS citizens ("
                             "tc TEXT PRIMARY KEY, "
                             "name TEXT, "
                             "age INTEGER);";
    
    
    
    char* errMsg = 0;
    rc = sqlite3_exec(db, sql_create, 0, 0, &errMsg);
    checkDBError(rc, errMsg);


    const char* sql_select = "SELECT tc,name,age FROM citizens;";
    
    sqlite3_stmt* stmt;
    
    rc = sqlite3_prepare_v2(db, sql_select, -1, &stmt, 0);

    if (rc == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            std::string tc = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            std::string name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            int age = sqlite3_column_int(stmt,2);
            Person p = {tc,name,age};
            data_store[tc]=p;
            
        }
        std::cout << "[LOG] " << data_store.size() << " kayit diskten RAM'e yuklendi." << std::endl;
    }
    sqlite3_finalize(stmt);
}

KVStore::~KVStore() {
    sqlite3_close(db);
    std::cout << "[LOG] Veritabani kapatildi." << std::endl;
}

void KVStore::put(const std::string& tc, const std::string& name, int age) {
    std::lock_guard<std::mutex> lock(store_mutex);
    
 
    Person p = {tc,name,age};
    data_store[tc] = p;

    const char* sql = "REPLACE INTO citizens (tc,name,age) VALUES (?1, ?2, ?3);";

    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    if (rc == SQLITE_OK) rc = bindText(stmt, 1, tc);
    if (rc == SQLITE_OK) rc = bindText(stmt, 2, name);
    if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 3, age);
    runAndFinalize(db, stmt, rc);
}

Person KVStore::get(const std::string& tc) {
    std::lock_guard<std::mutex> lock(store_mutex);
    

    if (data_store.find(tc) != data_store.end()) {
        return data_store[tc];
    }
    return Person{"", "", 0};
}

bool KVStore::remove(const std::string& tc) {
    std::lock_guard<std::mutex> lock(store_mutex);
    

    size_t erased = data_store.erase(tc);
    
    if (erased > 0) {
        
        const char* sql = "DELETE FROM citizens WHERE tc = ?1;";

        sqlite3_stmt* stmt = nullptr;
        int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
        if (rc == SQLITE_OK) rc = bindText(stmt, 1, tc);
        runAndFinalize(db, stmt, rc);
        return true;
    }
    return false;


}

size_t KVStore::size() {
    std::lock_guard<std::mutex> lock(store_mutex);
    return data_store.size();
}