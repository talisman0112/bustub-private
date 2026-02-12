//===----------------------------------------------------------------------===//
//
//                         BusTub
//
// trie_store.h
//
// Identification: src/include/primer/trie_store.h
//
// Copyright (c) 2015-2025, Carnegie Mellon University Database Group
//
//===----------------------------------------------------------------------===//

#pragma once

#include <optional>
#include <shared_mutex>
#include <utility>

#include "primer/trie.h"

namespace bustub {

// This class is used to guard the value returned by the trie. It holds a reference to the root so
// that the reference to the value will not be invalidated.
template <class T>
class ValueGuard {
 public:
  ValueGuard(Trie root, const T &value) : root_(std::move(root)), value_(value) {}
  auto operator*() const -> const T & { return value_; }

 private:
  Trie root_;
  const T &value_;
};

// This class is a thread-safe wrapper around the Trie class. It provides a simple interface for
// accessing the trie. It should allow concurrent reads and a single write operation at the same
// time.
class TrieStore {
 public:
  template <class T>
  auto Get(std::string_view key) -> std::optional<ValueGuard<T>>{
    
    Trie root_snapshot;
    {
    std::lock_guard<std::mutex> lock(root_lock_);
    root_snapshot = root_;
    }
    const T* value_ptr = root_snapshot.Get<T>(key);
    if (value_ptr != nullptr) {
    // ValueGuard 会持有 root_snapshot，确保内存不被释放
    return ValueGuard<T>(std::move(root_snapshot), *value_ptr);
  }
  
  return std::nullopt;
  }

  template <class T>
  void Put(std::string_view key, T value) {
  // 1. 拿写锁，确保同一时间只有一个线程在执行 Put/Remove
  std::lock_guard<std::mutex> write_lock(write_lock_);

  // 2. 获取当前的 root
  Trie current_root;
  {
    std::lock_guard<std::mutex> root_lock(root_lock_);
    current_root = root_;
  }

  // 3. 调用你写的 Trie::Put。
  // 这一步是在旧树的基础上生成一棵包含新节点的新树
  // 这一步最耗时，但它在 root_lock_ 之外！
  Trie new_trie = current_root.Put<T>(key, std::move(value));

  // 4. 更新 TrieStore 的 root_
  {
    std::lock_guard<std::mutex> root_lock(root_lock_);
    root_ = std::move(new_trie);
  }
}


  void Remove(std::string_view key){
     std::lock_guard<std::mutex> write_lock(write_lock_);
  Trie current_root;
  {
    std::lock_guard<std::mutex> root_lock(root_lock_);
    current_root = root_;
  }
  // 3. 调用你写的 Trie::Put。
  // 这一步是在旧树的基础上生成一棵包含新节点的新树
  // 这一步最耗时，但它在 root_lock_ 之外！
  Trie new_trie = current_root.Remove(key);
  // 4. 更新 TrieStore 的 root_
  {
    std::lock_guard<std::mutex> root_lock(root_lock_);
    root_ = std::move(new_trie);
  }
  }

 private:
  // This mutex protects the root. Every time you want to access the trie root or modify it, you
  // will need to take this lock.
  std::mutex root_lock_;

  // This mutex sequences all writes operations and allows only one write operation at a time.
  std::mutex write_lock_;

  // Stores the current root for the trie.
  Trie root_;
};

}  // namespace bustub
