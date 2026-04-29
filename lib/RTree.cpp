#include "RTree.h"
#include <limits>

RTree::RTree(int maxEntries)
    : m_maxEntries(maxEntries)
    , m_size(0)
    , m_root(new Node(maxEntries, false, nullptr))
{
}

RTree::~RTree() {
    DeleteTree(m_root);
}

void RTree::DeleteTree(Node* node) {
    if (node == nullptr) return;

    if (!node->IsLeaf()) {
        for (int i = 0; i < node->GetNumEntries(); i++) {
            DeleteTree(node->GetEntry(i));
        }
    }

    delete node;
}

int RTree::Size() const {
    return m_size;
}


bool RTree::IsLeafLevel(Node* node) const {
    if (node->GetNumEntries() == 0) return false;
    return node->GetEntry(0)->IsLeaf();
}


Node* RTree::ChooseLeaf(const Rect& bound) {
    Node* current = m_root;

    // empty tree
    if (current->GetNumEntries() == 0) return current;

    // traverse until we reach the node whose children are leaf entries
    while (!IsLeafLevel(current)) {
        current = PickLeastEnlargement(current, bound);
    }

    return current;
}


Node* RTree::PickLeastEnlargement(Node* node, const Rect& bound) const {
    Node* best            = nullptr;
    double bestEnlargement = std::numeric_limits<double>::max();
    double bestArea        = std::numeric_limits<double>::max();

    for (int i = 0; i < node->GetNumEntries(); i++) {
        Node*  child       = node->GetEntry(i);
        double enlargement = child->GetBound().Enlargement(bound);
        double area        = child->GetBound().Area();

        if (enlargement < bestEnlargement ||
           (enlargement == bestEnlargement && area < bestArea)) {
            best            = child;
            bestEnlargement = enlargement;
            bestArea        = area;
        }
    }

    return best;
}

void RTree::AdjustTree(Node* node, Node* splitNode) {
    while (node != m_root) {
        Node* parent = node->GetParent();

        // recompute and check if bound changed
        Rect oldBound = parent->GetBound();
        parent->RecomputeBounds();
        bool boundChanged = !(parent->GetBound() == oldBound);

        if (splitNode != nullptr) {
            splitNode->SetParent(parent);
            if (!parent->AddEntry(splitNode)) {
                Node* parentSplit = SplitNode(parent, splitNode);
                splitNode = parentSplit;
            } else {
                splitNode = nullptr;
            }
        }

        // if bound didn't change and no split, no need to go further up
        if (!boundChanged && splitNode == nullptr) break;

        node = parent;
    }
}

void RTree::Insert(const Rect& bound, int dataIndex) {
    // create leaf entry
    Node* data_entry = new Node(m_maxEntries, true, nullptr);
    data_entry->SetBound(bound);
    data_entry->SetDataIndex(dataIndex);

    // find best node to insert into
    Node* leaf = ChooseLeaf(bound);

    // try to add entry
    Node* splitNode = nullptr;
    if (!leaf->AddEntry(data_entry)) {
        splitNode = SplitNode(leaf, data_entry);
    }

    // adjust tree upward
    AdjustTree(leaf, splitNode);

    // if root was split, create new root
    if (splitNode != nullptr && splitNode->GetParent() == nullptr) {
        Node* newRoot = new Node(m_maxEntries, false, nullptr);
        newRoot->AddEntry(m_root);
        newRoot->AddEntry(splitNode);
        m_root->SetParent(newRoot);
        splitNode->SetParent(newRoot);
        m_root = newRoot;
    }

    m_size++;
}


Node* RTree::SplitNode(Node* node, Node* entry) {
    // collect all entries + the new one
    Node* all[MAX_ENTRIES + 1];
    for (int i = 0; i < node->GetNumEntries(); i++) {
        all[i] = node->GetEntry(i);
    }
    all[node->GetNumEntries()] = entry;
    int total = node->GetNumEntries() + 1;

    // pick seeds — pair with maximum waste
    int    seed1     = 0, seed2 = 1;
    double worstWaste = std::numeric_limits<double>::lowest();

    for (int i = 0; i < total; i++) {
        for (int j = i + 1; j < total; j++) {
            Rect   combined = all[i]->GetBound().Merged(all[j]->GetBound());
            double waste    = combined.Area()
                            - all[i]->GetBound().Area()
                            - all[j]->GetBound().Area();
            if (waste > worstWaste) {
                worstWaste = waste;
                seed1      = i;
                seed2      = j;
            }
        }
    }

    // create sibling, clear node, assign seeds
    Node* sibling = new Node(m_maxEntries, node->IsLeaf(), node->GetParent());
    node->Clear();
    node->AddEntry(all[seed1]);
    sibling->AddEntry(all[seed2]);

    // track assigned entries
    bool assigned[MAX_ENTRIES + 1] = {};
    assigned[seed1] = true;
    assigned[seed2] = true;
    int remaining   = total - 2;

    while (remaining > 0) {
        int nodeNeeds    = node->GetMinEntries()    - node->GetNumEntries();
        int siblingNeeds = sibling->GetMinEntries() - sibling->GetNumEntries();

        // underfull check — force assign remaining to one group
        if (nodeNeeds >= remaining) {
            for (int i = 0; i < total; i++) {
                if (!assigned[i]) {
                    assigned[i] = true;
                    node->AddEntry(all[i]);
                    remaining--;
                }
            }
            break;
        }

        if (siblingNeeds >= remaining) {
            for (int i = 0; i < total; i++) {
                if (!assigned[i]) {
                    assigned[i] = true;
                    sibling->AddEntry(all[i]);
                    remaining--;
                }
            }
            break;
        }

        // pick next — largest difference in enlargement between two groups
        double bestDiff = std::numeric_limits<double>::lowest();
        int    bestIdx  = -1;
        bool   goToNode = true;

        for (int i = 0; i < total; i++) {
            if (assigned[i]) continue;

            double d1   = node->GetBound().Enlargement(all[i]->GetBound());
            double d2   = sibling->GetBound().Enlargement(all[i]->GetBound());
            double diff = std::abs(d1 - d2);

            if (diff > bestDiff) {
                bestDiff = diff;
                bestIdx  = i;
                goToNode = d1 < d2;
            }
        }

        if (goToNode) node->AddEntry(all[bestIdx]);
        else          sibling->AddEntry(all[bestIdx]);

        assigned[bestIdx] = true;
        remaining--;
    }

    return sibling;
}

//Search
std::vector<int> RTree::Search(const Rect& bound) const {
    std::vector<int> results;
    SearchNode(m_root, bound, results);
    return results;
}

void RTree::SearchNode(Node* node, const Rect& bound, std::vector<int>& results) const {
    if (node->IsLeaf()) {
        if (node->GetBound().Overlap(bound))
            results.push_back(node->GetDataIndex());
        return;
    }

    for (int i = 0; i < node->GetNumEntries(); i++) {
        Node* child = node->GetEntry(i);
        if (child->GetBound().Overlap(bound))
            SearchNode(child, bound, results);
    }
}


//Remove
void RTree::Remove(const Rect& bound, int dataIndex) {
    Node* leaf = FindLeaf(m_root, bound, dataIndex);
    if (leaf == nullptr) return;

    // find and remove the entry
    for (int i = 0; i < leaf->GetNumEntries(); i++) {
        Node* entry = leaf->GetEntry(i);
        if (entry->GetDataIndex() == dataIndex) {
            leaf->RemoveEntry(i);
            delete entry;
            break;
        }
    }

    CondenseTree(leaf);

    // shrink tree if root has only one child
    while (!m_root->IsLeaf() && m_root->GetNumEntries() == 1) {
        Node* oldRoot = m_root;
        m_root        = m_root->GetEntry(0);
        m_root->SetParent(nullptr);
        oldRoot->Clear();
        delete oldRoot;
    }

    m_size--;
}

Node* RTree::FindLeaf(Node* node, const Rect& bound, int dataIndex) {
    if (IsLeafLevel(node)) {
        for (int i = 0; i < node->GetNumEntries(); i++) {
            Node* entry = node->GetEntry(i);
            if (entry->GetDataIndex() == dataIndex &&
                entry->GetBound().Overlap(bound))
                return node;
        }
        return nullptr;
    }

    for (int i = 0; i < node->GetNumEntries(); i++) {
        Node* child = node->GetEntry(i);
        if (child->GetBound().Overlap(bound)) {
            Node* result = FindLeaf(child, bound, dataIndex);
            if (result != nullptr) return result;
        }
    }

    return nullptr;
}

void RTree::CondenseTree(Node* node) {
    std::vector<Node*> reinsert;

    while (node != m_root) {
        Node* parent = node->GetParent();

        if (node->GetNumEntries() < node->GetMinEntries()) {
            // remove from parent, collect entries for reinsertion
            int idx = parent->FindEntry(node);
            parent->RemoveEntry(idx);

            for (int i = 0; i < node->GetNumEntries(); i++) {
                reinsert.push_back(node->GetEntry(i));
            }
            node->Clear();
            delete node;
        } else {
            // just recompute bounds
            node->RecomputeBounds();
        }

        node = parent;
    }

    // reinsert orphaned leaf entries
    for (Node* entry : reinsert) {
        Insert(entry->GetBound(), entry->GetDataIndex());
        delete entry;
    }
}


// Bulk load using STR algorithm
void RTree::BulkLoad(std::vector<std::pair<Rect, int>>& data) {
    if (data.empty()) return;

    // clean up existing tree
    DeleteTree(m_root);
    m_root = nullptr;
    m_size = data.size();

    m_root = STRLoad(data, 0, data.size());
    m_root->SetParent(nullptr);
}

Node* RTree::STRLoad(std::vector<std::pair<Rect, int>>& data, int start, int end) {
    int count = end - start;

    // base case: fits in a single leaf-level node
    if (count <= m_maxEntries) {
        Node* node = new Node(m_maxEntries, false, nullptr);
        for (int i = start; i < end; i++) {
            Node* entry = new Node(m_maxEntries, true, node);
            entry->SetBound(data[i].first);
            entry->SetDataIndex(data[i].second);
            node->AddEntry(entry);
        }
        return node;
    }

    // number of leaf nodes needed
    int numLeaves  = (count + m_maxEntries - 1) / m_maxEntries;

    // number of vertical slices
    int numSlices  = (int)std::ceil(std::sqrt((double)numLeaves));

    // entries per slice
    int sliceSize  = numSlices * m_maxEntries;

    // sort by X center
    std::sort(data.begin() + start, data.begin() + end,
        [](const std::pair<Rect, int>& a, const std::pair<Rect, int>& b) {
            return a.first.CenterX() < b.first.CenterX();
        });

    // build leaf level nodes
    std::vector<Node*> levelNodes;

    for (int s = start; s < end; s += sliceSize) {
        int sliceEnd = std::min(s + sliceSize, end);

        // sort slice by Y center
        std::sort(data.begin() + s, data.begin() + sliceEnd,
            [](const std::pair<Rect, int>& a, const std::pair<Rect, int>& b) {
                return a.first.CenterY() < b.first.CenterY();
            });

        // pack into leaf nodes
        for (int i = s; i < sliceEnd; i += m_maxEntries) {
            int   nodeEnd = std::min(i + m_maxEntries, sliceEnd);
            Node* node    = new Node(m_maxEntries, false, nullptr);

            for (int j = i; j < nodeEnd; j++) {
                Node* entry = new Node(m_maxEntries, true, node);
                entry->SetBound(data[j].first);
                entry->SetDataIndex(data[j].second);
                node->AddEntry(entry);
            }
            levelNodes.push_back(node);
        }
    }

    // build upper levels bottom-up
    while ((int)levelNodes.size() > m_maxEntries) {
        std::vector<Node*> parentNodes;

        int numParents = (levelNodes.size() + m_maxEntries - 1) / m_maxEntries;
        int numPSlices = (int)std::ceil(std::sqrt((double)numParents));
        int pSliceSize = numPSlices * m_maxEntries;

        // sort by X center of bound
        std::sort(levelNodes.begin(), levelNodes.end(),
            [](Node* a, Node* b) {
                return a->GetBound().CenterX() < b->GetBound().CenterX();
            });

        for (int s = 0; s < (int)levelNodes.size(); s += pSliceSize) {
            int sliceEnd = std::min(s + pSliceSize, (int)levelNodes.size());

            // sort slice by Y center
            std::sort(levelNodes.begin() + s, levelNodes.begin() + sliceEnd,
                [](Node* a, Node* b) {
                    return a->GetBound().CenterY() < b->GetBound().CenterY();
                });

            for (int i = s; i < sliceEnd; i += m_maxEntries) {
                int   nodeEnd = std::min(i + m_maxEntries, sliceEnd);
                Node* parent  = new Node(m_maxEntries, false, nullptr);

                for (int j = i; j < nodeEnd; j++) {
                    levelNodes[j]->SetParent(parent);
                    parent->AddEntry(levelNodes[j]);
                }
                parentNodes.push_back(parent);
            }
        }

        levelNodes = parentNodes;
    }

    // remaining nodes fit under one root
    Node* root = new Node(m_maxEntries, false, nullptr);
    for (Node* n : levelNodes) {
        n->SetParent(root);
        root->AddEntry(n);
    }

    return root;
}