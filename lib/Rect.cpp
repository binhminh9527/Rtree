#include "Rect.h"
#include "Node.h"
#include <algorithm>

Rect::Rect() 
: minX(0.0), minY(0.0), maxX(0.0), maxY(0.0) 
{}
Rect::Rect(double minX, double minY, double maxX, double maxY) 
: minX(minX), minY(minY), maxX(maxX), maxY(maxY) 
{}

bool Rect::IsIntersects(const Rect& other) const {
    return minX <= other.maxX && maxX >= other.minX && 
           minY <= other.maxY && maxY >= other.minY;
}

double Rect::Area() const {
    return (maxX - minX) * (maxY - minY);
}

Rect Rect::Merged(const Rect& other) const {
    Rect r;
    r.minX = std::min(minX, other.minX);
    r.minY = std::min(minY, other.minY);
    r.maxX = std::max(maxX, other.maxX);
    r.maxY = std::max(maxY, other.maxY);
    return r;
}

double Rect::Enlargement(const Rect& other) const {
    return Merged(other).Area() - Area();
}

bool Rect::Contains(const Rect& other) const {
    return minX <= other.minX && 
           minY <= other.minY &&
           maxX >= other.maxX && 
           maxY >= other.maxY;
}

double Rect::Overlap(const Rect& other) const {
    double xOverlap = std::max(0.0, std::min(maxX, other.maxX) - std::max(minX, other.minX));
    double yOverlap = std::max(0.0, std::min(maxY, other.maxY) - std::max(minY, other.minY));
    return xOverlap * yOverlap;
}

double Rect::CentreX() const {
    return (minX + maxX) / 2.0;
}

double Rect::CentreY() const {
    return (minY + maxY) / 2.0;
}

bool Rect::operator==(const Rect& other) const {
    return minX == other.minX && minY == other.minY &&
        maxX == other.maxX && maxY == other.maxY;
}

Rect MultipleMerged(Node* entries[], int numEntries) {
    if (numEntries == 0) return Rect();
    double minX = entries[0]->GetBound().minX;
    double minY = entries[0]->GetBound().minY;
    double maxX = entries[0]->GetBound().maxX;
    double maxY = entries[0]->GetBound().maxY;

    for (int i = 1; i < numEntries; ++i) {
        const Rect& r = entries[i]->GetBound();
        minX = std::min(minX, r.minX);
        minY = std::min(minY, r.minY);
        maxX = std::max(maxX, r.maxX);
        maxY = std::max(maxY, r.maxY);
    }
    return Rect(minX, minY, maxX, maxY);
}