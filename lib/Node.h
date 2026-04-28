#pragma once
#define MAX_ENTRIES 16
#include "Rect.h"
#include <vector>
#include <cassert>

class Node {
public:
    Node(int maxEntries, bool isLeaf, Node* parent = nullptr);

    bool         IsLeaf()      const ;
    int          GetNumEntries()  const ;
    int          GetMaxEntries()  const ;
    Node*        GetParent()      const ;
    bool         IsFull()      const ;
    const Rect&  GetBound()       const ;

    void SetParent(Node* node);
    void SetBounds(const Rect& rect);
    bool AddEntry(Node& e);
    void RemoveEntry(int i);
    const Node* GetEntry(int i) const ;
    Node* GetEntry(int i);

private:
    void ExpandBounds(const Rect& r);
    void RecomputeBounds();

    Rect   m_bound;
    Node*  m_parent;
    int    m_numEntries;
    int    m_maxEntries; // min_entries = max_entries/2
    bool   m_isLeaf;

    Node*  m_entries[MAX_ENTRIES];
};