// Purpose: Implements department ownership, matching, searches, traversals, and statistics.
// Author: Aqani (Final statistics edge cases and comments integrated by Rami Badr)
#include "DepartmentTree.h"
#include "TextUtils.h"
#include <queue>
#include <utility>

// A root-only tree is nonempty even when it has no children.
bool DepartmentTree::isEmpty() const {
    return root_ == nullptr;
}

// Uses the accepted-node count maintained by additions.
std::size_t DepartmentTree::size() const {
    return count_;
}

// Keeps the root's first spelling and rejects another root.
AddDepartmentResult DepartmentTree::addRoot(const std::string& name) {
    const std::string cleanName = TextUtils::trim(name);
    if (cleanName.empty()) return AddDepartmentResult::BlankName;
    if (root_) return AddDepartmentResult::RootAlreadyExists;

    root_ = std::make_unique<DepartmentNode>();
    root_->name = cleanName;
    ++count_;
    return AddDepartmentResult::Added;
}

// Validates names before linking a child into its parent's insertion-ordered list.
AddDepartmentResult DepartmentTree::addChild(const std::string& name, const std::string& parentName) {
    const std::string cleanName = TextUtils::trim(name);
    const std::string cleanParent = TextUtils::trim(parentName);
    if (cleanName.empty()) return AddDepartmentResult::BlankName;
    if (cleanParent.empty()) return AddDepartmentResult::BlankParent;

    const std::string nameKey = TextUtils::normalizeKey(cleanName);
    const std::string parentKey = TextUtils::normalizeKey(cleanParent);
    if (nameKey == parentKey) return AddDepartmentResult::SelfParent;
    if (findFrom(root_.get(), nameKey) != nullptr) return AddDepartmentResult::Duplicate;

    DepartmentNode* parent = findFrom(root_.get(), parentKey);
    if (parent == nullptr) return AddDepartmentResult::ParentNotFound;

    auto child = std::make_unique<DepartmentNode>();
    child->name = cleanName;
    child->parent = parent;
    parent->children.push_back(std::move(child));
    ++count_;
    return AddDepartmentResult::Added;
}

// Shares the project's trimmed, case-insensitive comparison rules.
const DepartmentNode* DepartmentTree::find(const std::string& name) const {
    return findFrom(root_.get(), TextUtils::normalizeKey(name));
}

// Follows parent links to compute depth without changing node data.
bool DepartmentTree::search(const std::string& name, DepartmentInfo& info) const {
    const DepartmentNode* node = find(name);
    if (node == nullptr) return false;

    info.name = node->name;
    info.parentName = node->parent ? node->parent->name : "None";
    info.childCount = node->children.size();
    info.depth = 0;
    for (const DepartmentNode* step = node->parent; step != nullptr; step = step->parent) {
        ++info.depth;
    }
    return true;
}

// Handles an empty tree before the indented recursive traversal.
void DepartmentTree::printHierarchy(std::ostream& out) const {
    if (!root_) {
        out << "The department tree is empty.\n";
        return;
    }
    printFrom(root_.get(), 0, out);
}

// Supplies the distinct unindented traversal required by the preorder menu option.
void DepartmentTree::printPreorder(std::ostream& out) const {
    if (!root_) {
        out << "The department tree is empty.\n";
        return;
    }
    preorderFrom(root_.get(), out);
}

// Handles an empty tree before the recursive children-first traversal.
void DepartmentTree::printPostorder(std::ostream& out) const {
    if (!root_) {
        out << "The department tree is empty.\n";
        return;
    }
    out << "Postorder traversal:\n";
    postorderFrom(root_.get(), out);
}

// Uses a queue; each pass of the outer loop drains exactly one depth level.
void DepartmentTree::printLevelOrder(std::ostream& out) const {
    if (!root_) {
        out << "The department tree is empty.\n";
        return;
    }
    out << "Level-order traversal:\n";
    std::queue<const DepartmentNode*> waiting;
    waiting.push(root_.get());
    std::size_t level = 0;
    while (!waiting.empty()) {
        const std::size_t levelSize = waiting.size();
        out << "Level " << level << ": ";
        for (std::size_t i = 0; i < levelSize; ++i) {
            const DepartmentNode* node = waiting.front();
            waiting.pop();
            if (i > 0) out << ", ";
            out << node->name;
            for (const auto& child : node->children) waiting.push(child.get());
        }
        out << '\n';
        ++level;
    }
}

// Returns all-zero statistics for an empty tree.
DepartmentStats DepartmentTree::statistics() const {
    DepartmentStats stats;
    if (root_) statsFrom(root_.get(), 0, stats);
    return stats;
}

// An empty tree reports zero totals and N/A height; a root-only tree has one leaf, height 0.
void DepartmentTree::printStatistics(std::ostream& out) const {
    if (!root_) {
        out << "No departments are loaded.\n"
            << "Total departments: 0\n"
            << "Leaf departments: 0\n"
            << "Tree height: N/A\n"
            << "Maximum number of children: 0\n";
        return;
    }
    const DepartmentStats stats = statistics();
    out << "Total departments: " << stats.departments << '\n'
        << "Leaf departments: " << stats.leaves << '\n'
        << "Tree height: " << stats.height << '\n'
        << "Maximum number of children: " << stats.maxChildren << '\n';
}

// Maps addition outcomes to messages shared by the loader and menu.
std::string DepartmentTree::describe(AddDepartmentResult result) {
    switch (result) {
        case AddDepartmentResult::Added: return "department added";
        case AddDepartmentResult::BlankName: return "department name is blank";
        case AddDepartmentResult::BlankParent: return "parent name is blank";
        case AddDepartmentResult::Duplicate: return "duplicate department name";
        case AddDepartmentResult::ParentNotFound: return "parent department not found";
        case AddDepartmentResult::RootAlreadyExists: return "a root department already exists";
        case AddDepartmentResult::SelfParent: return "a department cannot be its own parent";
    }
    return "unknown result";
}

// Searches a general tree rather than assuming at most two children.
DepartmentNode* DepartmentTree::findFrom(DepartmentNode* node, const std::string& key) {
    if (node == nullptr) return nullptr;
    if (TextUtils::normalizeKey(node->name) == key) return node;
    for (const auto& child : node->children) {
        DepartmentNode* match = findFrom(child.get(), key);
        if (match != nullptr) return match;
    }
    return nullptr;
}

// Indents by edge depth while preserving sibling insertion order.
void DepartmentTree::printFrom(const DepartmentNode* node, std::size_t depth, std::ostream& out) {
    out << std::string(depth * 4, ' ') << node->name << '\n';
    for (const auto& child : node->children) {
        printFrom(child.get(), depth + 1, out);
    }
}

// Emits the parent first and then each complete child subtree.
void DepartmentTree::preorderFrom(const DepartmentNode* node, std::ostream& out) {
    out << node->name << '\n';
    for (const auto& child : node->children) preorderFrom(child.get(), out);
}

// Emits each complete child subtree, in insertion order, and then the parent.
void DepartmentTree::postorderFrom(const DepartmentNode* node, std::ostream& out) {
    for (const auto& child : node->children) postorderFrom(child.get(), out);
    out << node->name << '\n';
}

// Visits every node once; a node with no children counts as a leaf.
void DepartmentTree::statsFrom(const DepartmentNode* node, std::size_t depth, DepartmentStats& stats) {
    ++stats.departments;
    if (node->children.empty()) ++stats.leaves;
    if (depth > stats.height) stats.height = depth;
    if (node->children.size() > stats.maxChildren) stats.maxChildren = node->children.size();
    for (const auto& child : node->children) statsFrom(child.get(), depth + 1, stats);
}
