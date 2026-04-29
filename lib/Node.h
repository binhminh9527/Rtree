#pragma once
#define MAX_ENTRIES 16
#include "Rect.h"
#include <vector>
#include <cassert>

class Node {
public:
    explicit Node(int maxEntries, bool isLeaf, Node* parent = nullptr);

    bool         IsLeaf()         const;
    int          GetNumEntries()  const;
    int          GetMaxEntries()  const;
    int          GetMinEntries()  const;
    Node*        GetParent()      const;
    bool         IsFull()         const;
    const Rect&  GetBound()       const;

    void        SetParent(Node* node);
    void        SetBound(const Rect& rect);
    void        SetDataIndex(int i);
    bool        AddEntry(Node* e);
    void        RemoveEntry(int i);
    void        Clear();
    const Node* GetEntry(int i) const;
    Node*       GetEntry(int i);
    int         FindEntry(const Node* e) const;
    bool        Overlap(const Rect& r)  const;
    bool        Contains(const Rect& r)  const;
    int         GetDataIndex() const;
    void        RecomputeBounds();
private:
    void ExpandBounds(const Rect& r);
    
    Rect   m_bound;
    Node*  m_parent;
    int    m_numEntries;
    int    m_maxEntries;
    bool   m_isLeaf;
    int    m_dataIndex;

    Node*  m_entries[MAX_ENTRIES];
};