#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>
#include "Rect.h"
#include "Node.h"

#pragma once
#include "Node.h"
#include <vector>

class RTree {
public:
    explicit RTree(int maxEntries = 9);
    ~RTree();

    void             Insert(const Rect& bound, int dataIndex);
    void             Remove(const Rect& bound, int dataIndex);
    std::vector<int> Search(const Rect& bound) const;
    void             BulkLoad(std::vector<Rect>& data);
    int              Size() const;
    Node*            GetRoot() const { return m_root; }

private:
    // insert
    Node* ChooseLeaf(const Rect& bound);
    Node* SplitNode(Node* node, Node* entry);
    void  AdjustTree(Node* n, Node*& nn);

    // remove
    Node* FindLeaf(Node* node, const Rect& bound, int dataIndex);
    void  CondenseTree(Node* node);

    // search
    void  SearchNode(Node* node, const Rect& bound, std::vector<int>& results) const;

    // bulk load
    Node* STRLoad(std::vector<Rect>& data, int start, int end);

    // utils
    bool  IsLeafLevel(Node* node)                          const;
    Node* PickLeastEnlargement(Node* node, const Rect& bound) const;
    void  DeleteTree(Node* node);

    Node* m_root;
    int   m_maxEntries;
    int   m_size;
};