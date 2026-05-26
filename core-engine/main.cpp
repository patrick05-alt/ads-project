#include <iostream>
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
    std::cout << "{\"action\": \"ready\", \"engine\": \"c++\"}\n";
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
            
            std::cout << "{\"action\": \"user_inserted\", \"id\": " << id << ", \"ops\": " << operation_count << "}\n";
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
            
            std::cout << "{\"action\": \"user_deleted\", \"id\": " << id << ", \"ops\": " << operation_count << "}\n";
            std::cout.flush();

        } else if (command == "set_active_tree") {
            std::cin >> active_tree;
            std::cout << "{\"action\": \"active_tree_set\", \"tree\": \"" << active_tree << "\"}\n";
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
            std::cout << "{\"action\": \"search_complete\", \"key\": " << key << ", \"ops\": " << operation_count << "}\n";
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
            std::cout << "{\"action\": \"range_complete\", \"min\": " << min_key << ", \"max\": " << max_key << ", \"ops\": " << operation_count << "}\n";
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
            std::cout << "{\"error\": \"unknown command\"}\n";
            std::cout.flush();
        }
    }
    return 0;
}
