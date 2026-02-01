#include "crow_all.h"
#include "KVStore.h"

int main() {
    
    KVStore db;

    crow::SimpleApp app;

    CROW_ROUTE(app, "/api/vatandas/ekle").methods(crow::HTTPMethod::POST)
    ([&db](const crow::request& req) {
        auto x = crow::json::load(req.body);
        if (!x) return crow::response(400, "Hatali JSON formati");
        if(!x.has("tc") || !x.has("name") || !x.has("age")) {
            return crow::response(400, "Eksik alanlar var");
        }
        std::string tc= x["tc"].s();
        std::string name = x["name"].s();
        int age= x["age"].i();

        
        db.put(tc,name,age);
        return crow::response(200, "Kayit Basarili");
    });

    // 2. Endpoint: Veri Okuma (GET)
    CROW_ROUTE(app, "/api/vatandas/<string>").methods(crow::HTTPMethod::GET)
    ([&db](std::string tc) {
        Person p = db.get(tc);
        if (p.tc == "") return crow::response(404, "Vatandas Bulunamadi");
        
        crow::json::wvalue json_resp;
        json_resp["tc"] = p.tc;
        json_resp["name"] = p.name;
        json_resp["age"] = p.age;

        return crow::response(json_resp);
    });

    CROW_ROUTE(app, "/api/vatandas/<string>").methods(crow::HTTPMethod::DELETE)
    ([&db](std::string tc) {
        bool deleted = db.remove(tc);
        if (deleted) return crow::response(200, "Silindi");
        return crow::response(404, "Silinecek kayit yok");
    });

    app.port(18080).multithreaded().run();
}