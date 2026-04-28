#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>
#include "Rect.h"
#include "Node.h"

class RTree {
public:

    explicit RTree(std::size_t maxEntries = 8, std::size_t minEntries = 4) 
            : root(nullptr), m_maxEntries(maxEntries), m_minEntries(minEntries) {} ;
    RTree(const std::vector<Rect>& bulkRects, std::size_t maxEntries = 8, std::size_t minEntries = 4);

    void insert(const Rect& rect);
    std::vector<Rect> search(const Rect& query) const;


    std::size_t size() const noexcept;
    void clear();
private:
    Node* root;
    std::size_t m_maxEntries;
    std::size_t m_minEntries;

    void insert(Node* node, const Rect& rect);
    void split(Node* node);

};
