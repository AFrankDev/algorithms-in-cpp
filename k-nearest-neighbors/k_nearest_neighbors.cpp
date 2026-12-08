// k-nearest neighbors: euclidean metric, majority vote for classification,
// mean for regression. Neighbors sorted by (distance, index). O(N*d + N log N)

#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

struct LabeledPoint {
    std::vector<double> coords;
    int label;
};

struct RegressionPoint {
    std::vector<double> coords;
    double value;
};

double euclideanDistance(const std::vector<double>& a, const std::vector<double>& b) {
    if (a.size() != b.size()) {
        throw std::invalid_argument("euclideanDistance: dimension mismatch");
    }
    double sum = 0.0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        const double diff = a[i] - b[i];
        sum += diff * diff;
    }
    return std::sqrt(sum);
}

// indices of the k nearest points, sorted by (distance, dataset index)
template <typename Point>
std::vector<std::size_t> nearestNeighbors(const std::vector<Point>& dataset,
                                           const std::vector<double>& query,
                                           std::size_t k) {
    if (k == 0) {
        throw std::invalid_argument("k must be at least 1");
    }
    if (k > dataset.size()) {
        throw std::invalid_argument("k must not exceed the dataset size");
    }

    std::vector<std::pair<double, std::size_t>> scored;
    scored.reserve(dataset.size());
    for (std::size_t i = 0; i < dataset.size(); ++i) {
        scored.emplace_back(euclideanDistance(dataset[i].coords, query), i);
    }
    std::sort(scored.begin(), scored.end(),
              [](const auto& x, const auto& y) {
                  if (x.first != y.first) return x.first < y.first;
                  return x.second < y.second;
              });

    std::vector<std::size_t> result(k);
    for (std::size_t j = 0; j < k; ++j) result[j] = scored[j].second;
    return result;
}

// majority vote among the k nearest; ties go to the smaller label
int knnClassify(const std::vector<LabeledPoint>& dataset,
                const std::vector<double>& query, std::size_t k) {
    const std::vector<std::size_t> neighbors = nearestNeighbors(dataset, query, k);

    std::map<int, int> votes;  // ordered by label, so ties fall to the smaller
    for (std::size_t idx : neighbors) ++votes[dataset[idx].label];

    int bestLabel = votes.begin()->first;
    int bestCount = -1;
    for (const auto& entry : votes) {
        if (entry.second > bestCount) {
            bestCount = entry.second;
            bestLabel = entry.first;
        }
        // strict > keeps the earlier (smaller) label on ties
    }
    return bestLabel;
}

// mean of the k nearest values
double knnRegression(const std::vector<RegressionPoint>& dataset,
                     const std::vector<double>& query, std::size_t k) {
    const std::vector<std::size_t> neighbors = nearestNeighbors(dataset, query, k);
    double sum = 0.0;
    for (std::size_t idx : neighbors) sum += dataset[idx].value;
    return sum / static_cast<double>(k);
}

void runTests() {
    // metric basics
    assert(euclideanDistance({0.0, 0.0}, {0.0, 0.0}) == 0.0);
    assert(euclideanDistance({0.0, 0.0}, {3.0, 4.0}) == 5.0);
    {
        bool threw = false;
        try {
            euclideanDistance({1.0}, {1.0, 2.0});
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        assert(threw);
    }

    // two clusters of 3 points, class 0 near origin, class 1 near (10,10)
    const std::vector<LabeledPoint> clf = {
        {{0.0, 0.0}, 0}, {{1.0, 0.0}, 0}, {{0.0, 1.0}, 0},
        {{10.0, 10.0}, 1}, {{11.0, 10.0}, 1}, {{10.0, 11.0}, 1},
    };

    // clear majority for k = 3
    assert(knnClassify(clf, {0.5, 0.5}, 3) == 0);
    assert(knnClassify(clf, {10.5, 10.5}, 3) == 1);

    // k = 1 only looks at the closest point
    assert(knnClassify(clf, {0.9, 0.1}, 1) == 0);   // nearest is (1,0)
    assert(knnClassify(clf, {10.1, 9.9}, 1) == 1);  // nearest is (11,10)

    // exact hit, distance 0
    assert(knnClassify(clf, {0.0, 0.0}, 1) == 0);
    assert(knnClassify(clf, {11.0, 10.0}, 1) == 1);
    assert(euclideanDistance(clf[0].coords, {0.0, 0.0}) == 0.0);

    // k = 4 straddles the boundary: distances from (5,5) are
    // (1,0)=6.40, (0,1)=6.40, (0,0)=7.07, (10,10)=7.07, rest larger,
    // so neighbors are 0,0,0,1, class 0.
    assert(knnClassify(clf, {5.0, 5.0}, 4) == 0);
    // k = 6: 3 votes vs 3, tie goes to the smaller label
    assert(knnClassify(clf, {5.0, 5.0}, 6) == 0);

    // tie: query equidistant from one point of each class
    const std::vector<LabeledPoint> tieSet = {
        {{0.0, 0.0}, 7},
        {{2.0, 0.0}, 3},
    };
    // k = 2 uses both: 1 vote each, label 3 wins
    assert(knnClassify(tieSet, {1.0, 0.0}, 2) == 3);
    // same setup, labels 9 and 4: tie again, smaller label wins
    const std::vector<LabeledPoint> symmetric = {
        {{-1.0, 0.0}, 9},
        {{1.0, 0.0}, 4},
    };
    assert(knnClassify(symmetric, {0.0, 0.0}, 2) == 4);  // 9 vs 4 gives 4

    // guard: k bigger than the dataset
    {
        bool threw = false;
        try {
            knnClassify(clf, {0.0, 0.0}, clf.size() + 1);
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        assert(threw);
    }
    // guard: k = 0
    {
        bool threw = false;
        try {
            knnClassify(clf, {0.0, 0.0}, 0);
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        assert(threw);
    }

    // regression
    const std::vector<RegressionPoint> reg = {
        {{0.0}, 2.0},
        {{1.0}, 4.0},
        {{10.0}, 20.0},
        {{11.0}, 24.0},
    };

    // two nearest to 0.5 are 2 and 4, mean 3
    assert(std::abs(knnRegression(reg, {0.5}, 2) - 3.0) < 1e-12);
    // k = 1 gives the single nearest value
    assert(std::abs(knnRegression(reg, {0.1}, 1) - 2.0) < 1e-12);
    // all four: (2 + 4 + 20 + 24) / 4 = 12.5
    assert(std::abs(knnRegression(reg, {0.0}, 4) - 12.5) < 1e-12);
    // exact hit
    assert(std::abs(knnRegression(reg, {10.0}, 1) - 20.0) < 1e-12);
    // two nearest to 10.5 are 20 and 24, mean 22
    assert(std::abs(knnRegression(reg, {10.5}, 2) - 22.0) < 1e-12);
    // k guard applies here too
    {
        bool threw = false;
        try {
            knnRegression(reg, {0.0}, 5);
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        assert(threw);
    }
}

void runDemo() {
    const std::vector<LabeledPoint> clf = {
        {{0.0, 0.0}, 0}, {{1.0, 0.0}, 0}, {{0.0, 1.0}, 0},
        {{10.0, 10.0}, 1}, {{11.0, 10.0}, 1}, {{10.0, 11.0}, 1},
    };
    const std::vector<RegressionPoint> reg = {
        {{0.0}, 2.0}, {{1.0}, 4.0}, {{10.0}, 20.0}, {{11.0}, 24.0},
    };

    std::cout << "=== k-Nearest Neighbors Demo ===\n";
    std::cout << "Classification dataset: 3 points of class 0 near the origin,\n"
              << "3 points of class 1 near (10,10).\n";
    std::cout << "query (0.5, 0.5), k=3 -> class " << knnClassify(clf, {0.5, 0.5}, 3)
              << "\n";
    std::cout << "query (10.5, 10.5), k=3 -> class "
              << knnClassify(clf, {10.5, 10.5}, 3) << "\n";
    std::cout << "query (5, 5), k=6 (3 vs 3 tie) -> class "
              << knnClassify(clf, {5.0, 5.0}, 6) << " (smaller label wins)\n";
    std::cout << "query (5, 5), k=1 -> class " << knnClassify(clf, {5.0, 5.0}, 1)
              << "\n";

    std::cout << "\nRegression data: x -> y as [(0,2), (1,4), (10,20), (11,24)]\n";
    std::cout << "query x=0.5, k=2 -> " << knnRegression(reg, {0.5}, 2) << "\n";
    std::cout << "query x=0.5, k=4 -> " << knnRegression(reg, {0.5}, 4) << "\n";
    std::cout << "d( (0,0), (3,4) ) = " << euclideanDistance({0.0, 0.0}, {3.0, 4.0})
              << "\n";
}

int main() {
    runTests();
    runDemo();
    std::cout << "k_nearest_neighbors: all tests passed\n";
    return 0;
}
