#ifndef AVLFLIGHT_H
#define AVLFLIGHT_H

#include "Flight.h"

struct AVLNode
{
    Flight* data;
    AVLNode* left;
    AVLNode* right;
    int height;
};

// Module 5: same index as the BST but it balances itself
class AVLflight
{
public:
    AVLflight();
    ~AVLflight();

    bool insert(Flight* flight);
    Flight* search(const string& callsign) const;
    bool remove(const string& callsign);
    void inorderTraversal() const;
    int height() const;
    int size() const;
    int getRotationCount() const;
    void destroyTree();

private:
    AVLNode* root;
    int nodeCount;
    int rotationCount;

    int heightOf(AVLNode* node) const;
    int balanceOf(AVLNode* node) const;
    void updateHeight(AVLNode* node);
    AVLNode* rotateLeft(AVLNode* node);
    AVLNode* rotateRight(AVLNode* node);
    AVLNode* rotateLeftRight(AVLNode* node);
    AVLNode* rotateRightLeft(AVLNode* node);
    AVLNode* rebalance(AVLNode* node);
    AVLNode* insertNode(AVLNode* node, Flight* flight, bool& added);
    AVLNode* removeNode(AVLNode* node, const string& key, bool& removed);
    void inorderPrint(AVLNode* node, int& number) const;
    void destroy(AVLNode* node);
};

#endif
