#ifndef BINOMIALHEAP_H
#define BINOMIALHEAP_H

#include <iostream>
#include <string>
#include <map>
#include "Record.h"
#include "ActiveTree.h"

struct BinomialNode {
    Record data;
    int degree;
    BinomialNode *parent, *child, *sibling;

    BinomialNode(const Record& data) : data(data), degree(0), parent(nullptr), child(nullptr), sibling(nullptr) {}
};

class BinomialHeap {
private:
    BinomialNode* head;
    std::string criteria;

    long long getKey(const Record& r) {
        if (r.keys.count(criteria)) return r.keys.at(criteria);
        return r.id;
    }

    std::string getFullName() { return "binomial-" + criteria; }
    bool isActive() { return active_tree == getFullName(); }

    void stepDump(const std::string& msg, int highlight_id = -1) {
        if (!isActive()) return;
        operation_count++;
        std::cout << "{\"action\": \"step_msg\", \"msg\": \"" << msg << "\", \"ops\": " << operation_count << "}\n";
        dumpTree(highlight_id);
    }

    void link(BinomialNode* y, BinomialNode* z) {
        stepDump("Linking Node " + std::to_string(y->data.id) + " under Node " + std::to_string(z->data.id), z->data.id);
        y->parent = z;
        y->sibling = z->child;
        z->child = y;
        z->degree++;
    }

    BinomialNode* merge(BinomialNode* h1, BinomialNode* h2) {
        if (!h1) return h2;
        if (!h2) return h1;
        BinomialNode* res = nullptr;
        BinomialNode** pos = &res;
        while (h1 && h2) {
            if (h1->degree <= h2->degree) {
                *pos = h1;
                h1 = h1->sibling;
            } else {
                *pos = h2;
                h2 = h2->sibling;
            }
            pos = &(*pos)->sibling;
        }
        *pos = h1 ? h1 : h2;
        return res;
    }

    BinomialNode* unionHeaps(BinomialNode* h1, BinomialNode* h2) {
        BinomialNode* h = merge(h1, h2);
        if (!h) return h;
        
        BinomialNode* prev_x = nullptr;
        BinomialNode* x = h;
        BinomialNode* next_x = x->sibling;

        while (next_x != nullptr) {
            if ((x->degree != next_x->degree) || (next_x->sibling != nullptr && next_x->sibling->degree == x->degree)) {
                prev_x = x;
                x = next_x;
            } else {
                if (getKey(x->data) <= getKey(next_x->data)) {
                    x->sibling = next_x->sibling;
                    link(next_x, x);
                } else {
                    if (prev_x == nullptr) {
                        h = next_x;
                    } else {
                        prev_x->sibling = next_x;
                    }
                    link(x, next_x);
                    x = next_x;
                }
            }
            next_x = x->sibling;
        }
        return h;
    }

    void traverseJSON(BinomialNode* n, int parent_id, int highlight_id) {
        while (n != nullptr) {
            std::cout << "{\"action\": \"tree_node\", \"structure\": \"binomial-" << criteria << "\", \"node\": " << n->data.id 
                      << ", \"key\": " << getKey(n->data) << ", \"degree\": " << n->degree << ", \"parent\": " << parent_id;
            if (n->data.id == highlight_id) std::cout << ", \"highlight\": true";
            std::cout << "}\n";
            if (n->child) traverseJSON(n->child, n->data.id, highlight_id);
            n = n->sibling;
        }
    }

    void clear(BinomialNode* n) {
        while (n) {
            clear(n->child);
            BinomialNode* sib = n->sibling;
            delete n;
            n = sib;
        }
    }

    void insertInternal(const Record& data) {
        BinomialNode* x = new BinomialNode(data);
        stepDump("Inserting Node " + std::to_string(data.id) + " (Key: " + std::to_string(getKey(data)) + ")");
        head = unionHeaps(head, x);
    }

public:
    BinomialHeap(const std::string& criteria) : head(nullptr), criteria(criteria) {}

    void insert(const Record& data) {
        insertInternal(data);
        stepDump("Insertion & Union Complete.");
    }

    void rebuild(const std::map<int, Record>& db) {
        clear(head);
        head = nullptr;
        operation_count = 0;
        stepDump("Rebuilding Binomial Heap...");
        for (auto const& [id, rec] : db) {
            insertInternal(rec);
        }
        stepDump("Rebuild Complete.");
    }

    void dumpTree(int highlight_id = -1) {
        std::cout << "{\"action\": \"tree_dump_start\", \"structure\": \"binomial-" << criteria << "\"}\n";
        traverseJSON(head, -1, highlight_id);
        std::cout << "{\"action\": \"tree_dump_end\", \"structure\": \"binomial-" << criteria << "\"}\n";
        std::cout.flush();
    }

    ~BinomialHeap() {
        clear(head);
    }
};

#endif
