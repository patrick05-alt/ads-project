import os

# 1. Record.h
record_h = """#ifndef RECORD_H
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
"""
with open('c:/Users/Lebowski/Documents/School/ads/project/core-engine/Record.h', 'w') as f: f.write(record_h)

def patch_tree(file_path, prefix):
    with open(file_path, 'r') as f: content = f.read()
    
    # Replace criteria int with string
    content = content.replace("std::string name;\n    int criteria;", "std::string criteria;")
    content = content.replace("std::string getFullName() { return \"" + prefix + "-\" + name; }", 
                              "std::string getFullName() { return \"" + prefix + "-\" + criteria; }")
    
    # Replace getKey
    old_get_key = """    long long getKey(const Record& r) {
        if (criteria == 1) return r.reg_date;
        if (criteria == 2) return r.time_spent;
        return r.id;
    }"""
    new_get_key = """    long long getKey(const Record& r) {
        if (r.keys.count(criteria)) return r.keys.at(criteria);
        return r.id;
    }"""
    content = content.replace(old_get_key, new_get_key)
    
    # Replace constructor
    if prefix == "b-tree":
        content = content.replace("BTree(int t, const std::string& name, int criteria) : root(nullptr), t(t), next_page_id(1), name(name), criteria(criteria) {}",
                                  "BTree(int t, const std::string& criteria) : root(nullptr), t(t), next_page_id(1), criteria(criteria) {}")
    else:
        # e.g. RBTree(const std::string& name, int criteria) : root(nullptr), name(name), criteria(criteria) {}
        cls_name = file_path.split('/')[-1].split('.')[0]
        if prefix == "binomial":
             content = content.replace("BinomialHeap(const std::string& name, int criteria) : head(nullptr), name(name), criteria(criteria) {}",
                                  "BinomialHeap(const std::string& criteria) : head(nullptr), criteria(criteria) {}")
        else:
            content = content.replace(cls_name + "(const std::string& name, int criteria) : root(nullptr), name(name), criteria(criteria) {}",
                                  cls_name + "(const std::string& criteria) : root(nullptr), criteria(criteria) {}")
            
    # Replace "structure": "rb-tree-" << name
    content = content.replace("<< name", "<< criteria")
    content = content.replace("std::vector<Record>& database", "std::map<int, Record>& database")
    content = content.replace("for (const auto& rec : database)", "for (const auto& pair : database)")
    content = content.replace("insertInternal(rec)", "insertInternal(pair.second)")
    
    with open(file_path, 'w') as f: f.write(content)

patch_tree('c:/Users/Lebowski/Documents/School/ads/project/core-engine/RBTree.h', 'rb-tree')
patch_tree('c:/Users/Lebowski/Documents/School/ads/project/core-engine/BST.h', 'bst')
patch_tree('c:/Users/Lebowski/Documents/School/ads/project/core-engine/BTree.h', 'b-tree')
patch_tree('c:/Users/Lebowski/Documents/School/ads/project/core-engine/BinomialHeap.h', 'binomial')

# main.cpp rewrite
main_cpp = """#include <iostream>
#include <string>
#include <map>
#include <vector>
#include "ActiveTree.h"
#include "Record.h"
#include "RBTree.h"
#include "BTree.h"
#include "BST.h"
#include "BinomialHeap.h"

std::string active_tree = "rb-tree-id";
int operation_count = 0;
std::map<int, Record> database;

std::map<std::string, RBTree*> rb_trees;
std::map<std::string, BTree*> b_trees;
std::map<std::string, BST*> bst_trees;
std::map<std::string, BinomialHeap*> bh_trees;

int main() {
    std::string command;
    std::cout << "{\\"action\\": \\"ready\\", \\"engine\\": \\"c++\\"}\\n";
    std::cout.flush();

    while (std::cin >> command) {
        if (command == "create_index") {
            std::string criteria;
            std::cin >> criteria;
            if (rb_trees.find(criteria) == rb_trees.end()) {
                rb_trees[criteria] = new RBTree(criteria);
                b_trees[criteria] = new BTree(3, criteria);
                bst_trees[criteria] = new BST(criteria);
                bh_trees[criteria] = new BinomialHeap(criteria);
            }
        } else if (command == "insert") {
            int id;
            int num_keys;
            std::cin >> id >> num_keys;
            Record rec(id);
            for (int i = 0; i < num_keys; ++i) {
                std::string k; long long v;
                std::cin >> k >> v;
                rec.keys[k] = v;
            }
            
            operation_count = 0;
            database[id] = rec;
            
            for (auto const& [crit, tree] : rb_trees) tree->insert(rec);
            for (auto const& [crit, tree] : b_trees) tree->insert(rec);
            for (auto const& [crit, tree] : bst_trees) tree->insert(rec);
            for (auto const& [crit, tree] : bh_trees) tree->insert(rec);
            
            std::cout << "{\\"action\\": \\"user_inserted\\", \\"id\\": " << id << ", \\"ops\\": " << operation_count << "}\\n";
            std::cout.flush();

        } else if (command == "delete") {
            int id;
            std::cin >> id;
            operation_count = 0;
            database.erase(id);
            
            for (auto const& [crit, tree] : rb_trees) tree->deleteNode(id);
            for (auto const& [crit, tree] : b_trees) tree->deleteNode(id);
            for (auto const& [crit, tree] : bst_trees) tree->deleteNode(id);
            for (auto const& [crit, tree] : bh_trees) tree->rebuild(database);
            
            std::cout << "{\\"action\\": \\"user_deleted\\", \\"id\\": " << id << ", \\"ops\\": " << operation_count << "}\\n";
            std::cout.flush();

        } else if (command == "set_active_tree") {
            std::cin >> active_tree;
            std::cout << "{\\"action\\": \\"active_tree_set\\", \\"tree\\": \\"" << active_tree << "\\"}\\n";
            std::cout.flush();

        } else if (command == "search") {
            long long key;
            std::cin >> key;
            operation_count = 0;
            
            size_t pos = active_tree.find_last_of('-');
            if (pos != std::string::npos) {
                std::string type = active_tree.substr(0, pos);
                std::string crit = active_tree.substr(pos + 1);
                
                if (type == "rb-tree" && rb_trees.count(crit)) rb_trees[crit]->visualSearch(key);
                else if (type == "b-tree" && b_trees.count(crit)) b_trees[crit]->visualSearch(key);
                else if (type == "bst" && bst_trees.count(crit)) bst_trees[crit]->visualSearch(key);
            }
            std::cout << "{\\"action\\": \\"search_complete\\", \\"key\\": " << key << ", \\"ops\\": " << operation_count << "}\\n";
            std::cout.flush();

        } else if (command == "range_query") {
            long long min_key, max_key;
            std::cin >> min_key >> max_key;
            operation_count = 0;
            
            size_t pos = active_tree.find_last_of('-');
            if (pos != std::string::npos) {
                std::string type = active_tree.substr(0, pos);
                std::string crit = active_tree.substr(pos + 1);
                if (type == "b-tree" && b_trees.count(crit)) b_trees[crit]->visualRangeQuery(min_key, max_key);
            }
            std::cout << "{\\"action\\": \\"range_complete\\", \\"min\\": " << min_key << ", \\"max\\": " << max_key << ", \\"ops\\": " << operation_count << "}\\n";
            std::cout.flush();

        } else if (command == "dump_tree") {
            std::string treeName;
            std::cin >> treeName;
            
            size_t pos = treeName.find_last_of('-');
            if (pos != std::string::npos) {
                std::string type = treeName.substr(0, pos);
                std::string crit = treeName.substr(pos + 1);
                
                if (type == "rb-tree" && rb_trees.count(crit)) rb_trees[crit]->dumpTree();
                else if (type == "b-tree" && b_trees.count(crit)) b_trees[crit]->dumpTree();
                else if (type == "bst" && bst_trees.count(crit)) bst_trees[crit]->dumpTree();
                else if (type == "binomial" && bh_trees.count(crit)) bh_trees[crit]->dumpTree();
            }
        } else if (command == "exit") {
            break;
        } else {
            std::cout << "{\\"error\\": \\"unknown command\\"}\\n";
            std::cout.flush();
        }
    }
    return 0;
}
"""
with open('c:/Users/Lebowski/Documents/School/ads/project/core-engine/main.cpp', 'w') as f: f.write(main_cpp)
