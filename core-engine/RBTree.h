#ifndef RBTREE_H
#define RBTREE_H

#include <iostream>
#include <string>
#include "Record.h"
#include "ActiveTree.h"

enum Color { RED, BLACK };

struct Node {
    Record data;
    Color color;
    Node *left, *right, *parent;

    Node(const Record& data) : data(data), color(RED), left(nullptr), right(nullptr), parent(nullptr) {}
};

class RBTree {
private:
    Node* root;
    std::string criteria;

    long long getKey(const Record& r) {
        if (r.keys.count(criteria)) return r.keys.at(criteria);
        return r.id;
    }

    std::string getFullName() { return "rb-tree-" + criteria; }
    bool isActive() { return active_tree == getFullName(); }

    void stepDump(const std::string& msg, int highlight_id = -1) {
        if (!isActive()) return;
        operation_count++;
        std::cout << "{\"action\": \"step_msg\", \"msg\": \"" << msg << "\", \"ops\": " << operation_count << "}\n";
        dumpTree(highlight_id);
    }

    Node* searchVisual(Node* root, long long target_key) {
        Node* curr = root;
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

    void rotateLeft(Node*& root, Node*& pt) {
        stepDump("Rotating Left on Node " + std::to_string(pt->data.id), pt->data.id);
        Node* pt_right = pt->right;
        pt->right = pt_right->left;
        if (pt->right != nullptr) pt->right->parent = pt;
        pt_right->parent = pt->parent;
        if (pt->parent == nullptr) root = pt_right;
        else if (pt == pt->parent->left) pt->parent->left = pt_right;
        else pt->parent->right = pt_right;
        pt_right->left = pt;
        pt->parent = pt_right;
    }

    void rotateRight(Node*& root, Node*& pt) {
        stepDump("Rotating Right on Node " + std::to_string(pt->data.id), pt->data.id);
        Node* pt_left = pt->left;
        pt->left = pt_left->right;
        if (pt->left != nullptr) pt->left->parent = pt;
        pt_left->parent = pt->parent;
        if (pt->parent == nullptr) root = pt_left;
        else if (pt == pt->parent->left) pt->parent->left = pt_left;
        else pt->parent->right = pt_left;
        pt_left->right = pt;
        pt->parent = pt_left;
    }

    void fixInsert(Node*& root, Node*& pt) {
        Node* parent_pt = nullptr;
        Node* grand_parent_pt = nullptr;

        while ((pt != root) && (pt->color != BLACK) && (pt->parent->color == RED)) {
            parent_pt = pt->parent;
            grand_parent_pt = pt->parent->parent;

            if (parent_pt == grand_parent_pt->left) {
                Node* uncle_pt = grand_parent_pt->right;
                if (uncle_pt != nullptr && uncle_pt->color == RED) {
                    stepDump("Color Flip: Uncle is RED", grand_parent_pt->data.id);
                    grand_parent_pt->color = RED;
                    parent_pt->color = BLACK;
                    uncle_pt->color = BLACK;
                    pt = grand_parent_pt;
                } else {
                    if (pt == parent_pt->right) {
                        rotateLeft(root, parent_pt);
                        pt = parent_pt;
                        parent_pt = pt->parent;
                    }
                    rotateRight(root, grand_parent_pt);
                    std::swap(parent_pt->color, grand_parent_pt->color);
                    pt = parent_pt;
                }
            } else {
                Node* uncle_pt = grand_parent_pt->left;
                if ((uncle_pt != nullptr) && (uncle_pt->color == RED)) {
                    stepDump("Color Flip: Uncle is RED", grand_parent_pt->data.id);
                    grand_parent_pt->color = RED;
                    parent_pt->color = BLACK;
                    uncle_pt->color = BLACK;
                    pt = grand_parent_pt;
                } else {
                    if (pt == parent_pt->left) {
                        rotateRight(root, parent_pt);
                        pt = parent_pt;
                        parent_pt = pt->parent;
                    }
                    rotateLeft(root, grand_parent_pt);
                    std::swap(parent_pt->color, grand_parent_pt->color);
                    pt = parent_pt;
                }
            }
        }
        if (root->color != BLACK) {
            root->color = BLACK;
            stepDump("Coloring Root Black", root->data.id);
        }
    }

    Node* BSTInsert(Node* root, Node* pt) {
        if (root == nullptr) return pt;
        stepDump("Traversing Node " + std::to_string(root->data.id), root->data.id);
        if (getKey(pt->data) < getKey(root->data)) {
            root->left = BSTInsert(root->left, pt);
            root->left->parent = root;
        } else {
            root->right = BSTInsert(root->right, pt);
            root->right->parent = root;
        }
        return root;
    }

    void traverseJSON(Node* n, int highlight_id) {
        if (!n) return;
        int parent_id = n->parent ? n->parent->data.id : -1;
        std::cout << "{\"action\": \"tree_node\", \"structure\": \"rb-tree-" << criteria << "\", \"node\": " << n->data.id 
                  << ", \"key\": " << getKey(n->data) << ", \"color\": \"" << (n->color == RED ? "red" : "black") << "\", \"parent\": " << parent_id;
        if (n->data.id == highlight_id) std::cout << ", \"highlight\": true";
        std::cout << "}\n";
        traverseJSON(n->left, highlight_id);
        traverseJSON(n->right, highlight_id);
    }

    Node* search(Node* n, int id) {
        if (!n) return nullptr;
        stepDump("Traversing Node " + std::to_string(n->data.id), n->data.id);
        if (n->data.id == id) return n;
        Node* l = search(n->left, id);
        if (l) return l;
        return search(n->right, id);
    }

public:
    RBTree(const std::string& criteria) : root(nullptr), criteria(criteria) {}

    void visualSearch(long long key) {
        stepDump("Starting visual search for key " + std::to_string(key) + "...");
        searchVisual(root, key);
    }

    void insert(const Record& data) {
        Node* pt = new Node(data);
        stepDump("Inserting Node " + std::to_string(data.id));
        root = BSTInsert(root, pt);
        stepDump("Standard BST Insert Complete. Checking Violations...", data.id);
        fixInsert(root, pt);
        stepDump("Insertion Finalized.", data.id);
    }

    void deleteNode(int id) {
        stepDump("Searching for Node " + std::to_string(id) + " to Delete");
        Node* z = search(root, id);
        if (!z) return;
        stepDump("Node Found. Deleting...", id);
        Node* y = z;
        Node* x;
        if (z->left == nullptr) {
            x = z->right;
            transplant(z, z->right);
        } else if (z->right == nullptr) {
            x = z->left;
            transplant(z, z->left);
        } else {
            y = minimum(z->right);
            x = y->right;
            if (y->parent == z) {
                if (x) x->parent = y;
            } else {
                transplant(y, y->right);
                y->right = z->right;
                y->right->parent = y;
            }
            transplant(z, y);
            y->left = z->left;
            y->left->parent = y;
            y->color = z->color;
        }
        delete z;
        stepDump("Deletion Complete.");
    }

    void transplant(Node* u, Node* v) {
        if (u->parent == nullptr) root = v;
        else if (u == u->parent->left) u->parent->left = v;
        else u->parent->right = v;
        if (v != nullptr) v->parent = u->parent;
    }

    Node* minimum(Node* node) {
        while (node->left != nullptr) node = node->left;
        return node;
    }

    void dumpTree(int highlight_id = -1) {
        std::cout << "{\"action\": \"tree_dump_start\", \"structure\": \"rb-tree-" << criteria << "\"}\n";
        traverseJSON(root, highlight_id);
        std::cout << "{\"action\": \"tree_dump_end\", \"structure\": \"rb-tree-" << criteria << "\"}\n";
        std::cout.flush();
    }
};

#endif
