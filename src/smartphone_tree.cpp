#include "smartphone_tree.hpp"
#include "criterion.hpp"
#include <algorithm>
#include <utility>

class SmartphoneTree::Node final {
public:
    explicit Node(const Smartphone& phone) : value(std::make_shared<Smartphone>(phone)) {}
    std::shared_ptr<const Smartphone> value;
    std::unique_ptr<Node> left, right;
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

bool SmartphoneTree::insert(const Smartphone& phone) {
    auto* link = &root_;
    while (*link) {
        if (phone < *(*link)->value) link = &(*link)->left;
        else if (*(*link)->value < phone) link = &(*link)->right;
        else return false;
    }
    *link = std::make_unique<Node>(phone);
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

bool SmartphoneTree::remove(const Smartphone& key) noexcept {
    auto* link = &root_;
    while (*link) {
        if (key < *(*link)->value) link = &(*link)->left;
        else if (*(*link)->value < key) link = &(*link)->right;
        else break;
    }
    if (!*link) return false;

    auto node = std::move(*link);
    if (!node->left) *link = std::move(node->right);
    else if (!node->right) *link = std::move(node->left);
    else {
        auto* successor_link = &node->right;
        while ((*successor_link)->left) successor_link = &(*successor_link)->left;
        auto successor = std::move(*successor_link);
        *successor_link = std::move(successor->right);
        // Переносим владельца записи: её адрес и старые weak_ptr сохраняются.
        node->value = std::move(successor->value);
        *link = std::move(node);
    }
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
    if (!node) return 0;
    return 1 + std::max(node_height(node->left.get()), node_height(node->right.get()));
}

std::size_t SmartphoneTree::height() const noexcept { return node_height(root_.get()); }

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
