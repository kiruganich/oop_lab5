#include "criterion.hpp"
#include <cmath>
#include <stdexcept>

MinimumRating::MinimumRating(double minimum) : minimum_(minimum) {
    if (!std::isfinite(minimum) || minimum < 0.0 || minimum > 5.0)
        throw std::invalid_argument("Minimum rating must be finite and in [0, 5]");
}

bool MinimumRating::matches(const Smartphone& phone) const noexcept {
    return phone.rating() >= minimum_;
}

bool AllSmartphones::matches(const Smartphone&) const noexcept { return true; }
