cmake_minimum_required(VERSION 3.10)
project(CppCacheDB VERSION 1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

include_directories(include)

find_package(Threads REQUIRED)
# SQLite'ı bulmaya çalışıyoruz
find_package(SQLite3 REQUIRED)

add_executable(CppCacheDB src/main.cpp src/KVStore.cpp)

# KRİTİK NOKTA: Hem Thread hem SQLite kütüphanesini açıkça bağlıyoruz.
# Eğer "SQLite::SQLite3" hata verirse, direkt "sqlite3" yazarak Linux'a "git libsqlite3'ü bul" diyoruz.
target_link_libraries(CppCacheDB PRIVATE Threads::Threads sqlite3)
