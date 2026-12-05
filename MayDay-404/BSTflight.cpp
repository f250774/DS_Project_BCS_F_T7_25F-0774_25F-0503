#include "BSTflight.h"
#include "Utils.h"
#include <iostream>

BSTflight::BSTflight()
{
    root = nullptr;
    nodeCount = 0;
}

BSTflight::~BSTflight()
{
    destroyTree();
}

BSTNode* BSTflight::insertNode(BSTNode* node, Flight* flight, bool& added)
{
    if (node == nullptr)
    {
        BSTNode* fresh = new BSTNode;
        fresh->data = flight;
        fresh->left = nullptr;
        fresh->right = nullptr;
        added = true;
        return fresh;
    }
    if (flight->callsign < node->data->callsign)
        node->left = insertNode(node->left, flight, added);
    else if (flight->callsign > node->data->callsign)
        node->right = insertNode(node->right, flight, added);
    // same callsign -> do nothing
    return node;
}

bool BSTflight::insert(Flight* flight)
{
    if (flight == nullptr)
        return false;
    bool added = false;
    root = insertNode(root, flight, added);
    if (added)
        nodeCount++;
    return added;
}

Flight* BSTflight::search(const string& callsign) const
{
    string key = toUpperText(callsign);
    BSTNode* current = root;
    while (current != nullptr)
    {
        if (key == current->data->callsign)
            return current->data;
        if (key < current->data->callsign)
            current = current->left;
        else
            current = current->right;
    }
    return nullptr;
}

BSTNode* BSTflight::removeNode(BSTNode* node, const string& key, bool& removed)
{
    if (node == nullptr)
        return nullptr;
    if (key < node->data->callsign)
    {
        node->left = removeNode(node->left, key, removed);
    }
    else if (key > node->data->callsign)
    {
        node->right = removeNode(node->right, key, removed);
    }
    else
    {
        removed = true;
        // 0 or 1 child
        if (node->left == nullptr)
        {
            BSTNode* child = node->right;
            delete node;
            return child;
        }
        if (node->right == nullptr)
        {
            BSTNode* child = node->left;
            delete node;
            return child;
        }
        // 2 children: copy the inorder successor and delete it from the right side
        BSTNode* successor = node->right;
        while (successor->left != nullptr)
            successor = successor->left;
        node->data = successor->data;
        bool dummy = false;
        node->right = removeNode(node->right, successor->data->callsign, dummy);
    }
    return node;
}

bool BSTflight::remove(const string& callsign)
{
    bool removed = false;
    root = removeNode(root, toUpperText(callsign), removed);
    if (removed)
        nodeCount--;
    return removed;
}

void BSTflight::inorderPrint(BSTNode* node, int& number) const
{
    if (node == nullptr)
        return;
    inorderPrint(node->left, number);
    Flight* f = node->data;
    cout << "  " << padRight(intToText(number) + ".", 4) << padRight(f->callsign, 9) << padRight(f->aircraftType, 16)
         << padRight(f->airline, 10) << padRight(f->currentSector, 22) << "-> " << shortName(f->assignedRunway) << "\n";
    number++;
    inorderPrint(node->right, number);
}

void BSTflight::inorderTraversal() const
{
    cout << "\nFLIGHT MANIFEST (BST in-order, alphabetical by callsign)\n";
    if (root == nullptr)
    {
        cout << "  (empty)\n";
        return;
    }
    int number = 1;
    inorderPrint(root, number);
}

// range query, e.g. all flights starting with "BB"
void BSTflight::prefixPrint(BSTNode* node, const string& prefix, int& found) const
{
    if (node == nullptr)
        return;
    string key = node->data->callsign;
    string part = key.substr(0, prefix.length());
    // only go left/right when that side can still have matching keys
    if (prefix <= part)
        prefixPrint(node->left, prefix, found);
    if (part == prefix)
    {
        cout << "  " << padRight(key, 9) << padRight(node->data->aircraftType, 16) << node->data->airline << "\n";
        found++;
    }
    if (prefix >= part)
        prefixPrint(node->right, prefix, found);
}

void BSTflight::displayByPrefix(const string& prefix) const
{
    string upper = toUpperText(prefix);
    cout << "\nFlights in manifest starting with \"" << upper << "\":\n";
    int found = 0;
    prefixPrint(root, upper, found);
    if (found == 0)
        cout << "  (none)\n";
}

int BSTflight::heightOf(BSTNode* node) const
{
    if (node == nullptr)
        return 0;
    int l = heightOf(node->left);
    int r = heightOf(node->right);
    return 1 + (l > r ? l : r);
}

int BSTflight::height() const
{
    return heightOf(root);
}

int BSTflight::size() const
{
    return nodeCount;
}

void BSTflight::destroy(BSTNode* node)
{
    if (node == nullptr)
        return;
    destroy(node->left);
    destroy(node->right);
    delete node;
}

void BSTflight::destroyTree()
{
    destroy(root);
    root = nullptr;
    nodeCount = 0;
}
