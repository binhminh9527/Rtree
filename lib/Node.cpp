#include "Node.h"
#include "Rect.h"
#include <cassert>

bool         Node::IsLeaf()      const { return m_isLeaf; }
int          Node::GetNumEntries()  const { return m_numEntries; }
int          Node::GetMaxEntries()  const { return m_maxEntries; }
Node*        Node::GetParent()      const { return m_parent; }
bool         Node::IsFull()      const { return m_numEntries == m_maxEntries; }
const Rect&  Node::GetBound()       const { return m_bound; }
void         Node::SetParent(Node* node) { m_parent = node; }
void         Node::SetBounds(const Rect& rect) { m_bound = rect; }

const Node* Node::GetEntry(int i) const {
    assert(i >= 0 && i < m_numEntries);
    return m_entries[i];
}

Node* Node::GetEntry(int i) {
    assert(i >= 0 && i < m_numEntries);
    return m_entries[i];
}

bool Node::AddEntry( Node& e) {
    if (IsFull()) 
        return false;
    
    m_entries[m_numEntries++] = &e;
    
    ExpandBounds(e.GetBound());
    
    return true;
}


void Node::RemoveEntry(int i) {
    if (i < 0 || i >= m_numEntries) return;

    if(m_entries[i] != nullptr) delete m_entries[i];

    for (int j = i; j < m_numEntries - 1; ++j) {
        m_entries[j] = m_entries[j + 1];
    }

    --m_numEntries;

    RecomputeBounds();
}

void Node::ExpandBounds(const Rect& r) {
    if (m_numEntries == 0) {
        m_bound = r;
    } else {
        m_bound = m_bound.Merged(r);
    }
}

void Node::RecomputeBounds() {
    if (m_numEntries == 0) {
        m_bound = Rect();
        return;
    } 
    m_bound = MultipleMerged(m_entries, m_numEntries);
}