// simple linear regression, least squares fit of y = slope*x + intercept, plus R^2
// slope = Sxy/Sxx, intercept = mean(y) - slope*mean(x). O(n) to fit

#include <cassert>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>

// R^2 from true and predicted values
double rSquared(const std::vector<double>& yTrue, const std::vector<double>& yPred) {
    if (yTrue.size() != yPred.size() || yTrue.empty()) {
        throw std::invalid_argument("rSquared: sizes must match and be non-empty");
    }
    const double n = static_cast<double>(yTrue.size());
    double mean = 0.0;
    for (double v : yTrue) mean += v;
    mean /= n;

    double ssRes = 0.0;
    double ssTot = 0.0;
    for (std::size_t i = 0; i < yTrue.size(); ++i) {
        const double resid = yTrue[i] - yPred[i];
        ssRes += resid * resid;
        const double dev = yTrue[i] - mean;
        ssTot += dev * dev;
    }

    if (ssTot == 0.0) {
        // constant targets: perfect only if we reproduce them exactly
        return (ssRes == 0.0) ? 1.0 : 0.0;
    }
    return 1.0 - ssRes / ssTot;
}

class LinearRegression {
public:
    // throws on length mismatch, < 2 points, or all x equal
    void fit(const std::vector<double>& x, const std::vector<double>& y) {
        if (x.size() != y.size()) {
            throw std::invalid_argument("fit: x and y must have the same length");
        }
        if (x.size() < 2) {
            throw std::invalid_argument("fit: need at least two data points");
        }

        const double n = static_cast<double>(x.size());
        double meanX = 0.0, meanY = 0.0;
        for (std::size_t i = 0; i < x.size(); ++i) {
            meanX += x[i];
            meanY += y[i];
        }
        meanX /= n;
        meanY /= n;

        double sxx = 0.0, sxy = 0.0;
        for (std::size_t i = 0; i < x.size(); ++i) {
            const double dx = x[i] - meanX;
            sxx += dx * dx;
            sxy += dx * (y[i] - meanY);
        }
        if (sxx == 0.0) {
            throw std::invalid_argument("fit: all x values are identical");
        }

        slope_ = sxy / sxx;
        intercept_ = meanY - slope_ * meanX;
        fitted_ = true;
        // keep training data for R^2
        trainX_ = x;
        trainY_ = y;
    }

    bool isFitted() const { return fitted_; }

    double slope() const {
        requireFitted();
        return slope_;
    }

    double intercept() const {
        requireFitted();
        return intercept_;
    }

    double predict(double x) const {
        requireFitted();
        return slope_ * x + intercept_;
    }

    // R^2 on the training data
    double rSquared() const {
        requireFitted();
        std::vector<double> predicted;
        predicted.reserve(trainX_.size());
        for (double xv : trainX_) predicted.push_back(slope_ * xv + intercept_);
        return ::rSquared(trainY_, predicted);
    }

private:
    void requireFitted() const {
        if (!fitted_) {
            throw std::logic_error("LinearRegression: model has not been fitted");
        }
    }

    double slope_ = 0.0;
    double intercept_ = 0.0;
    bool fitted_ = false;
    std::vector<double> trainX_;
    std::vector<double> trainY_;
};

void runTests() {
    // perfect line: y = 2x + 1
    {
        LinearRegression model;
        const std::vector<double> x = {0.0, 1.0, 2.0, 3.0, 4.0};
        const std::vector<double> y = {1.0, 3.0, 5.0, 7.0, 9.0};
        model.fit(x, y);
        assert(std::abs(model.slope() - 2.0) < 1e-9);
        assert(std::abs(model.intercept() - 1.0) < 1e-9);
        assert(std::abs(model.predict(10.0) - 21.0) < 1e-9);
        // perfect fit gives R^2 = 1
        assert(std::abs(model.rSquared() - 1.0) < 1e-12);
        assert(std::abs(rSquared(y, y) - 1.0) < 1e-12);
    }

    // constant y: slope 0, intercept 5
    {
        LinearRegression model;
        const std::vector<double> x = {1.0, 2.0, 3.0, 4.0};
        const std::vector<double> y = {5.0, 5.0, 5.0, 5.0};
        model.fit(x, y);
        assert(std::abs(model.slope()) < 1e-12);
        assert(std::abs(model.intercept() - 5.0) < 1e-12);
        assert(std::abs(model.predict(100.0) - 5.0) < 1e-12);
        // reproduced exactly, so R^2 = 1 by convention
        assert(std::abs(model.rSquared() - 1.0) < 1e-12);
    }

    // hand-computed: x = {1,2,3}, y = {1,2,2} gives slope 1/2,
    // intercept 2/3, R^2 0.75
    {
        LinearRegression model;
        const std::vector<double> x = {1.0, 2.0, 3.0};
        const std::vector<double> y = {1.0, 2.0, 2.0};
        model.fit(x, y);
        assert(std::abs(model.slope() - 0.5) < 1e-12);
        assert(std::abs(model.intercept() - 2.0 / 3.0) < 1e-12);
        assert(std::abs(model.predict(4.0) - 8.0 / 3.0) < 1e-12);
        assert(std::abs(model.rSquared() - 0.75) < 1e-12);
    }

    // mean baseline: predicting the mean of a varying y gives R^2 ~ 0
    {
        const std::vector<double> y = {1.0, 2.0, 3.0, 4.0, 5.0};
        const std::vector<double> baseline = {3.0, 3.0, 3.0, 3.0, 3.0};  // mean(y)
        assert(std::abs(rSquared(y, baseline)) < 1e-12);
        // worse than the baseline goes negative
        const std::vector<double> worse = {5.0, 5.0, 5.0, 5.0, 5.0};
        assert(rSquared(y, worse) < 0.0);
    }

    // degenerate inputs throw
    {
        LinearRegression model;
        bool threw = false;
        try {
            model.fit({2.0}, {7.0});
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        assert(threw);
    }
    {
        LinearRegression model;
        bool threw = false;
        try {
            model.fit({1.0, 2.0}, {1.0});  // length mismatch
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        assert(threw);
    }
    {
        LinearRegression model;
        bool threw = false;
        try {
            model.fit({2.0, 2.0, 2.0}, {1.0, 2.0, 3.0});  // all x identical
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        assert(threw);
    }
    {
        // unfitted model throws too
        LinearRegression model;
        bool threw = false;
        try {
            (void)model.predict(0.0);
        } catch (const std::logic_error&) {
            threw = true;
        }
        assert(threw);
    }
}

void runDemo() {
    LinearRegression model;
    const std::vector<double> x = {1.0, 2.0, 3.0, 4.0, 5.0};
    const std::vector<double> y = {2.1, 3.9, 6.2, 7.8, 10.1};  // ~ y = 2x
    model.fit(x, y);

    std::cout << "=== Simple Linear Regression Demo ===\n";
    std::cout << "data: x = [1 2 3 4 5], y = [2.1 3.9 6.2 7.8 10.1]\n";
    std::cout << "slope     = " << model.slope() << "\n";
    std::cout << "intercept = " << model.intercept() << "\n";
    std::cout << "R^2       = " << model.rSquared() << "\n";
    std::cout << "predict(6) = " << model.predict(6.0) << "\n";
    std::cout << "mean-baseline R^2 on same y = "
              << rSquared(y, {6.02, 6.02, 6.02, 6.02, 6.02}) << "\n";
}

int main() {
    runTests();
    runDemo();
    std::cout << "All linear regression tests passed.\n";
    return 0;
}
