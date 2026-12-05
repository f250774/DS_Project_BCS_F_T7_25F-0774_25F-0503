#include "AVLflight.h"
#include "Utils.h"
#include <iostream>

AVLflight::AVLflight()
{
    root = nullptr;
    nodeCount = 0;
    rotationCount = 0;
}

AVLflight::~AVLflight()
{
    destroyTree();
}

int AVLflight::heightOf(AVLNode* node) const
{
    if (node == nullptr)
        return 0;
    return node->height;
}

int AVLflight::balanceOf(AVLNode* node) const
{
    if (node == nullptr)
        return 0;
    return heightOf(node->left) - heightOf(node->right);
}

void AVLflight::updateHeight(AVLNode* node)
{
    int l = heightOf(node->left);
    int r = heightOf(node->right);
    node->height = 1 + (l > r ? l : r);
}

// right-right case: x is right heavy, so its right child y becomes the new root
AVLNode* AVLflight::rotateLeft(AVLNode* x)
{
    AVLNode* y = x->right;
    x->right = y->left;
    y->left = x;
    updateHeight(x);
    updateHeight(y);
    rotationCount++;
    return y;
}

AVLNode* AVLflight::rotateRight(AVLNode* y)
{
    AVLNode* x = y->left;
    y->left = x->right;
    x->right = y;
    updateHeight(y);
    updateHeight(x);
    rotationCount++;
    return x;
}

// left-right case: left child is right heavy
AVLNode* AVLflight::rotateLeftRight(AVLNode* node)
{
    node->left = rotateLeft(node->left);
    return rotateRight(node);
}

// right-left case: right child is left heavy
AVLNode* AVLflight::rotateRightLeft(AVLNode* node)
{
    node->right = rotateRight(node->right);
    return rotateLeft(node);
}

AVLNode* AVLflight::rebalance(AVLNode* node)
{
    updateHeight(node);
    int balance = balanceOf(node);
    if (balance > 1)
    {
        if (balanceOf(node->left) >= 0)
            return rotateRight(node);
        return rotateLeftRight(node);
    }
    if (balance < -1)
    {
        if (balanceOf(node->right) <= 0)
            return rotateLeft(node);
        return rotateRightLeft(node);
    }
    return node;
}

AVLNode* AVLflight::insertNode(AVLNode* node, Flight* flight, bool& added)
{
    if (node == nullptr)
    {
        AVLNode* fresh = new AVLNode;
        fresh->data = flight;
        fresh->left = nullptr;
        fresh->right = nullptr;
        fresh->height = 1;
        added = true;
        return fresh;
    }
    if (flight->callsign < node->data->callsign)
        node->left = insertNode(node->left, flight, added);
    else if (flight->callsign > node->data->callsign)
        node->right = insertNode(node->right, flight, added);
    else
        return node;
    return rebalance(node);
}

bool AVLflight::insert(Flight* flight)
{
    if (flight == nullptr)
        return false;
    bool added = false;
    root = insertNode(root, flight, added);
    if (added)
        nodeCount++;
    return added;
}

Flight* AVLflight::search(const string& callsign) const
{
    string key = toUpperText(callsign);
    AVLNode* current = root;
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

AVLNode* AVLflight::removeNode(AVLNode* node, const string& key, bool& removed)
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
        if (node->left == nullptr || node->right == nullptr)
        {
            AVLNode* child = (node->left != nullptr) ? node->left : node->right;
            delete node;
            return child;
        }
        AVLNode* successor = node->right;
        while (successor->left != nullptr)
            successor = successor->left;
        node->data = successor->data;
        bool dummy = false;
        node->right = removeNode(node->right, successor->data->callsign, dummy);
    }
    return rebalance(node);
}

bool AVLflight::remove(const string& callsign)
{
    bool removed = false;
    root = removeNode(root, toUpperText(callsign), removed);
    if (removed)
        nodeCount--;
    return removed;
}

void AVLflight::inorderPrint(AVLNode* node, int& number) const
{
    if (node == nullptr)
        return;
    inorderPrint(node->left, number);
    cout << "  " << padRight(intToText(number) + ".", 4) << padRight(node->data->callsign, 9)
         << "(node height " << node->height << ")\n";
    number++;
    inorderPrint(node->right, number);
}

void AVLflight::inorderTraversal() const
{
    cout << "\nAVL FLIGHT INDEX (in-order)\n";
    if (root == nullptr)
    {
        cout << "  (empty)\n";
        return;
    }
    int number = 1;
    inorderPrint(root, number);
}

int AVLflight::height() const
{
    return heightOf(root);
}

int AVLflight::size() const
{
    return nodeCount;
}

int AVLflight::getRotationCount() const
{
    return rotationCount;
}

void AVLflight::destroy(AVLNode* node)
{
    if (node == nullptr)
        return;
    destroy(node->left);
    destroy(node->right);
    delete node;
}

void AVLflight::destroyTree()
{
    destroy(root);
    root = nullptr;
    nodeCount = 0;
    rotationCount = 0;
}
