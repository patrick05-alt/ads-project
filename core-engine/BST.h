#ifndef BST_H
#define BST_H

#include <iostream>
#include <string>
#include "Record.h"
#include "ActiveTree.h"

struct BSTNode {
    Record data;
    BSTNode *left, *right, *parent;

    BSTNode(const Record& data) : data(data), left(nullptr), right(nullptr), parent(nullptr) {}
};

class BST {
private:
    BSTNode* root;
    std::string criteria;

    long long getKey(const Record& r) {
        if (r.keys.count(criteria)) return r.keys.at(criteria);
        return r.id;
    }

    std::string getFullName() { return "bst-" + criteria; }
    bool isActive() { return active_tree == getFullName(); }

    void stepDump(const std::string& msg, int highlight_id = -1) {
        if (!isActive()) return;
        operation_count++;
        std::cout << "{\"action\": \"step_msg\", \"msg\": \"" << msg << "\", \"ops\": " << operation_count << "}\n";
        dumpTree(highlight_id);
    }

    BSTNode* searchVisual(BSTNode* root, long long target_key) {
        BSTNode* curr = root;
        while (curr) {
            stepDump("Searching: Comparing with " + std::to_string(getKey(curr->data)), curr->data.id);
            if (getKey(curr->data) == target_key) {
                stepDump("Found matching key!", curr->data.id);
                return curr;
            } else if (target_key < getKey(curr->data)) {
                curr = curr->left;
            } else {
                curr = curr->right;
            }
        }
        stepDump("Search finished. Key not found.");
        return nullptr;
    }

    BSTNode* insertHelper(BSTNode* root, BSTNode* pt) {
        if (root == nullptr) return pt;
        stepDump("Traversing Node " + std::to_string(root->data.id), root->data.id);
        if (getKey(pt->data) < getKey(root->data)) {
            root->left = insertHelper(root->left, pt);
            root->left->parent = root;
        } else {
            root->right = insertHelper(root->right, pt);
            root->right->parent = root;
        }
        return root;
    }

    void traverseJSON(BSTNode* n, int highlight_id) {
        if (!n) return;
        int parent_id = n->parent ? n->parent->data.id : -1;
        std::cout << "{\"action\": \"tree_node\", \"structure\": \"bst-" << criteria << "\", \"node\": " << n->data.id 
                  << ", \"key\": " << getKey(n->data) << ", \"parent\": " << parent_id;
        if (n->data.id == highlight_id) std::cout << ", \"highlight\": true";
        std::cout << "}\n";
        traverseJSON(n->left, highlight_id);
        traverseJSON(n->right, highlight_id);
    }

    BSTNode* search(BSTNode* n, int id) {
        if (!n) return nullptr;
        stepDump("Traversing Node " + std::to_string(n->data.id), n->data.id);
        if (n->data.id == id) return n;
        BSTNode* l = search(n->left, id);
        if (l) return l;
        return search(n->right, id);
    }

    BSTNode* minimum(BSTNode* node) {
        while (node->left != nullptr) node = node->left;
        return node;
    }

    void transplant(BSTNode* u, BSTNode* v) {
        if (u->parent == nullptr) root = v;
        else if (u == u->parent->left) u->parent->left = v;
        else u->parent->right = v;
        if (v != nullptr) v->parent = u->parent;
    }

public:
    BST(const std::string& criteria) : root(nullptr), criteria(criteria) {}

    void visualSearch(long long key) {
        stepDump("Starting visual search for key " + std::to_string(key) + "...");
        searchVisual(root, key);
    }

    void insert(const Record& data) {
        stepDump("Inserting Node " + std::to_string(data.id));
        BSTNode* pt = new BSTNode(data);
        root = insertHelper(root, pt);
        stepDump("Insertion Finalized.", data.id);
    }

    void deleteNode(int id) {
        stepDump("Searching for Node " + std::to_string(id) + " to Delete");
        BSTNode* z = search(root, id);
        if (!z) return;
        stepDump("Node Found. Deleting...", id);
        if (z->left == nullptr) {
            transplant(z, z->right);
        } else if (z->right == nullptr) {
            transplant(z, z->left);
        } else {
            BSTNode* y = minimum(z->right);
            if (y->parent != z) {
                transplant(y, y->right);
                y->right = z->right;
                y->right->parent = y;
            }
            transplant(z, y);
            y->left = z->left;
            y->left->parent = y;
        }
        delete z;
        stepDump("Deletion Complete.");
    }

    void dumpTree(int highlight_id = -1) {
        std::cout << "{\"action\": \"tree_dump_start\", \"structure\": \"bst-" << criteria << "\"}\n";
        traverseJSON(root, highlight_id);
        std::cout << "{\"action\": \"tree_dump_end\", \"structure\": \"bst-" << criteria << "\"}\n";
        std::cout.flush();
    }
};

#endif
