#include "RTree.h"

#include <boost/geometry.hpp>
#include <boost/geometry/geometries/box.hpp>
#include <boost/geometry/geometries/point.hpp>
#include <boost/geometry/index/rtree.hpp>

#include <algorithm>
#include <gtest/gtest.h>
#include <set>
#include <random>
#include <utility>
#include <vector>

namespace {

namespace bg = boost::geometry;
namespace bgi = boost::geometry::index;

using BoostPoint = bg::model::point<double, 2, bg::cs::cartesian>;
using BoostBox = bg::model::box<BoostPoint>;
using BoostValue = std::pair<BoostBox, int>;

struct RandomDataset {
    std::vector<Rect> rects;
    std::vector<BoostValue> boostValues;
};

struct SimilarityStats {
    double averageCountSimilarity = 0.0;
    double averageIdJaccard = 0.0;
};

void ExpectSameIds(std::vector<int> actual, std::vector<int> expected) {
    std::sort(actual.begin(), actual.end());
    std::sort(expected.begin(), expected.end());
    EXPECT_EQ(actual, expected);
}

BoostBox MakeBoostBox(double minX, double minY, double maxX, double maxY) {
    return BoostBox(BoostPoint(minX, minY), BoostPoint(maxX, maxY));
}

double PositiveOverlapArea(const BoostBox& a, const BoostBox& b) {
    const double minX = std::max(bg::get<bg::min_corner, 0>(a), bg::get<bg::min_corner, 0>(b));
    const double minY = std::max(bg::get<bg::min_corner, 1>(a), bg::get<bg::min_corner, 1>(b));
    const double maxX = std::min(bg::get<bg::max_corner, 0>(a), bg::get<bg::max_corner, 0>(b));
    const double maxY = std::min(bg::get<bg::max_corner, 1>(a), bg::get<bg::max_corner, 1>(b));
    return std::max(0.0, maxX - minX) * std::max(0.0, maxY - minY);
}

RandomDataset GenerateRandomDataset(int count, std::mt19937& rng) {
    std::uniform_real_distribution<double> position(0.0, 1000.0);
    std::uniform_real_distribution<double> size(0.1, 20.0);

    RandomDataset out;
    out.rects.reserve(count);
    out.boostValues.reserve(count);

    for (int i = 0; i < count; ++i) {
        const double x = position(rng);
        const double y = position(rng);
        const double w = size(rng);
        const double h = size(rng);
        out.rects.emplace_back(x, y, x + w, y + h);
        out.boostValues.emplace_back(MakeBoostBox(x, y, x + w, y + h), i);
    }

    return out;
}

using BoostTree = bgi::rtree<BoostValue, bgi::quadratic<8>>;

SimilarityStats ComputeQuerySimilarity(
    const RTree& tree,
    const BoostTree& boostTree,
    std::mt19937& rng,
    int queryCount) {
    std::uniform_real_distribution<double> position(0.0, 1000.0);
    std::uniform_real_distribution<double> size(0.1, 40.0);

    double countSimilaritySum = 0.0;
    double jaccardSum = 0.0;

    for (int i = 0; i < queryCount; ++i) {
        const double x = position(rng);
        const double y = position(rng);
        const double w = size(rng);
        const double h = size(rng);

        const Rect queryRect(x, y, x + w, y + h);
        const BoostBox queryBox = MakeBoostBox(x, y, x + w, y + h);

        std::vector<BoostValue> boostMatches;
        boostTree.query(
            bgi::satisfies([&queryBox](const BoostValue& v) {
                return PositiveOverlapArea(v.first, queryBox) > 0.0;
            }),
            std::back_inserter(boostMatches));

        std::vector<int> expected;
        expected.reserve(boostMatches.size());
        for (const BoostValue& match : boostMatches) {
            expected.push_back(match.second);
        }

        std::vector<int> actual = tree.Search(queryRect);

        const int actualCount = static_cast<int>(actual.size());
        const int expectedCount = static_cast<int>(expected.size());
        const int denom = std::max(1, std::max(actualCount, expectedCount));
        countSimilaritySum += 1.0 - (static_cast<double>(std::abs(actualCount - expectedCount)) / denom);

        std::sort(actual.begin(), actual.end());
        std::sort(expected.begin(), expected.end());
        const std::vector<int> intersection = [&]() {
            std::vector<int> out;
            std::set_intersection(
                actual.begin(), actual.end(),
                expected.begin(), expected.end(),
                std::back_inserter(out));
            return out;
        }();
        const std::vector<int> uni = [&]() {
            std::vector<int> out;
            std::set_union(
                actual.begin(), actual.end(),
                expected.begin(), expected.end(),
                std::back_inserter(out));
            return out;
        }();

        if (uni.empty()) {
            jaccardSum += 1.0;
        } else {
            jaccardSum += static_cast<double>(intersection.size()) / static_cast<double>(uni.size());
        }
    }

    SimilarityStats stats;
    stats.averageCountSimilarity = countSimilaritySum / static_cast<double>(queryCount);
    stats.averageIdJaccard = jaccardSum / static_cast<double>(queryCount);
    return stats;
}

TEST(RTreeTest, EmptyTreeSearchReturnsNoResults) {
    RTree tree(3);
    EXPECT_TRUE(tree.Search(Rect(0, 0, 1, 1)).empty());
    EXPECT_EQ(tree.Size(), 0);
}

TEST(RTreeTest, InsertAndSearchOverlappingBounds) {
    RTree tree(3);

    tree.Insert(Rect(0, 0, 1, 1), 10);
    tree.Insert(Rect(2, 2, 4, 4), 20);
    tree.Insert(Rect(5, 5, 7, 7), 30);

    EXPECT_EQ(tree.Size(), 3);
    ExpectSameIds(tree.Search(Rect(0.5, 0.5, 3.0, 3.0)), {10, 20});
    ExpectSameIds(tree.Search(Rect(8, 8, 9, 9)), {});
}

TEST(RTreeTest, RemoveExistingAndIgnoreMissingEntry) {
    RTree tree(3);

    const Rect first(0, 0, 2, 2);
    const Rect second(3, 3, 5, 5);
    const Rect third(6, 6, 8, 8);

    tree.Insert(first, 1);
    tree.Insert(second, 2);
    tree.Insert(third, 3);

    tree.Remove(second, 2);
    EXPECT_EQ(tree.Size(), 2);
    ExpectSameIds(tree.Search(Rect(0, 0, 10, 10)), {1, 3});

    tree.Remove(second, 999);
    EXPECT_EQ(tree.Size(), 2);
    ExpectSameIds(tree.Search(Rect(0, 0, 10, 10)), {1, 3});
}

TEST(RTreeTest, BulkLoadBuildsSearchableTree) {
    RTree tree(3);
    std::vector<Rect> data = {
        Rect(0, 0, 1, 1),
        Rect(2, 2, 3, 3),
        Rect(4, 4, 5, 5),
        Rect(6, 6, 7, 7),
        Rect(8, 8, 9, 9),
        Rect(10, 10, 11, 11),
    };

    tree.BulkLoad(data);

    EXPECT_EQ(tree.Size(), static_cast<int>(data.size()));
    ExpectSameIds(tree.Search(Rect(1.5, 1.5, 9.5, 9.5)), {1, 2, 3, 4});
}

TEST(RTreeTest, InsertIntoDeepTreeTriggersChooseLeafTraversal) {
    RTree tree(2);

    std::vector<Rect> data;
    for (int i = 0; i < 12; ++i) {
        const double base = static_cast<double>(i) * 2.0;
        data.emplace_back(base, base, base + 1.0, base + 1.0);
    }

    tree.BulkLoad(data);

    const Rect inserted(100.0, 100.0, 101.0, 101.0);
    tree.Insert(inserted, 999);

    EXPECT_EQ(tree.Size(), 13);
    ExpectSameIds(tree.Search(Rect(99.5, 99.5, 101.5, 101.5)), {999});
}

TEST(RTreeTest, BoundaryTouchOnlyReturnsNoAreaOverlap) {
    RTree tree(3);

    tree.Insert(Rect(0, 0, 1, 1), 42);
    ExpectSameIds(tree.Search(Rect(1, 1, 2, 2)), {});
}

TEST(RTreeTest, DuplicateBoundsKeepAllDataIndices) {
    RTree tree(3);

    tree.Insert(Rect(1, 1, 2, 2), 101);
    tree.Insert(Rect(1, 1, 2, 2), 102);
    tree.Insert(Rect(1, 1, 2, 2), 103);

    ExpectSameIds(tree.Search(Rect(1, 1, 2, 2)), {101, 102, 103});
}

TEST(RTreeTest, RemovingAllEntriesRestoresEmptySearch) {
    RTree tree(3);
    const Rect a(0, 0, 1, 1);
    const Rect b(2, 2, 3, 3);

    tree.Insert(a, 1);
    tree.Insert(b, 2);
    tree.Remove(a, 1);
    tree.Remove(b, 2);

    EXPECT_EQ(tree.Size(), 0);
    EXPECT_TRUE(tree.Search(Rect(-10, -10, 10, 10)).empty());
}

TEST(RTreeTest, SingleRootSplitSearchesAllEntries) {
    RTree tree(2);

    tree.Insert(Rect(0, 0, 1, 1), 7);
    tree.Insert(Rect(2, 2, 3, 3), 8);
    tree.Insert(Rect(4, 4, 5, 5), 9);

    EXPECT_EQ(tree.Size(), 3);
    ExpectSameIds(tree.Search(Rect(-1, -1, 8, 8)), {7, 8, 9});
}

// Recursively verifies that every internal node's MBR is exactly the union
// of its children's MBRs (no stale or incorrect bounding boxes).
void ValidateInternalMBRs(const Node* node, const std::string& path) {
    if (node->IsLeaf()) return;

    for (int i = 0; i < node->GetNumEntries(); i++) {
        ValidateInternalMBRs(node->GetEntry(i), path + "/" + std::to_string(i));
    }

    // Recompute what the bound should be from children
    if (node->GetNumEntries() == 0) return;

    Rect expected = node->GetEntry(0)->GetBound();
    for (int i = 1; i < node->GetNumEntries(); i++) {
        expected = expected.Merged(node->GetEntry(i)->GetBound());
    }

    const Rect actual = node->GetBound();
    EXPECT_EQ(actual, expected) << "Stale MBR at node path " << path;
}

TEST(RTreeTest, InternalNodeMBRsAreCorrectAfterInserts) {
    RTree tree(3);
    for (int i = 0; i < 30; ++i) {
        const double b = static_cast<double>(i) * 5.0;
        tree.Insert(Rect(b, b, b + 3.0, b + 3.0), i);
    }
    ValidateInternalMBRs(tree.GetRoot(), "root");
}

TEST(RTreeTest, InternalNodeMBRsAreCorrectAfterRemoves) {
    RTree tree(3);
    std::vector<Rect> rects;
    for (int i = 0; i < 30; ++i) {
        const double b = static_cast<double>(i) * 5.0;
        rects.emplace_back(b, b, b + 3.0, b + 3.0);
        tree.Insert(rects.back(), i);
    }
    // Remove every other entry
    for (int i = 0; i < 30; i += 2)
        tree.Remove(rects[i], i);

    ValidateInternalMBRs(tree.GetRoot(), "root");
}

TEST(RTreeTest, InternalNodeMBRsAreCorrectAfterRandomInserts) {
    std::mt19937 rng(20260430);
    std::uniform_real_distribution<double> pos(0.0, 500.0);
    std::uniform_real_distribution<double> sz(1.0, 30.0);

    RTree tree(8);
    for (int i = 0; i < 500; ++i) {
        const double x = pos(rng), y = pos(rng);
        tree.Insert(Rect(x, y, x + sz(rng), y + sz(rng)), i);
    }
    ValidateInternalMBRs(tree.GetRoot(), "root");
}

// ---------------------------------------------------------------------------
// Structural invariant helpers
// ---------------------------------------------------------------------------

// Returns the number of leaf entries reachable from this node.
int CountLeafEntries(const Node* node) {
    if (node->IsLeaf()) return 1;
    int total = 0;
    for (int i = 0; i < node->GetNumEntries(); i++)
        total += CountLeafEntries(node->GetEntry(i));
    return total;
}

// Returns the depth of the leftmost leaf path (0 = this node is a leaf).
int LeafDepth(const Node* node) {
    if (node->IsLeaf()) return 0;
    return 1 + LeafDepth(node->GetEntry(0));
}

// Checks that every leaf is exactly at the expected depth.
void ValidateUniformDepth(const Node* node, int expectedDepth, int currentDepth) {
    if (node->IsLeaf()) {
        EXPECT_EQ(currentDepth, expectedDepth) << "Leaf at wrong depth";
        return;
    }
    for (int i = 0; i < node->GetNumEntries(); i++)
        ValidateUniformDepth(node->GetEntry(i), expectedDepth, currentDepth + 1);
}

// Checks that every non-root node has between minEntries and maxEntries children.
void ValidateEntryCounts(const Node* node, bool isRoot, int totalEntries) {
    if (node->IsLeaf()) return;

    for (int i = 0; i < node->GetNumEntries(); i++) {
        const Node* child = node->GetEntry(i);
        if (!child->IsLeaf()) {
            // internal child must satisfy min/max
            if (!isRoot || totalEntries > child->GetMaxEntries()) {
                EXPECT_GE(child->GetNumEntries(), child->GetMinEntries())
                    << "Internal node underfull";
            }
            EXPECT_LE(child->GetNumEntries(), child->GetMaxEntries())
                << "Internal node overfull";
            ValidateEntryCounts(child, false, totalEntries);
        }
    }
}

void ValidateStructure(const RTree& tree) {
    const Node* root = tree.GetRoot();
    const int size = tree.Size();

    // 1. Reachable leaf count matches Size()
    if (size > 0)
        EXPECT_EQ(CountLeafEntries(root), size) << "Reachable leaves != Size()";

    // 2. All leaves at the same depth
    if (size > 0 && root->GetNumEntries() > 0) {
        int expected = LeafDepth(root);
        ValidateUniformDepth(root, expected, 0);
    }

    // 3. Node entry counts within bounds (skip if tiny tree)
    ValidateEntryCounts(root, true, size);
}

TEST(RTreeStructureTest, StructureIsValidAfterInserts) {
    RTree tree(3);
    for (int i = 0; i < 40; ++i) {
        const double b = static_cast<double>(i) * 4.0;
        tree.Insert(Rect(b, b, b + 2.0, b + 2.0), i);
        ValidateStructure(tree);
    }
}

TEST(RTreeStructureTest, StructureIsValidAfterRemoves) {
    RTree tree(3);
    std::vector<Rect> rects;
    for (int i = 0; i < 30; ++i) {
        const double b = static_cast<double>(i) * 5.0;
        rects.emplace_back(b, b, b + 3.0, b + 3.0);
        tree.Insert(rects.back(), i);
    }
    for (int i = 0; i < 30; i += 2) {
        tree.Remove(rects[i], i);
        ValidateStructure(tree);
    }
}

TEST(RTreeStructureTest, StructureIsValidAfterRandomOps) {
    std::mt19937 rng(20260430);
    std::uniform_real_distribution<double> pos(0.0, 500.0);
    std::uniform_real_distribution<double> sz(1.0, 20.0);

    RTree tree(8);
    std::vector<std::pair<Rect, int>> inserted;

    for (int i = 0; i < 500; ++i) {
        const double x = pos(rng), y = pos(rng);
        inserted.emplace_back(Rect(x, y, x + sz(rng), y + sz(rng)), i);
        tree.Insert(inserted.back().first, i);
    }
    ValidateStructure(tree);

    for (int i = 0; i < 200; ++i) {
        tree.Remove(inserted[i].first, inserted[i].second);
    }
    ValidateStructure(tree);
}

TEST(RTreeStructureTest, ReachableLeafCountMatchesBoostAfterInserts) {
    constexpr int kCount = 500;
    std::mt19937 rng(20260430);
    std::uniform_real_distribution<double> pos(0.0, 500.0);
    std::uniform_real_distribution<double> sz(1.0, 20.0);

    RTree tree(8);
    BoostTree boostTree;
    std::vector<std::tuple<Rect, BoostBox, int>> inserted;

    for (int i = 0; i < kCount; ++i) {
        const double x = pos(rng), y = pos(rng);
        const double w = sz(rng), h = sz(rng);
        const Rect r(x, y, x + w, y + h);
        const BoostBox b = MakeBoostBox(x, y, x + w, y + h);
        inserted.emplace_back(r, b, i);
        tree.Insert(r, i);
        boostTree.insert(BoostValue(b, i));
    }

    EXPECT_EQ(tree.Size(),                    static_cast<int>(boostTree.size()));
    EXPECT_EQ(CountLeafEntries(tree.GetRoot()), tree.Size());
}

TEST(RTreeStructureTest, ReachableLeafCountMatchesBoostAfterRemoves) {
    constexpr int kInsert = 500;
    constexpr int kRemove = 200;
    std::mt19937 rng(20260430);
    std::uniform_real_distribution<double> pos(0.0, 500.0);
    std::uniform_real_distribution<double> sz(1.0, 20.0);

    RTree tree(8);
    BoostTree boostTree;
    std::vector<std::tuple<Rect, BoostBox, int>> inserted;

    for (int i = 0; i < kInsert; ++i) {
        const double x = pos(rng), y = pos(rng);
        const double w = sz(rng), h = sz(rng);
        const Rect r(x, y, x + w, y + h);
        const BoostBox b = MakeBoostBox(x, y, x + w, y + h);
        inserted.emplace_back(r, b, i);
        tree.Insert(r, i);
        boostTree.insert(BoostValue(b, i));
    }

    for (int i = 0; i < kRemove; ++i) {
        const auto& [r, b, id] = inserted[i];
        tree.Remove(r, id);
        boostTree.remove(BoostValue(b, id));
    }

    EXPECT_EQ(tree.Size(),                    static_cast<int>(boostTree.size()));
    EXPECT_EQ(CountLeafEntries(tree.GetRoot()), tree.Size());
}

TEST(RTreeSimilarityTest, BulkLoadMatchesBoostRandomDataUpTo1000) {
    for (const int count : {100, 500, 1000}) {
        std::mt19937 rng(20260429 + count);
        const RandomDataset dataset = GenerateRandomDataset(count, rng);

        RTree tree(8);
        std::vector<Rect> data = dataset.rects;
        tree.BulkLoad(data);

        BoostTree boostTree(
            dataset.boostValues.begin(), dataset.boostValues.end());

        std::mt19937 queryRng(9000 + count);
        const SimilarityStats stats = ComputeQuerySimilarity(tree, boostTree, queryRng, 120);
        EXPECT_GE(stats.averageCountSimilarity, 0.95);
    }
}

TEST(RTreeSimilarityTest, InsertSequenceSimilarityMatchesBoostUpTo1000) {
    constexpr int kCount = 1000;
    std::mt19937 rng(424242);
    std::uniform_real_distribution<double> position(0.0, 1000.0);
    std::uniform_real_distribution<double> size(0.1, 20.0);

    std::vector<Rect> data;
    data.reserve(kCount);

    RTree tree(8);
    BoostTree boostTree;

    for (int i = 0; i < kCount; ++i) {
        const double x = position(rng);
        const double y = position(rng);
        const double w = size(rng);
        const double h = size(rng);

        data.emplace_back(x, y, x + w, y + h);
        const BoostValue value(MakeBoostBox(x, y, x + w, y + h), i);

        tree.Insert(data.back(), i);
        boostTree.insert(value);
    }

    EXPECT_EQ(tree.Size(), kCount);

    std::mt19937 queryRng(1111);
    const SimilarityStats similarity = ComputeQuerySimilarity(tree, boostTree, queryRng, 120);
    EXPECT_GE(similarity.averageCountSimilarity, 0.95);
    EXPECT_GE(similarity.averageIdJaccard, 0.90);
}

TEST(RTreeSimilarityTest, InsertRemoveSequenceSimilarityMatchesBoostUpTo1000) {
    constexpr int kInsert = 1000;
    constexpr int kRemove = 300;
    std::mt19937 rng(777777);
    std::uniform_real_distribution<double> position(0.0, 1000.0);
    std::uniform_real_distribution<double> size(0.1, 20.0);

    RTree tree(8);
    BoostTree boostTree;

    std::vector<std::tuple<Rect, BoostBox, int>> inserted;
    inserted.reserve(kInsert);

    for (int i = 0; i < kInsert; ++i) {
        const double x = position(rng);
        const double y = position(rng);
        const double w = size(rng);
        const double h = size(rng);
        const Rect r(x, y, x + w, y + h);
        const BoostBox b = MakeBoostBox(x, y, x + w, y + h);
        inserted.emplace_back(r, b, i);
        tree.Insert(r, i);
        boostTree.insert(BoostValue(b, i));
    }

    EXPECT_EQ(tree.Size(), kInsert);

    for (int i = 0; i < kRemove; ++i) {
        const auto& [r, b, id] = inserted[i];
        tree.Remove(r, id);
        boostTree.remove(BoostValue(b, id));
    }

    EXPECT_EQ(tree.Size(), kInsert - kRemove);

    std::mt19937 queryRng(5555);
    const SimilarityStats similarity = ComputeQuerySimilarity(tree, boostTree, queryRng, 120);
    EXPECT_GE(similarity.averageCountSimilarity, 0.90);
    EXPECT_GE(similarity.averageIdJaccard, 0.85);
}

} // namespace
