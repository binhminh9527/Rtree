#include "RTree.h"

#include <cassert>
#include <iostream>
#include <vector>

int main() {
    using Rect = RTree::Rect;

    RTree tree(4, 2);
    tree.insert({0, 0, 1, 1});
    tree.insert({2, 2, 3, 3});
    tree.insert({5, 5, 6, 6});

    const auto hits = tree.search({0.5, 0.5, 2.5, 2.5});
    assert(hits.size() == 2);

    const bool saved = tree.saveToBinary("rtree.bin");
    assert(saved);

    RTree loaded = RTree::loadFromBinary("rtree.bin");
    assert(loaded.size() == 3);

    const auto hitsLoaded = loaded.search({4.9, 4.9, 6.1, 6.1});
    assert(hitsLoaded.size() == 1);

    std::vector<Rect> bulkData = {
        {0, 0, 1, 1},
        {10, 10, 11, 11},
        {20, 20, 21, 21},
        {30, 30, 31, 31},
        {40, 40, 41, 41},
        {50, 50, 51, 51},
    };

    RTree bulkTree(bulkData, 4, 2);
    assert(bulkTree.size() == bulkData.size());

    const auto bulkHits = bulkTree.search({9.5, 9.5, 20.5, 20.5});
    assert(bulkHits.size() == 2);

    std::cout << "RTree tests passed.\n";
    return 0;
}
