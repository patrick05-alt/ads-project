#ifndef BTREE_H
#define BTREE_H

#include <iostream>
#include <vector>
#include <string>
#include "Record.h"
#include "ActiveTree.h"

class BTreeNode {
public:
    int page_id;
    bool leaf;
    std::vector<Record> keys; 
    std::vector<BTreeNode*> children;

    BTreeNode(int id, bool l) : page_id(id), leaf(l) {}
};

class BTree {
    BTreeNode* root;
    int t; 
    int next_page_id;
    std::string criteria;

    long long getKey(const Record& r) {
        if (r.keys.count(criteria)) return r.keys.at(criteria);
        return r.id;
    }

    std::string getFullName() { return "b-tree-" + criteria; }
    bool isActive() { return active_tree == getFullName(); }

    void stepDump(const std::string& msg, int highlight_id = -1) {
        if (!isActive()) return;
        operation_count++;
        std::cout << "{\"action\": \"step_msg\", \"msg\": \"" << msg << "\", \"ops\": " << operation_count << "}\n";
        dumpTree(highlight_id);
    }

    void searchVisual(BTreeNode* x, long long target_key) {
        if (!x) return;
        stepDump("Searching Page " + std::to_string(x->page_id), x->page_id);
        int i = 0;
        while (i < x->keys.size() && target_key > getKey(x->keys[i])) {
            i++;
        }
        if (i < x->keys.size() && target_key == getKey(x->keys[i])) {
            stepDump("Found matching key in Page " + std::to_string(x->page_id), x->page_id);
            return;
        }
        if (x->leaf) {
            stepDump("Reached leaf. Key not found.");
            return;
        }
        searchVisual(x->children[i], target_key);
    }

    void rangeQueryVisual(BTreeNode* x, long long min_key, long long max_key) {
        if (!x) return;
        stepDump("Range Query: Checking Page " + std::to_string(x->page_id), x->page_id);
        int i = 0;
        for (i = 0; i < x->keys.size(); i++) {
            if (!x->leaf && min_key <= getKey(x->keys[i])) {
                rangeQueryVisual(x->children[i], min_key, max_key);
            }
            if (getKey(x->keys[i]) >= min_key && getKey(x->keys[i]) <= max_key) {
                stepDump("Range Match: Key " + std::to_string(getKey(x->keys[i])) + " in Page " + std::to_string(x->page_id), x->page_id);
            }
            if (getKey(x->keys[i]) > max_key) {
                break;
            }
        }
        if (!x->leaf && i <= x->keys.size()) {
            rangeQueryVisual(x->children[i], min_key, max_key);
        }
    }

public:
    BTree(int t, const std::string& criteria) : root(nullptr), t(t), next_page_id(1), criteria(criteria) {}

    void visualSearch(long long key) {
        stepDump("Starting B-Tree search for key " + std::to_string(key) + "...");
        searchVisual(root, key);
    }

    void visualRangeQuery(long long min_key, long long max_key) {
        stepDump("Starting B-Tree Range Query for " + std::to_string(min_key) + " to " + std::to_string(max_key) + "...");
        rangeQueryVisual(root, min_key, max_key);
        stepDump("Range Query Complete.");
    }

    void insert(const Record& rec) {
        stepDump("Inserting Key " + std::to_string(getKey(rec)) + " (ID: " + std::to_string(rec.id) + ")");
        if (!root) {
            root = new BTreeNode(next_page_id++, true);
            root->keys.push_back(rec);
            stepDump("Created Root Page " + std::to_string(root->page_id), root->page_id);
            return;
        }

        if (root->keys.size() == 2 * t - 1) {
            BTreeNode* s = new BTreeNode(next_page_id++, false);
            stepDump("Root Full. Splitting... Created Page " + std::to_string(s->page_id), s->page_id);
            s->children.push_back(root);
            splitChild(s, 0, root);
            int i = 0;
            if (getKey(s->keys[0]) < getKey(rec)) i++;
            insertNonFull(s->children[i], rec);
            root = s;
        } else {
            insertNonFull(root, rec);
        }
        stepDump("Insertion Finalized.");
    }

    void insertNonFull(BTreeNode* x, const Record& rec) {
        stepDump("Traversing Page " + std::to_string(x->page_id), x->page_id);
        int i = x->keys.size() - 1;
        long long k = getKey(rec);
        if (x->leaf) {
            x->keys.push_back(Record()); 
            while (i >= 0 && getKey(x->keys[i]) > k) {
                x->keys[i + 1] = x->keys[i];
                i--;
            }
            x->keys[i + 1] = rec;
            stepDump("Inserted into Leaf Page " + std::to_string(x->page_id), x->page_id);
        } else {
            while (i >= 0 && getKey(x->keys[i]) > k) i--;
            i++;
            if (x->children[i]->keys.size() == 2 * t - 1) {
                stepDump("Child Page Full. Splitting...", x->page_id);
                splitChild(x, i, x->children[i]);
                if (getKey(x->keys[i]) < k) i++;
            }
            insertNonFull(x->children[i], rec);
        }
    }

    void splitChild(BTreeNode* x, int i, BTreeNode* y) {
        BTreeNode* z = new BTreeNode(next_page_id++, y->leaf);
        for (int j = 0; j < t - 1; j++) z->keys.push_back(y->keys[j + t]);
        if (!y->leaf) {
            for (int j = 0; j < t; j++) z->children.push_back(y->children[j + t]);
            y->children.resize(t);
        }
        x->children.insert(x->children.begin() + i + 1, z);
        x->keys.insert(x->keys.begin() + i, y->keys[t - 1]);
        y->keys.resize(t - 1);
        stepDump("Split complete. New sibling Page " + std::to_string(z->page_id), x->page_id);
    }

    void deleteNode(int id) {
        stepDump("Searching for ID " + std::to_string(id) + " to Delete");
        bool found = deleteSimple(root, id);
        if (found) {
            stepDump("Node deleted.");
        }
    }

    bool deleteSimple(BTreeNode* x, int id) {
        if (!x) return false;
        stepDump("Checking Page " + std::to_string(x->page_id), x->page_id);
        for (size_t i = 0; i < x->keys.size(); i++) {
            if (x->keys[i].id == id) {
                x->keys.erase(x->keys.begin() + i);
                return true;
            }
        }
        for (size_t i = 0; i < x->children.size(); i++) {
            if (deleteSimple(x->children[i], id)) return true;
        }
        return false;
    }

    void traverseJSON(BTreeNode* n, int parent_id, int highlight_id) {
        if (!n) return;
        std::cout << "{\"action\": \"tree_node\", \"structure\": \"b-tree-" << criteria << "\", \"page_id\": " << n->page_id 
                  << ", \"parent_page\": " << parent_id;
        if (n->page_id == highlight_id) std::cout << ", \"highlight\": true";
        std::cout << ", \"keys\": [";
        for (size_t i = 0; i < n->keys.size(); i++) {
            std::cout << "{\"id\": " << n->keys[i].id << ", \"key\": " << getKey(n->keys[i]) << "}" << (i < n->keys.size() - 1 ? "," : "");
        }
        std::cout << "]}\n";
        for (BTreeNode* child : n->children) {
            traverseJSON(child, n->page_id, highlight_id);
        }
    }

    void dumpTree(int highlight_id = -1) {
        std::cout << "{\"action\": \"tree_dump_start\", \"structure\": \"b-tree-" << criteria << "\"}\n";
        traverseJSON(root, -1, highlight_id);
        std::cout << "{\"action\": \"tree_dump_end\", \"structure\": \"b-tree-" << criteria << "\"}\n";
        std::cout.flush();
    }
};

#endif
