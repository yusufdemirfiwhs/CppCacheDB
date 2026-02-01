#include "KVStore.h"
#include <iostream>

// Yardımcı fonksiyon: SQL hatası varsa ekrana basar
void KVStore::checkDBError(int rc, char* errMsg) {
    if (rc != SQLITE_OK) {
        std::cerr << "[SQL ERROR] " << errMsg << std::endl;
        sqlite3_free(errMsg);
    }
}

// Constructor: Sistem açılırken çalışır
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

    // 3. RECOVERY (Kurtarma): Diskten RAM'e yükleme
    // Sistem kapandığında veriler gitmesin diye, açılışta hepsini geri yüklüyoruz.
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

// Destructor: Sistem kapanırken çalışır
KVStore::~KVStore() {
    sqlite3_close(db);
    std::cout << "[LOG] Veritabani kapatildi." << std::endl;
}

void KVStore::put(const std::string& tc, const std::string& name, int age) {
    std::lock_guard<std::mutex> lock(store_mutex);
    
    // 1. Önce RAM'e yaz (HIZ)
    Person p = {tc,name,age};
    data_store[tc] = p;

    // 2. Sonra Diske yaz (GÜVENLİK)
    // REPLACE INTO: Varsa günceller, yoksa ekler.
    std::string sql = "REPLACE INTO citizens (tc,name,age) VALUES ('" + tc + "', '" + name + "', " + std::to_string(age) + ");";
    
    
    
    char* errMsg = 0;
    int rc = sqlite3_exec(db, sql.c_str(), 0, 0, &errMsg);
    checkDBError(rc, errMsg);
}

Person KVStore::get(const std::string& tc) {
    std::lock_guard<std::mutex> lock(store_mutex);
    // Okuma yaparken sadece RAM'den okuyoruz. SQL'e gitmek yok! (Maksimum Performans)
    if (data_store.find(tc) != data_store.end()) {
        return data_store[tc];
    }
    return Person{"", "", 0};
}

bool KVStore::remove(const std::string& tc) {
    std::lock_guard<std::mutex> lock(store_mutex);
    
    // 1. RAM'den sil
    size_t erased = data_store.erase(tc);
    
    if (erased > 0) {
        // 2. Diskten sil
        std::string sql = "DELETE FROM citizens WHERE tc='" + tc + "';";
        char* errMsg = 0;
        int rc = sqlite3_exec(db, sql.c_str(), 0, 0, &errMsg);
        checkDBError(rc, errMsg);
        return true;
    }
    return false;


}

size_t KVStore::size() {
    std::lock_guard<std::mutex> lock(store_mutex);
    return data_store.size();
}