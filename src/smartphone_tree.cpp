#include "smartphone_tree.hpp"
#include "criterion.hpp"
#include <algorithm>
#include <utility>

class SmartphoneTree::Node final {
public:
    explicit Node(const Smartphone& phone) : value(std::make_shared<Smartphone>(phone)) {}
    std::shared_ptr<const Smartphone> value;
    std::unique_ptr<Node> left, right;
    std::size_t height = 1;
};

SmartphoneTree::SmartphoneTree() = default;
SmartphoneTree::~SmartphoneTree() { clear(); }

SmartphoneTree::SmartphoneTree(SmartphoneTree&& other) noexcept
    : root_(std::move(other.root_)), size_(std::exchange(other.size_, 0)) {}

SmartphoneTree& SmartphoneTree::operator=(SmartphoneTree&& other) noexcept {
    if (this != &other) {
        clear();
        root_ = std::move(other.root_);
        size_ = std::exchange(other.size_, 0);
    }
    return *this;
}

void SmartphoneTree::update_height(Node& node) noexcept {
    node.height = 1 + std::max(node_height(node.left.get()), node_height(node.right.get()));
}

void SmartphoneTree::rotate_left(std::unique_ptr<Node>& node) noexcept {
    auto pivot = std::move(node->right);
    node->right = std::move(pivot->left);
    update_height(*node);
    pivot->left = std::move(node);
    update_height(*pivot);
    node = std::move(pivot);
}

void SmartphoneTree::rotate_right(std::unique_ptr<Node>& node) noexcept {
    auto pivot = std::move(node->left);
    node->left = std::move(pivot->right);
    update_height(*node);
    pivot->right = std::move(node);
    update_height(*pivot);
    node = std::move(pivot);
}

void SmartphoneTree::rebalance(std::unique_ptr<Node>& node) noexcept {
    if (!node) return;
    update_height(*node);
    const auto left = node_height(node->left.get());
    const auto right = node_height(node->right.get());
    if (left > right + 1) {
        if (node_height(node->left->right.get()) > node_height(node->left->left.get()))
            rotate_left(node->left);
        rotate_right(node);
    } else if (right > left + 1) {
        if (node_height(node->right->left.get()) > node_height(node->right->right.get()))
            rotate_right(node->right);
        rotate_left(node);
    }
}

bool SmartphoneTree::insert_node(std::unique_ptr<Node>& node, const Smartphone& phone) {
    if (!node) {
        node = std::make_unique<Node>(phone);
        return true;
    }
    bool inserted;
    if (phone < *node->value) inserted = insert_node(node->left, phone);
    else if (*node->value < phone) inserted = insert_node(node->right, phone);
    else return false;
    if (inserted) rebalance(node);
    return inserted;
}

bool SmartphoneTree::insert(const Smartphone& phone) {
    if (!insert_node(root_, phone)) return false;
    ++size_;
    return true;
}

Selection::Reference SmartphoneTree::find(const Smartphone& key) const noexcept {
    const Node* node = root_.get();
    while (node) {
        if (key < *node->value) node = node->left.get();
        else if (*node->value < key) node = node->right.get();
        else return node->value;
    }
    return {};
}

std::shared_ptr<const Smartphone> SmartphoneTree::extract_min(std::unique_ptr<Node>& node) noexcept {
    if (!node->left) {
        auto minimum = std::move(node);
        node = std::move(minimum->right);
        return std::move(minimum->value);
    }
    auto value = extract_min(node->left);
    rebalance(node);
    return value;
}

bool SmartphoneTree::remove_node(std::unique_ptr<Node>& node, const Smartphone& key) noexcept {
    if (!node) return false;
    bool removed;
    if (key < *node->value) removed = remove_node(node->left, key);
    else if (*node->value < key) removed = remove_node(node->right, key);
    else {
        if (!node->left || !node->right) {
            auto old = std::move(node);
            node = old->left ? std::move(old->left) : std::move(old->right);
        } else {
            // Переносим владельца записи, сохраняя адрес и старые weak_ptr преемника.
            node->value = extract_min(node->right);
        }
        removed = true;
    }
    if (removed) rebalance(node);
    return removed;
}

bool SmartphoneTree::remove(const Smartphone& key) noexcept {
    if (!remove_node(root_, key)) return false;
    --size_;
    return true;
}

void SmartphoneTree::clear() noexcept {
    // Убираем узлы без рекурсивной цепочки деструкторов на вырожденном дереве.
    while (root_) {
        if (root_->left) {
            auto left = std::move(root_->left);
            root_->left = std::move(left->right);
            left->right = std::move(root_);
            root_ = std::move(left);
        } else {
            auto right = std::move(root_->right);
            root_ = std::move(right);
        }
    }
    size_ = 0;
}

std::size_t SmartphoneTree::size() const noexcept { return size_; }
bool SmartphoneTree::empty() const noexcept { return size_ == 0; }

std::size_t SmartphoneTree::node_height(const Node* node) noexcept {
    return node ? node->height : 0;
}

std::size_t SmartphoneTree::height() const noexcept { return node_height(root_.get()); }

bool SmartphoneTree::validate(const Node* node, const Smartphone* lower, const Smartphone* upper,
                              std::size_t& count, std::size_t& measured_height) noexcept {
    if (!node) { measured_height = 0; return true; }
    if (!node->value || (lower && !(*lower < *node->value)) ||
        (upper && !(*node->value < *upper))) return false;
    std::size_t left = 0, right = 0;
    if (!validate(node->left.get(), lower, node->value.get(), count, left) ||
        !validate(node->right.get(), node->value.get(), upper, count, right)) return false;
    measured_height = 1 + std::max(left, right);
    ++count;
    return node->height == measured_height && left <= right + 1 && right <= left + 1;
}

bool SmartphoneTree::is_valid() const noexcept {
    std::size_t count = 0, measured_height = 0;
    return validate(root_.get(), nullptr, nullptr, count, measured_height) && count == size_;
}

void SmartphoneTree::traverse(const Node* node, const Criterion* criterion,
                              Selection& result, bool reverse) {
    if (!node) return;
    traverse(reverse ? node->right.get() : node->left.get(), criterion, result, reverse);
    if (!criterion || criterion->matches(*node->value)) result.push_back(node->value);
    traverse(reverse ? node->left.get() : node->right.get(), criterion, result, reverse);
}

Selection SmartphoneTree::select(const Criterion& criterion) const {
    Selection result;
    traverse(root_.get(), &criterion, result, false);
    return result;
}

Selection SmartphoneTree::inorder() const {
    Selection result;
    traverse(root_.get(), nullptr, result, false);
    return result;
}

Selection SmartphoneTree::reverse_inorder() const {
    Selection result;
    traverse(root_.get(), nullptr, result, true);
    return result;
}
