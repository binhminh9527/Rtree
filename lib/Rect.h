#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

class Node;

struct Rect;
Rect MultipleMerged(Node* entries[], int numEntries);

struct Rect {
protected:
    double minX = 0.0;
    double minY = 0.0;
    double maxX = 0.0;
    double maxY = 0.0;

public:
    Rect();
    Rect(double minX, double minY, double maxX, double maxY) ;
    bool   IsIntersects(const Rect& other) const;
    double Area() const;
    Rect   Merged(const Rect& other) const;
    double Enlargement(const Rect& other) const;

    bool   Contains(const Rect& other) const;
    double Overlap(const Rect& other) const;
    double CentreX() const;
    double CentreY() const;
    bool operator==(const Rect& other) const;
    friend Rect MultipleMerged(Node* entries[], int numEntries);

};

struct Point : public Rect {
    Point(double x, double y) {
        minX = maxX = x;
        minY = maxY = y;
    }
};