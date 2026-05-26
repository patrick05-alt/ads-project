#ifndef RECORD_H
#define RECORD_H
#include <map>
#include <string>

struct Record {
    int id;
    std::map<std::string, long long> keys;

    Record() : id(0) {}
    Record(int id) : id(id) {}
};
#endif
