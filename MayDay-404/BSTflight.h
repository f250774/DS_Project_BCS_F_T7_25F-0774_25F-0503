#ifndef BSTFLIGHT_H
#define BSTFLIGHT_H

#include "Flight.h"

struct BSTNode
{
    Flight* data;
    BSTNode* left;
    BSTNode* right;
};

// Module 4: flight manifest ordered by callsign
class BSTflight
{
public:
    BSTflight();
    ~BSTflight();

    bool insert(Flight* flight);
    Flight* search(const string& callsign) const;
    bool remove(const string& callsign);
    void inorderTraversal() const;
    void displayByPrefix(const string& prefix) const;
    int height() const;
    int size() const;
    void destroyTree();

private:
    BSTNode* root;
    int nodeCount;

    BSTNode* insertNode(BSTNode* node, Flight* flight, bool& added);
    BSTNode* removeNode(BSTNode* node, const string& key, bool& removed);
    void inorderPrint(BSTNode* node, int& number) const;
    void prefixPrint(BSTNode* node, const string& prefix, int& found) const;
    int heightOf(BSTNode* node) const;
    void destroy(BSTNode* node);
};

#endif
