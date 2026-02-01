#ifndef KVSTORE_H
#define KVSTORE_H

#include <unordered_map>
#include <string>
#include <mutex>
#include <iostream>
#include <sqlite3.h>
using namespace std;

struct Person{
    string tc;
    string name;
    int age;
};


class KVStore{
    private: 
    unordered_map<string,Person> data_store;    

    mutable mutex store_mutex;

    sqlite3* db;
    public:

    KVStore();
    ~KVStore();
    void put(const string & tc, const string & name, int age);
    
    Person get(const string & tc);

    void checkDBError(int rc, char* errMsg);
    
    bool remove(const string & tc);

    size_t size();

};


#endif