#pragma once
#include "smartphone.hpp"

class Criterion {
public:
    virtual ~Criterion() = default;
    virtual bool matches(const Smartphone& phone) const = 0;

protected:
    Criterion() = default;
    Criterion(const Criterion&) = default;
    Criterion(Criterion&&) = default;
    Criterion& operator=(const Criterion&) = default;
    Criterion& operator=(Criterion&&) = default;
};

class MinimumRating final : public Criterion {
public:
    explicit MinimumRating(double minimum);
    bool matches(const Smartphone& phone) const noexcept override;

private:
    double minimum_;
};

class AllSmartphones final : public Criterion {
public:
    bool matches(const Smartphone& phone) const noexcept override;
};
