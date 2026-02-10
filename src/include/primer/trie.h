//===----------------------------------------------------------------------===//
//
//                         BusTub
//
// trie.h
//
// Identification: src/include/primer/trie.h
//
// Copyright (c) 2015-2025, Carnegie Mellon University Database Group
//
//===----------------------------------------------------------------------===//

#pragma once

#include <algorithm>
#include <cstddef>
#include <future>  // NOLINT
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace bustub {

/// A special type that will block the move constructor and move assignment operator. Used in TrieStore tests.
class MoveBlocked {
 public:
  explicit MoveBlocked(std::future<int> wait) : wait_(std::move(wait)) {}

  MoveBlocked(const MoveBlocked &) = delete;
  MoveBlocked(MoveBlocked &&that) noexcept {
    if (!that.waited_) {
      that.wait_.get();
    }
    that.waited_ = waited_ = true;
  }

  auto operator=(const MoveBlocked &) -> MoveBlocked & = delete;
  auto operator=(MoveBlocked &&that) noexcept -> MoveBlocked & {
    if (!that.waited_) {
      that.wait_.get();
    }
    that.waited_ = waited_ = true;
    return *this;
  }

  bool waited_{false};
  std::future<int> wait_;
};

// A TrieNode is a node in a Trie.
class TrieNode {
 public:
  // Create a TrieNode with no children.
  TrieNode() = default;

  // Create a TrieNode with some children.
  explicit TrieNode(std::map<char, std::shared_ptr<const TrieNode>> children) : children_(std::move(children)) {

  }

  virtual ~TrieNode() = default;

  // Clone returns a copy of this TrieNode. If the TrieNode has a value, the value is copied. The return
  // type of this function is a unique_ptr to a TrieNode.
  //
  // You cannot use the copy constructor to clone the node because it doesn't know whether a `TrieNode`
  // contains a value or not.
  //
  // Note: if you want to convert `unique_ptr` into `shared_ptr`, you can use `std::shared_ptr<T>(std::move(ptr))`.
  virtual auto Clone() const -> std::unique_ptr<TrieNode> { return std::make_unique<TrieNode>(children_); }

  // A map of children, where the key is the next character in the key, and the value is the next TrieNode.
  // You MUST store the children information in this structure. You are NOT allowed to remove the `const` from
  // the structure.
  std::map<char, std::shared_ptr<const TrieNode>> children_;

  // Indicates if the node is the terminal node.
  bool is_value_node_{false};

  // You can add additional fields and methods here except storing children. But in general, you don't need to add extra
  // fields to complete this project.
};

// A TrieNodeWithValue is a TrieNode that also has a value of type T associated with it.
template <class T>
class TrieNodeWithValue : public TrieNode {
 public:
  // Create a trie node with no children and a value.
  explicit TrieNodeWithValue(std::shared_ptr<T> value) : value_(std::move(value)) { this->is_value_node_ = true; }

  // Create a trie node with children and a value.
  TrieNodeWithValue(std::map<char, std::shared_ptr<const TrieNode>> children, std::shared_ptr<T> value)
      : TrieNode(std::move(children)), value_(std::move(value)) {
    this->is_value_node_ = true;
  }

  // Override the Clone method to also clone the value.
  //
  // Note: if you want to convert `unique_ptr` into `shared_ptr`, you can use `std::shared_ptr<T>(std::move(ptr))`.
  auto Clone() const -> std::unique_ptr<TrieNode> override {
    return std::make_unique<TrieNodeWithValue<T>>(children_, value_);
  }

  // The value associated with this trie node.
  std::shared_ptr<T> value_;
};

// A Trie is a data structure that maps strings to values of type T. All operations on a Trie should not
// modify the trie itself. It should reuse the existing nodes as much as possible, and create new nodes to
// represent the new trie.
//
// You are NOT allowed to remove any `const` in this project, or use `mutable` to bypass the const checks.
class Trie {
 private:
  // The root of the trie.
  std::shared_ptr<const TrieNode> root_{nullptr};

  // Create a new trie with the given root.
  explicit Trie(std::shared_ptr<const TrieNode> root) : root_(std::move(root)) {}

 public:
  // Create an empty trie.
  Trie() = default;

  template <class T>
  auto Get(std::string_view key) const -> const T *{
    if ( root_ == nullptr) {
        return nullptr;
    }
    const TrieNode* node = root_.get();
    for (char ch : key) {
        auto it = node->children_.find(ch);
        if (it == node->children_.end()) {
            return nullptr;
        }
        node = it->second.get();
    }
    if (!node->is_value_node_) {
        return nullptr;
    }
    const auto* value_node = dynamic_cast<const TrieNodeWithValue<T>*>(node);
    if (value_node == nullptr) {
        return nullptr;
    }

    return value_node->value_.get();
    
  }

  template <class T>
  auto Put(std::string_view key, T value) const -> Trie{
  if (key.empty()) {
   auto new_value = std::make_shared<T>(std::move(value));
    if (root_ == nullptr) {
        return Trie(std::make_shared<TrieNodeWithValue<T>>(
            std::map<char, std::shared_ptr<const TrieNode>>{}, new_value));
    }
    return Trie(std::make_shared<TrieNodeWithValue<T>>(root_->children_, new_value));
}

    // 我们将构建一条新路径，复用不变的部分
    std::vector<std::shared_ptr<const TrieNode>> parent_node;
    std::vector<char> path_chars;
    parent_node.reserve(key.size()+1);

    std::shared_ptr<const TrieNode> current = root_;

    // 第一阶段：遍历并决定哪些节点需要复制
    for (size_t i = 0; i < key.size(); ++i) {
        char ch = key[i];
        parent_node.push_back(current);
        path_chars.push_back(ch);

        if (current == nullptr) {
            // 从这里开始全部新建
            continue;
        }

        auto it = current->children_.find(ch);
        if (it != current->children_.end()) {
            // 没有这个分支，从这里开始需要新建
            current = it->second;
        }else{
          current=nullptr;
        }    
    }
  auto new_value = std::make_shared<T>(std::move(value));
std::shared_ptr<const TrieNode> new_child;
if (current != nullptr) {
  new_child = std::make_shared<TrieNodeWithValue<T>>(current->children_, new_value);
} else {
  new_child = std::make_shared<TrieNodeWithValue<T>>(
      std::map<char, std::shared_ptr<const TrieNode>>{}, new_value);
}
// 倒序重建路径
for (int i = static_cast<int>(key.size()) - 1; i >= 0; --i) {
  char ch = path_chars[i];
  const auto &parent = parent_node[i];
  std::map<char, std::shared_ptr<const TrieNode>> new_children;
  if (parent != nullptr) {
    new_children = parent->children_;
  }
  new_children[ch] = new_child;
  if (parent != nullptr) {
    auto cloned = parent->Clone();               // 多态克隆：保留值类型
    cloned->children_ = std::move(new_children); // 只改克隆体
    new_child = std::shared_ptr<const TrieNode>(std::move(cloned));
  } else {
    new_child = std::make_shared<const TrieNode>(std::move(new_children));
  }
}
  return Trie(new_child);
  }



auto Remove(std::string_view key) const -> Trie {
    if (root_ == nullptr) {
        return *this;
    }

    std::vector<std::shared_ptr<const TrieNode>> path;
    path.reserve(key.size() + 1);
    path.push_back(root_);

    auto current = root_;
    for (char ch : key) {
        auto it = current->children_.find(ch);
        if (it == current->children_.end()) {
            return *this;
        }
        current = it->second;
        path.push_back(current);
    }

    if (!current->is_value_node_) {
        return *this;
    }

    // 目标节点：去掉 value，保留 children（或变成 nullptr）
    std::shared_ptr<const TrieNode> new_node;
    if (current->children_.empty()) {
        new_node = nullptr;
    } else {
        new_node = std::make_shared<TrieNode>(current->children_);
    }

    // 回溯重建
    for (int i = static_cast<int>(key.size()) - 1; i >= 0; --i) {
        char ch = key[i];
        const auto &parent = path[i];

        auto new_children = parent->children_;
        if (new_node == nullptr) {
            new_children.erase(ch);
        } else {
            new_children[ch] = new_node;
        }

        // 彻底剪枝：包括根节点
        if (new_children.empty() && !parent->is_value_node_) {
            new_node = nullptr;
        } else {
            auto cloned = parent->Clone();              // 需要正确 override
            cloned->children_ = std::move(new_children);
            new_node = std::shared_ptr<const TrieNode>(std::move(cloned));
        }
    }

    return Trie(new_node);
}

  // Get the root of the trie, should only be used in test cases.
  auto GetRoot() const -> std::shared_ptr<const TrieNode> { return root_; }
};

}  // namespace bustub
