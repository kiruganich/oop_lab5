#include <gtest/gtest.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include "criterion.hpp"
#include "smartphone_tree.hpp"

static_assert(std::is_final_v<Smartphone>);
static_assert(std::is_final_v<SmartphoneTree>);
static_assert(std::is_final_v<Selection>);
static_assert(std::is_final_v<MinimumRating>);
static_assert(std::is_final_v<AllSmartphones>);
static_assert(std::is_abstract_v<Criterion>);
static_assert(std::has_virtual_destructor_v<Criterion>);
static_assert(!std::is_copy_constructible_v<SmartphoneTree>);
static_assert(!std::is_copy_assignable_v<SmartphoneTree>);
static_assert(std::is_nothrow_move_constructible_v<SmartphoneTree>);
static_assert(std::is_nothrow_move_assignable_v<SmartphoneTree>);
static_assert(std::is_copy_constructible_v<Selection>);
static_assert(std::is_copy_assignable_v<Selection>);
static_assert(std::is_nothrow_move_constructible_v<Selection>);
static_assert(std::is_nothrow_move_assignable_v<Selection>);
static_assert(std::is_same_v<Selection::Reference, std::weak_ptr<const Smartphone>>);

namespace {

// Google Test наследует тесты от этой фикстуры; деструктор унаследован виртуальным.
class LabTest : public ::testing::Test {
protected:
    void SetUp() override { ASSERT_EQ(Smartphone::alive_count(), 0u); }
    void TearDown() override { EXPECT_EQ(Smartphone::alive_count(), 0u); }
};

void fill_tree(SmartphoneTree& tree) {
    tree.insert(Smartphone("Root", "Android", 40000, 4.7));
    tree.insert(Smartphone("Left", "Android", 20000, 4.2));
    tree.insert(Smartphone("Right", "iOS", 60000, 4.9));
    tree.insert(Smartphone("Low", "Android", 10000, 3.8));
    tree.insert(Smartphone("Boundary", "Android", 30000, 4.5));
    tree.insert(Smartphone("Successor", "Android", 50000, 4.6));
    tree.insert(Smartphone("High", "iOS", 70000, 4.0));
    tree.insert(Smartphone("Child", "Android", 55000, 4.8));
}

void expect_keys(const Selection& selection, const std::int64_t* keys, std::size_t count) {
    ASSERT_EQ(selection.size(), count);
    for (std::size_t i = 0; i < count; ++i) {
        const auto phone = selection.at(i).lock();
        ASSERT_TRUE(phone);
        EXPECT_EQ(phone->price(), keys[i]);
    }
}

void expect_sorted(const SmartphoneTree& tree) {
    ASSERT_TRUE(tree.is_valid());
    const auto ascending = tree.inorder();
    const auto descending = tree.reverse_inorder();
    ASSERT_EQ(ascending.size(), tree.size());
    ASSERT_EQ(descending.size(), tree.size());
    for (std::size_t i = 0; i < tree.size(); ++i) {
        const auto a = ascending.at(i).lock();
        const auto b = descending.at(tree.size() - i - 1).lock();
        ASSERT_TRUE(a);
        ASSERT_TRUE(b);
        EXPECT_EQ(a.get(), b.get());
        if (i > 0) {
            const auto previous = ascending.at(i - 1).lock();
            ASSERT_TRUE(previous);
            EXPECT_LT(previous->price(), a->price());
        }
    }
}

class CountingCriterion final : public Criterion {
public:
    mutable std::size_t calls = 0;
    bool matches(const Smartphone& phone) const override {
        ++calls;
        return phone.rating() >= 4.5;
    }
};

class ThrowingCriterion final : public Criterion {
public:
    mutable int calls = 0;
    bool matches(const Smartphone&) const override {
        if (++calls == 3) throw std::runtime_error("Criterion failed");
        return true;
    }
};

class TrackedCriterion final : public Criterion {
public:
    explicit TrackedCriterion(bool& destroyed) : destroyed_(destroyed) {}
    ~TrackedCriterion() override { destroyed_ = true; }
    bool matches(const Smartphone&) const override { return true; }
private:
    bool& destroyed_;
};

TEST_F(LabTest, KeyReferenceContainsOnlyPrice) {
    const Smartphone key(12345);
    EXPECT_EQ(key.price(), 12345);
    EXPECT_TRUE(key.model().empty());
    EXPECT_TRUE(key.os().empty());
    EXPECT_NEAR(key.rating(), 0.0, 1e-12);
}

TEST_F(LabTest, EqualityAndOrderingUseOnlyIntegerPrice) {
    const Smartphone a("A", "Android", 12345, 4.2);
    const Smartphone b("B", "iOS", 12345, 4.9);
    const Smartphone c("C", "Other", 12346, 1.0);
    EXPECT_TRUE(a == b);
    EXPECT_FALSE(a < b);
    EXPECT_FALSE(b < a);
    EXPECT_TRUE(a < c);
    EXPECT_FALSE(c < a);
    EXPECT_FALSE(a == c);
}

TEST_F(LabTest, PriceBoundsAndAdjacentKopecks) {
    SmartphoneTree tree;
    EXPECT_TRUE(tree.insert(Smartphone(0)));
    EXPECT_TRUE(tree.insert(Smartphone(1)));
    EXPECT_TRUE(tree.insert(Smartphone(std::numeric_limits<std::int64_t>::max())));
    EXPECT_THROW(Smartphone(-1), std::invalid_argument);
    EXPECT_EQ(tree.size(), 3u);
    expect_sorted(tree);
}

TEST_F(LabTest, InvalidRatingsDoNotIncreaseCounter) {
    const double invalid[] = {-0.1, 5.1, std::numeric_limits<double>::quiet_NaN(),
        std::numeric_limits<double>::infinity(), -std::numeric_limits<double>::infinity()};
    for (const double rating : invalid) {
        EXPECT_THROW(Smartphone("A", "OS", 100, rating), std::invalid_argument);
        EXPECT_EQ(Smartphone::alive_count(), 0u);
    }
    const Smartphone zero("A", "OS", 100, 0.0);
    const Smartphone five("B", "OS", 200, 5.0);
    EXPECT_EQ(Smartphone::alive_count(), 2u);
}

TEST_F(LabTest, CopyMoveAndAssignmentKeepAccurateCounter) {
    {
        Smartphone a("A", "OS", 123, 4.5);
        Smartphone b(a);
        Smartphone c(std::move(b));
        EXPECT_EQ(Smartphone::alive_count(), 3u);
        EXPECT_EQ(c.model(), "A");
        b = a;
        a = std::move(c);
        EXPECT_EQ(Smartphone::alive_count(), 3u);
        EXPECT_EQ(a.price(), 123);
        EXPECT_EQ(a.os(), "OS");
    }
    EXPECT_EQ(Smartphone::alive_count(), 0u);
}

TEST_F(LabTest, RecordOutputUsesDecimalMoneyAndSixSignificantDigits) {
    const Smartphone phone("Model", "OS", 105, 4.56789123);
    std::ostringstream stream;
    stream << std::scientific;
    stream.precision(2);
    const auto flags = stream.flags();
    stream << phone;
    EXPECT_EQ(stream.str(), "Model OS 1.05 4.56789");
    EXPECT_EQ(stream.precision(), 2);
    EXPECT_EQ(stream.flags(), flags);
}

TEST_F(LabTest, EmptyTreeOperations) {
    SmartphoneTree tree;
    EXPECT_TRUE(tree.empty());
    EXPECT_EQ(tree.size(), 0u);
    EXPECT_EQ(tree.height(), 0u);
    EXPECT_TRUE(tree.find(Smartphone(10)).expired());
    EXPECT_FALSE(tree.remove(Smartphone(10)));
    EXPECT_TRUE(tree.inorder().empty());
    EXPECT_TRUE(tree.reverse_inorder().empty());
    EXPECT_TRUE(tree.select(AllSmartphones()).empty());
    tree.clear();
}

TEST_F(LabTest, InsertRejectsDuplicatePriceWithDifferentOtherFields) {
    SmartphoneTree tree;
    EXPECT_TRUE(tree.insert(Smartphone("Original", "OS", 12345, 4.2)));
    EXPECT_FALSE(tree.insert(Smartphone("Duplicate", "Other", 12345, 4.9)));
    EXPECT_EQ(tree.size(), 1u);
    EXPECT_EQ(Smartphone::alive_count(), 1u);
    const auto phone = tree.find(Smartphone(12345)).lock();
    ASSERT_TRUE(phone);
    EXPECT_EQ(phone->model(), "Original");
}

TEST_F(LabTest, InsertCopiesPayloadRatherThanRetainingCaller) {
    SmartphoneTree tree;
    Smartphone phone("Original", "OS", 12345, 4.2);
    tree.insert(phone);
    phone = Smartphone("Changed", "Other", 99999, 1.0);
    const auto found = tree.find(Smartphone(12345)).lock();
    ASSERT_TRUE(found);
    EXPECT_EQ(found->model(), "Original");
    EXPECT_TRUE(tree.find(Smartphone(99999)).expired());
}

TEST_F(LabTest, SearchReturnsStoredRecordAndOnlyWeakOwnership) {
    SmartphoneTree tree;
    fill_tree(tree);
    const auto reference = tree.find(Smartphone(30000));
    EXPECT_EQ(reference.use_count(), 1);
    const auto found = reference.lock();
    ASSERT_TRUE(found);
    EXPECT_EQ(found->model(), "Boundary");
    EXPECT_EQ(found->os(), "Android");
    EXPECT_NEAR(found->rating(), 4.5, 1e-12);
    EXPECT_EQ(reference.use_count(), 2);
    EXPECT_TRUE(tree.find(Smartphone(123)).expired());
}

TEST_F(LabTest, HeightForLeafAndBalancedTree) {
    SmartphoneTree tree;
    tree.insert(Smartphone(200));
    EXPECT_EQ(tree.height(), 1u);
    tree.insert(Smartphone(100));
    tree.insert(Smartphone(300));
    EXPECT_EQ(tree.height(), 2u);
    tree.insert(Smartphone(400));
    tree.insert(Smartphone(500));
    EXPECT_EQ(tree.height(), 3u);
    EXPECT_TRUE(tree.is_valid());
}

TEST_F(LabTest, ForwardAndReverseTraversalsMatchExpectedPrices) {
    SmartphoneTree tree;
    fill_tree(tree);
    const std::int64_t ascending[] = {10000, 20000, 30000, 40000, 50000, 55000, 60000, 70000};
    const std::int64_t descending[] = {70000, 60000, 55000, 50000, 40000, 30000, 20000, 10000};
    expect_keys(tree.inorder(), ascending, 8);
    expect_keys(tree.reverse_inorder(), descending, 8);
}

TEST_F(LabTest, RemoveLeafExpiresViewsAndPreservesOrder) {
    SmartphoneTree tree;
    fill_tree(tree);
    const auto reference = tree.find(Smartphone(10000));
    const auto selection = tree.inorder();
    EXPECT_TRUE(tree.remove(Smartphone(10000)));
    EXPECT_TRUE(reference.expired());
    EXPECT_TRUE(selection.at(0).expired());
    EXPECT_EQ(selection.size(), 8u);
    EXPECT_EQ(tree.size(), 7u);
    EXPECT_EQ(Smartphone::alive_count(), 7u);
    EXPECT_TRUE(tree.find(Smartphone(10000)).expired());
    expect_sorted(tree);
}

TEST_F(LabTest, RemoveNodeWithRightChild) {
    SmartphoneTree tree;
    fill_tree(tree);
    const auto child = tree.find(Smartphone(55000));
    EXPECT_TRUE(tree.remove(Smartphone(50000)));
    EXPECT_FALSE(child.expired());
    EXPECT_EQ(tree.size(), 7u);
    EXPECT_EQ(Smartphone::alive_count(), 7u);
    expect_sorted(tree);
}

TEST_F(LabTest, RemoveNodeWithLeftChild) {
    SmartphoneTree tree;
    tree.insert(Smartphone(300));
    tree.insert(Smartphone(200));
    tree.insert(Smartphone(100));
    EXPECT_TRUE(tree.remove(Smartphone(200)));
    const std::int64_t expected[] = {100, 300};
    expect_keys(tree.inorder(), expected, 2);
    expect_sorted(tree);
}

TEST_F(LabTest, RemoveTwoChildrenPreservesSuccessorIdentityAndRightChild) {
    SmartphoneTree tree;
    fill_tree(tree);
    const auto removed = tree.find(Smartphone(40000));
    const auto successor = tree.find(Smartphone(50000));
    const auto before = successor.lock();
    EXPECT_TRUE(tree.remove(Smartphone(40000)));
    EXPECT_TRUE(removed.expired());
    EXPECT_FALSE(successor.expired());
    const auto after = tree.find(Smartphone(50000)).lock();
    ASSERT_TRUE(after);
    EXPECT_EQ(before.get(), after.get());
    EXPECT_FALSE(tree.find(Smartphone(55000)).expired());
    const std::int64_t expected[] = {10000, 20000, 30000, 50000, 55000, 60000, 70000};
    expect_keys(tree.inorder(), expected, 7);
    EXPECT_EQ(tree.size(), 7u);
    EXPECT_EQ(Smartphone::alive_count(), 7u);
    expect_sorted(tree);
}

TEST_F(LabTest, RemoveTwoChildrenWithImmediateRightSuccessor) {
    SmartphoneTree tree;
    tree.insert(Smartphone(200));
    tree.insert(Smartphone(100));
    tree.insert(Smartphone(300));
    tree.insert(Smartphone(400));
    const auto reference = tree.find(Smartphone(300));
    EXPECT_TRUE(tree.remove(Smartphone(200)));
    EXPECT_FALSE(reference.expired());
    const std::int64_t expected[] = {100, 300, 400};
    expect_keys(tree.inorder(), expected, 3);
    expect_sorted(tree);
}

TEST_F(LabTest, RemoveLastRootAndReuseTree) {
    SmartphoneTree tree;
    tree.insert(Smartphone(100));
    EXPECT_TRUE(tree.remove(Smartphone(100)));
    EXPECT_TRUE(tree.empty());
    EXPECT_EQ(tree.height(), 0u);
    EXPECT_EQ(Smartphone::alive_count(), 0u);
    EXPECT_TRUE(tree.insert(Smartphone(200)));
    EXPECT_EQ(tree.height(), 1u);
}

TEST_F(LabTest, RemoveRootWithSingleChild) {
    SmartphoneTree tree;
    tree.insert(Smartphone(100));
    tree.insert(Smartphone(200));
    EXPECT_TRUE(tree.remove(Smartphone(100)));
    EXPECT_EQ(tree.height(), 1u);
    EXPECT_FALSE(tree.find(Smartphone(200)).expired());
    expect_sorted(tree);
}

TEST_F(LabTest, RemoveMissingDoesNotChangeTree) {
    SmartphoneTree tree;
    fill_tree(tree);
    EXPECT_FALSE(tree.remove(Smartphone(12345)));
    EXPECT_EQ(tree.size(), 8u);
    EXPECT_EQ(Smartphone::alive_count(), 8u);
    expect_sorted(tree);
}

TEST_F(LabTest, MinimumRatingUsesNonKeyFieldAndIncludesBoundary) {
    SmartphoneTree tree;
    fill_tree(tree);
    const MinimumRating criterion(4.5);
    const std::int64_t expected[] = {30000, 40000, 50000, 55000, 60000};
    expect_keys(tree.select(criterion), expected, 5);
}

TEST_F(LabTest, ThresholdDoesNotUseEpsilon) {
    const MinimumRating criterion(4.5);
    const Smartphone below("Below", "OS", 100, std::nextafter(4.5, 0.0));
    const Smartphone exact("Exact", "OS", 200, 4.5);
    const Smartphone above("Above", "OS", 300, std::nextafter(4.5, 5.0));
    EXPECT_FALSE(criterion.matches(below));
    EXPECT_TRUE(criterion.matches(exact));
    EXPECT_TRUE(criterion.matches(above));
}

TEST_F(LabTest, CriteriaAreIndependentAndEmptySelectionIsValid) {
    SmartphoneTree tree;
    fill_tree(tree);
    EXPECT_EQ(tree.select(AllSmartphones()).size(), 8u);
    EXPECT_EQ(tree.select(MinimumRating(4.5)).size(), 5u);
    const auto empty = tree.select(MinimumRating(5.0));
    EXPECT_TRUE(empty.empty());
    EXPECT_EQ(empty.capacity(), 0u);
}

TEST_F(LabTest, InvalidCriterionRejectsNaNInfinityAndOutOfRange) {
    EXPECT_THROW(MinimumRating(-0.1), std::invalid_argument);
    EXPECT_THROW(MinimumRating(5.1), std::invalid_argument);
    EXPECT_THROW(MinimumRating(std::numeric_limits<double>::quiet_NaN()), std::invalid_argument);
    EXPECT_THROW(MinimumRating(std::numeric_limits<double>::infinity()), std::invalid_argument);
    EXPECT_THROW(MinimumRating(-std::numeric_limits<double>::infinity()), std::invalid_argument);
    EXPECT_NO_THROW(MinimumRating(0.0));
    EXPECT_NO_THROW(MinimumRating(5.0));
}

TEST_F(LabTest, SelectCallsCriterionExactlyOncePerRecordAndKeepsTreeUnchanged) {
    SmartphoneTree tree;
    fill_tree(tree);
    CountingCriterion criterion;
    const auto height = tree.height();
    const auto before = tree.inorder();
    const SmartphoneTree& const_tree = tree;
    EXPECT_EQ(const_tree.select(criterion).size(), 5u);
    EXPECT_EQ(criterion.calls, tree.size());
    EXPECT_EQ(tree.height(), height);
    const auto after = tree.inorder();
    ASSERT_EQ(before.size(), after.size());
    for (std::size_t i = 0; i < before.size(); ++i)
        EXPECT_EQ(before.at(i).lock().get(), after.at(i).lock().get());
    EXPECT_EQ(Smartphone::alive_count(), 8u);
}

TEST_F(LabTest, ExceptionFromCriterionDoesNotLeakOrChangeTree) {
    SmartphoneTree tree;
    fill_tree(tree);
    ThrowingCriterion criterion;
    EXPECT_THROW(tree.select(criterion), std::runtime_error);
    EXPECT_EQ(tree.size(), 8u);
    EXPECT_EQ(Smartphone::alive_count(), 8u);
    EXPECT_EQ(tree.find(Smartphone(10000)).use_count(), 1);
    expect_sorted(tree);
}

TEST_F(LabTest, CriterionDestructorIsVirtualInActualUse) {
    bool destroyed = false;
    {
        const std::unique_ptr<Criterion> criterion = std::make_unique<TrackedCriterion>(destroyed);
        EXPECT_FALSE(destroyed);
    }
    EXPECT_TRUE(destroyed);
}

TEST_F(LabTest, SelectionDoublesCapacityWithoutOwningRecords) {
    SmartphoneTree tree;
    tree.insert(Smartphone(100));
    const auto reference = tree.find(Smartphone(100));
    Selection selection;
    for (std::size_t i = 1; i <= 17; ++i) {
        const auto old_capacity = selection.capacity();
        selection.push_back(reference);
        if (i > old_capacity)
            EXPECT_EQ(selection.capacity(), old_capacity ? 2 * old_capacity : 1);
        else EXPECT_EQ(selection.capacity(), old_capacity);
    }
    EXPECT_EQ(selection.size(), 17u);
    EXPECT_EQ(selection.capacity(), 32u);
    EXPECT_EQ(reference.use_count(), 1);
    EXPECT_EQ(Smartphone::alive_count(), 1u);
}

TEST_F(LabTest, SelectionIndexIsChecked) {
    Selection empty;
    EXPECT_THROW(empty.at(0), std::out_of_range);
    SmartphoneTree tree;
    tree.insert(Smartphone(100));
    const auto selection = tree.inorder();
    EXPECT_FALSE(selection.at(0).expired());
    EXPECT_THROW(selection.at(1), std::out_of_range);
    EXPECT_THROW(selection.at(std::numeric_limits<std::size_t>::max()), std::out_of_range);
}

TEST_F(LabTest, SelectionCopyConstructorMakesIndependentArray) {
    SmartphoneTree tree;
    fill_tree(tree);
    auto original = tree.inorder();
    Selection copy(original);
    original.push_back(tree.find(Smartphone(40000)));
    EXPECT_EQ(original.size(), 9u);
    EXPECT_EQ(copy.size(), 8u);
    EXPECT_EQ(copy.capacity(), 8u);
    EXPECT_TRUE(tree.remove(Smartphone(10000)));
    EXPECT_TRUE(original.at(0).expired());
    EXPECT_TRUE(copy.at(0).expired());
    EXPECT_EQ(Smartphone::alive_count(), 7u);
}

TEST_F(LabTest, SelectionCopyAssignmentReplacesItsArray) {
    SmartphoneTree tree;
    fill_tree(tree);
    const auto source = tree.inorder();
    auto target = tree.select(MinimumRating(4.5));
    target = source;
    target.push_back({});
    EXPECT_EQ(target.size(), 9u);
    EXPECT_EQ(source.size(), 8u);
    EXPECT_TRUE(target.at(8).expired());
}

TEST_F(LabTest, SelectionMoveConstructorEmptiesSourceAndAllowsReuse) {
    SmartphoneTree tree;
    fill_tree(tree);
    auto source = tree.inorder();
    const auto first = source.at(0).lock();
    Selection target(std::move(source));
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(source.capacity(), 0u);
    EXPECT_EQ(target.size(), 8u);
    EXPECT_EQ(target.at(0).lock().get(), first.get());
    source.push_back(target.at(1));
    EXPECT_EQ(source.size(), 1u);
}

TEST_F(LabTest, SelectionMoveAssignmentAndSelfAssignmentAreSafe) {
    SmartphoneTree tree;
    fill_tree(tree);
    auto source = tree.inorder();
    Selection target;
    target.push_back({});
    target = std::move(source);
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(source.capacity(), 0u);
    EXPECT_EQ(target.size(), 8u);
    auto& alias = target;
    target = alias;
    target = std::move(alias);
    EXPECT_EQ(target.size(), 8u);
    EXPECT_FALSE(target.at(0).expired());
}

TEST_F(LabTest, EmptySelectionCopyAndMove) {
    Selection empty;
    Selection copy(empty);
    Selection moved(std::move(empty));
    EXPECT_TRUE(empty.empty());
    EXPECT_TRUE(copy.empty());
    EXPECT_TRUE(moved.empty());
    copy = moved;
    moved = std::move(copy);
    EXPECT_EQ(copy.capacity(), 0u);
    EXPECT_EQ(moved.capacity(), 0u);
}

TEST_F(LabTest, SelectionPrintingMarksExpiredReference) {
    SmartphoneTree tree;
    tree.insert(Smartphone("A", "OS", 105, 4.5));
    const auto selection = tree.inorder();
    std::ostringstream before;
    before << selection;
    EXPECT_EQ(before.str(), "1\nA OS 1.05 4.5\n");
    tree.clear();
    std::ostringstream after;
    after << selection;
    EXPECT_EQ(after.str(), "1\n[expired]\n");
    std::ostringstream empty;
    empty << Selection();
    EXPECT_EQ(empty.str(), "0\n");
}

TEST_F(LabTest, ViewsOutliveTreeButNotRecords) {
    Selection selection;
    Selection::Reference reference;
    {
        SmartphoneTree tree;
        fill_tree(tree);
        selection = tree.inorder();
        reference = tree.find(Smartphone(40000));
        EXPECT_EQ(Smartphone::alive_count(), 8u);
    }
    EXPECT_EQ(Smartphone::alive_count(), 0u);
    EXPECT_TRUE(reference.expired());
    EXPECT_EQ(selection.size(), 8u);
    for (std::size_t i = 0; i < selection.size(); ++i) EXPECT_TRUE(selection.at(i).expired());
}

TEST_F(LabTest, RetainedLockIntentionallyExtendsLifetime) {
    SmartphoneTree tree;
    tree.insert(Smartphone(100));
    const auto reference = tree.find(Smartphone(100));
    auto retained = reference.lock();
    EXPECT_TRUE(tree.remove(Smartphone(100)));
    EXPECT_FALSE(reference.expired());
    EXPECT_EQ(Smartphone::alive_count(), 1u);
    retained.reset();
    EXPECT_TRUE(reference.expired());
    EXPECT_EQ(Smartphone::alive_count(), 0u);
}

TEST_F(LabTest, TreeMoveConstructorTransfersRecordsAndResetsSize) {
    SmartphoneTree source;
    fill_tree(source);
    const auto selection = source.inorder();
    SmartphoneTree target(std::move(source));
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(source.height(), 0u);
    EXPECT_EQ(target.size(), 8u);
    EXPECT_FALSE(selection.at(0).expired());
    EXPECT_EQ(Smartphone::alive_count(), 8u);
    EXPECT_TRUE(source.insert(Smartphone(123)));
    EXPECT_EQ(source.size(), 1u);
    expect_sorted(target);
}

TEST_F(LabTest, TreeMoveAssignmentReleasesOldRecordsAndPreservesIncomingViews) {
    SmartphoneTree source, target;
    fill_tree(source);
    target.insert(Smartphone(123));
    const auto old_reference = target.find(Smartphone(123));
    const auto incoming_reference = source.find(Smartphone(40000));
    target = std::move(source);
    EXPECT_TRUE(old_reference.expired());
    EXPECT_FALSE(incoming_reference.expired());
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(source.height(), 0u);
    EXPECT_EQ(target.size(), 8u);
    EXPECT_EQ(Smartphone::alive_count(), 8u);
    auto& alias = target;
    target = std::move(alias);
    EXPECT_EQ(target.size(), 8u);
    expect_sorted(target);
}

TEST_F(LabTest, MoveFromEmptyTreeClearsDestination) {
    SmartphoneTree source, target;
    target.insert(Smartphone(100));
    const auto reference = target.find(Smartphone(100));
    target = std::move(source);
    EXPECT_TRUE(reference.expired());
    EXPECT_TRUE(target.empty());
    EXPECT_TRUE(source.empty());
    SmartphoneTree another(std::move(source));
    EXPECT_TRUE(another.empty());
}

TEST_F(LabTest, SortedInputCanBeClearedAndReused) {
    SmartphoneTree tree;
    for (std::int64_t price = 0; price < 4096; ++price) tree.insert(Smartphone(price));
    EXPECT_EQ(tree.size(), 4096u);
    EXPECT_LE(tree.height(), 17u);
    EXPECT_TRUE(tree.is_valid());
    const auto reference = tree.find(Smartphone(4095));
    tree.clear();
    EXPECT_TRUE(reference.expired());
    EXPECT_TRUE(tree.empty());
    EXPECT_EQ(Smartphone::alive_count(), 0u);
    tree.clear();
    EXPECT_TRUE(tree.insert(Smartphone(1)));
}

TEST_F(LabTest, MixedOperationsKeepBstInvariantAndMembership) {
    SmartphoneTree tree;
    bool present[96]{};
    std::size_t expected_size = 0;
    std::uint32_t state = 0x12345678u;
    for (int step = 0; step < 1000; ++step) {
        state = state * 1664525u + 1013904223u;
        const auto index = static_cast<std::size_t>((state >> 8) % 96);
        const Smartphone key(static_cast<std::int64_t>(index));
        if ((state & 1u) != 0) {
            const bool inserted = tree.insert(key);
            EXPECT_EQ(inserted, !present[index]);
            if (inserted) { present[index] = true; ++expected_size; }
        } else {
            const bool removed = tree.remove(key);
            EXPECT_EQ(removed, present[index]);
            if (removed) { present[index] = false; --expected_size; }
        }
        ASSERT_EQ(tree.size(), expected_size);
        EXPECT_EQ(Smartphone::alive_count(), expected_size + 1);
        expect_sorted(tree);
    }
    for (std::size_t i = 0; i < 96; ++i)
        EXPECT_EQ(!tree.find(Smartphone(static_cast<std::int64_t>(i))).expired(), present[i]);
}

TEST_F(LabTest, AllFourInsertionRotationsPreserveRecordsAndWeakReferences) {
    const std::int64_t orders[][3] = {{300, 200, 100}, {100, 200, 300},
                                      {300, 100, 200}, {100, 300, 200}};
    for (const auto& order : orders) {
        SmartphoneTree tree;
        Selection::Reference references[3];
        for (std::size_t i = 0; i < 3; ++i) {
            ASSERT_TRUE(tree.insert(Smartphone("Phone", "OS", order[i], 4.5)));
            references[i] = tree.find(Smartphone(order[i]));
            ASSERT_TRUE(tree.is_valid());
        }
        EXPECT_EQ(tree.height(), 2u);
        EXPECT_EQ(Smartphone::alive_count(), 3u);
        for (std::size_t i = 0; i < 3; ++i) {
            const auto before = references[i].lock();
            const auto after = tree.find(Smartphone(order[i])).lock();
            ASSERT_TRUE(before);
            EXPECT_EQ(before.get(), after.get());
        }
        expect_sorted(tree);
    }
}

TEST_F(LabTest, DeletionRebalancesWhenHeavyChildHasEqualHeightChildren) {
    const std::int64_t orders[][5] = {{400, 200, 500, 100, 300}, {200, 100, 400, 300, 500}};
    const std::int64_t removed[] = {500, 100};
    for (std::size_t i = 0; i < 2; ++i) {
        SmartphoneTree tree;
        for (const auto price : orders[i]) tree.insert(Smartphone(price));
        ASSERT_TRUE(tree.remove(Smartphone(removed[i])));
        EXPECT_EQ(tree.size(), 4u);
        EXPECT_EQ(tree.height(), 3u);
        expect_sorted(tree);
    }
}

TEST_F(LabTest, SortedAndReverseSortedInputsKeepLogarithmicHeight) {
    for (const bool reverse : {false, true}) {
        SmartphoneTree tree;
        constexpr std::int64_t count = 30000;
        for (std::int64_t i = 0; i < count; ++i)
            ASSERT_TRUE(tree.insert(Smartphone(reverse ? count - i : i)));
        EXPECT_EQ(tree.size(), static_cast<std::size_t>(count));
        EXPECT_LE(tree.height(), 30u);
        expect_sorted(tree);
        for (std::int64_t i = 0; i < count; ++i) {
            ASSERT_TRUE(tree.remove(Smartphone(reverse ? count - i : i)));
            if ((i % 1024) == 0) { ASSERT_TRUE(tree.is_valid()); }
        }
        EXPECT_TRUE(tree.empty());
        EXPECT_EQ(tree.height(), 0u);
        EXPECT_TRUE(tree.is_valid());
    }
}

} // namespace
