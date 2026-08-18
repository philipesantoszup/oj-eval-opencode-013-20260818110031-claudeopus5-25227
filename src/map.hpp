/**
 * implement a container like std::map
 *
 * Implementation: Red-Black tree.
 *
 * Design notes:
 *  - Each element lives in its own node.  Nodes are never value-assigned:
 *    erase() re-links nodes instead of copying data, therefore neither Key
 *    nor T needs to be assignable or default constructible (operator[] is
 *    the only place a T is default constructed, and it is only instantiated
 *    when actually used).
 *  - An iterator keeps the owning container plus the node it points at.
 *    A null node means past-the-end, so an end iterator stays usable even
 *    when the container is modified afterwards (--map.end() always works).
 *  - Iterators belonging to different containers always compare unequal.
 */
#ifndef SJTU_MAP_HPP
#define SJTU_MAP_HPP

// only for std::less<T>
#include <functional>
#include <cstddef>
#include "utility.hpp"
#include "exceptions.hpp"

namespace sjtu {

template<class Key, class T, class Compare = std::less<Key> >
class map {
  public:
   typedef pair<const Key, T> value_type;

  private:
   struct Node {
       value_type data;
       Node *left, *right, *parent;
       bool red;
       Node(const value_type &v, Node *p, bool r)
           : data(v), left(nullptr), right(nullptr), parent(p), red(r) {}
       Node(const Key &k, const T &t, Node *p, bool r)
           : data(k, t), left(nullptr), right(nullptr), parent(p), red(r) {}
   };

   Node *root_;
   /* cached extremes, so begin() and --end() cost O(1) */
   Node *first_;
   Node *last_;
   size_t size_;
   Compare comp_;

   static Node *leftmost(Node *x) {
       if (x == nullptr) return nullptr;
       while (x->left != nullptr) x = x->left;
       return x;
   }
   static Node *rightmost(Node *x) {
       if (x == nullptr) return nullptr;
       while (x->right != nullptr) x = x->right;
       return x;
   }
   static Node *next_node(Node *x) {
       if (x == nullptr) return nullptr;
       if (x->right != nullptr) return leftmost(x->right);
       Node *p = x->parent;
       while (p != nullptr && x == p->right) { x = p; p = p->parent; }
       return p;
   }
   static Node *prev_node(Node *x) {
       if (x == nullptr) return nullptr;
       if (x->left != nullptr) return rightmost(x->left);
       Node *p = x->parent;
       while (p != nullptr && x == p->left) { x = p; p = p->parent; }
       return p;
   }
   static bool is_red(Node *x) { return x != nullptr && x->red; }

   void rotate_left(Node *x) {
       Node *y = x->right;
       x->right = y->left;
       if (y->left != nullptr) y->left->parent = x;
       y->parent = x->parent;
       if (x->parent == nullptr) root_ = y;
       else if (x == x->parent->left) x->parent->left = y;
       else x->parent->right = y;
       y->left = x;
       x->parent = y;
   }
   void rotate_right(Node *x) {
       Node *y = x->left;
       x->left = y->right;
       if (y->right != nullptr) y->right->parent = x;
       y->parent = x->parent;
       if (x->parent == nullptr) root_ = y;
       else if (x == x->parent->right) x->parent->right = y;
       else x->parent->left = y;
       y->right = x;
       x->parent = y;
   }

   void insert_fixup(Node *z) {
       while (z->parent != nullptr && z->parent->red) {
           Node *p = z->parent, *g = p->parent;
           if (p == g->left) {
               Node *u = g->right;
               if (is_red(u)) {
                   p->red = false; u->red = false; g->red = true; z = g;
               } else {
                   if (z == p->right) { rotate_left(p); z = p; p = z->parent; }
                   p->red = false; g->red = true; rotate_right(g);
                   break;
               }
           } else {
               Node *u = g->left;
               if (is_red(u)) {
                   p->red = false; u->red = false; g->red = true; z = g;
               } else {
                   if (z == p->left) { rotate_right(p); z = p; p = z->parent; }
                   p->red = false; g->red = true; rotate_left(g);
                   break;
               }
           }
       }
       root_->red = false;
   }

   /* replace the subtree rooted at u by the subtree rooted at v */
   void transplant(Node *u, Node *v) {
       if (u->parent == nullptr) root_ = v;
       else if (u == u->parent->left) u->parent->left = v;
       else u->parent->right = v;
       if (v != nullptr) v->parent = u->parent;
   }

   /* x carries one extra black; parent is its parent (x may be null) */
   void erase_fixup(Node *x, Node *parent) {
       while (x != root_ && !is_red(x)) {
           if (parent == nullptr) break;
           if (x == parent->left) {
               Node *w = parent->right;
               if (is_red(w)) {
                   w->red = false;
                   parent->red = true;
                   rotate_left(parent);
                   w = parent->right;
               }
               if (w == nullptr) { x = parent; parent = x->parent; continue; }
               if (!is_red(w->left) && !is_red(w->right)) {
                   w->red = true;
                   x = parent;
                   parent = x->parent;
               } else {
                   if (!is_red(w->right)) {
                       if (w->left != nullptr) w->left->red = false;
                       w->red = true;
                       rotate_right(w);
                       w = parent->right;
                   }
                   w->red = parent->red;
                   parent->red = false;
                   if (w->right != nullptr) w->right->red = false;
                   rotate_left(parent);
                   x = root_;
                   break;
               }
           } else {
               Node *w = parent->left;
               if (is_red(w)) {
                   w->red = false;
                   parent->red = true;
                   rotate_right(parent);
                   w = parent->left;
               }
               if (w == nullptr) { x = parent; parent = x->parent; continue; }
               if (!is_red(w->left) && !is_red(w->right)) {
                   w->red = true;
                   x = parent;
                   parent = x->parent;
               } else {
                   if (!is_red(w->left)) {
                       if (w->right != nullptr) w->right->red = false;
                       w->red = true;
                       rotate_left(w);
                       w = parent->left;
                   }
                   w->red = parent->red;
                   parent->red = false;
                   if (w->left != nullptr) w->left->red = false;
                   rotate_right(parent);
                   x = root_;
                   break;
               }
           }
       }
       if (x != nullptr) x->red = false;
   }

   void erase_node(Node *z) {
       /* refresh the cached extremes before z disappears */
       if (z == first_) first_ = next_node(z);
       if (z == last_) last_ = prev_node(z);

       Node *x = nullptr, *x_parent = nullptr;
       bool removed_black;
       if (z->left == nullptr) {
           removed_black = !z->red;
           x = z->right;
           x_parent = z->parent;
           transplant(z, z->right);
       } else if (z->right == nullptr) {
           removed_black = !z->red;
           x = z->left;
           x_parent = z->parent;
           transplant(z, z->left);
       } else {
           Node *y = leftmost(z->right);   /* successor, has no left child */
           removed_black = !y->red;
           x = y->right;
           if (y->parent == z) {
               x_parent = y;
           } else {
               x_parent = y->parent;
               transplant(y, y->right);
               y->right = z->right;
               y->right->parent = y;
           }
           transplant(z, y);
           y->left = z->left;
           y->left->parent = y;
           y->red = z->red;
       }
       if (removed_black) erase_fixup(x, x_parent);
       delete z;
       --size_;
   }

   Node *find_node(const Key &key) const {
       Node *cur = root_;
       while (cur != nullptr) {
           if (comp_(key, cur->data.first)) cur = cur->left;
           else if (comp_(cur->data.first, key)) cur = cur->right;
           else return cur;
       }
       return nullptr;
   }

   static void destroy(Node *node) {
       while (node != nullptr) {
           destroy(node->left);
           Node *r = node->right;
           delete node;
           node = r;
       }
   }

   static Node *copy_subtree(Node *other, Node *parent) {
       if (other == nullptr) return nullptr;
       Node *node = new Node(other->data, parent, other->red);
       try {
           node->left = copy_subtree(other->left, node);
           node->right = copy_subtree(other->right, node);
       } catch (...) {
           destroy(node->left);
           destroy(node->right);
           delete node;
           throw;
       }
       return node;
   }

   /* returns the node holding the key and whether a new node was created */
   pair<Node *, bool> insert_node(const value_type &value) {
       if (root_ == nullptr) {
           root_ = new Node(value, nullptr, false);
           first_ = last_ = root_;
           ++size_;
           return pair<Node *, bool>(root_, true);
       }
       Node *cur = root_, *parent = nullptr;
       bool to_left = false;
       while (cur != nullptr) {
           parent = cur;
           if (comp_(value.first, cur->data.first)) { cur = cur->left; to_left = true; }
           else if (comp_(cur->data.first, value.first)) { cur = cur->right; to_left = false; }
           else return pair<Node *, bool>(cur, false);
       }
       Node *node = new Node(value, parent, true);
       if (to_left) parent->left = node;
       else parent->right = node;
       if (parent == first_ && to_left) first_ = node;
       if (parent == last_ && !to_left) last_ = node;
       ++size_;
       insert_fixup(node);
       return pair<Node *, bool>(node, true);
   }

   /* like insert_node but builds the value in place (needs T() only here) */
   pair<Node *, bool> insert_default(const Key &key) {
       if (root_ == nullptr) {
           root_ = new Node(key, T(), nullptr, false);
           first_ = last_ = root_;
           ++size_;
           return pair<Node *, bool>(root_, true);
       }
       Node *cur = root_, *parent = nullptr;
       bool to_left = false;
       while (cur != nullptr) {
           parent = cur;
           if (comp_(key, cur->data.first)) { cur = cur->left; to_left = true; }
           else if (comp_(cur->data.first, key)) { cur = cur->right; to_left = false; }
           else return pair<Node *, bool>(cur, false);
       }
       Node *node = new Node(key, T(), parent, true);
       if (to_left) parent->left = node;
       else parent->right = node;
       if (parent == first_ && to_left) first_ = node;
       if (parent == last_ && !to_left) last_ = node;
       ++size_;
       insert_fixup(node);
       return pair<Node *, bool>(node, true);
   }

  public:
   class const_iterator;

   class iterator {
       friend class map;
       friend class const_iterator;
      private:
       map *cont_;
       Node *node_;
       iterator(map *c, Node *n) : cont_(c), node_(n) {}
      public:
       typedef pair<const Key, T> value_type;
       typedef value_type *pointer;
       typedef value_type &reference;
       typedef ptrdiff_t difference_type;

       iterator() : cont_(nullptr), node_(nullptr) {}
       iterator(const iterator &other) : cont_(other.cont_), node_(other.node_) {}

       /* iter++ */
       iterator operator++(int) {
           iterator tmp(*this);
           ++(*this);
           return tmp;
       }

       /* ++iter */
       iterator &operator++() {
           if (cont_ == nullptr || node_ == nullptr) throw invalid_iterator();
           node_ = map::next_node(node_);
           return *this;
       }

       /* iter-- */
       iterator operator--(int) {
           iterator tmp(*this);
           --(*this);
           return tmp;
       }

       /* --iter */
       iterator &operator--() {
           if (cont_ == nullptr) throw invalid_iterator();
           if (node_ == nullptr) {
               if (cont_->last_ == nullptr) throw invalid_iterator();
               node_ = cont_->last_;
           } else {
               Node *prev = map::prev_node(node_);
               if (prev == nullptr) throw invalid_iterator();
               node_ = prev;
           }
           return *this;
       }

       value_type &operator*() const {
           if (node_ == nullptr) throw invalid_iterator();
           return node_->data;
       }

       value_type *operator->() const noexcept { return &(node_->data); }

       bool operator==(const iterator &rhs) const {
           return cont_ == rhs.cont_ && node_ == rhs.node_;
       }
       bool operator==(const const_iterator &rhs) const {
           return cont_ == rhs.cont_ && node_ == rhs.node_;
       }
       bool operator!=(const iterator &rhs) const { return !(*this == rhs); }
       bool operator!=(const const_iterator &rhs) const { return !(*this == rhs); }
   };

   class const_iterator {
       friend class map;
       friend class iterator;
      private:
       const map *cont_;
       Node *node_;
       const_iterator(const map *c, Node *n) : cont_(c), node_(n) {}
      public:
       typedef pair<const Key, T> value_type;
       typedef const value_type *pointer;
       typedef const value_type &reference;
       typedef ptrdiff_t difference_type;

       const_iterator() : cont_(nullptr), node_(nullptr) {}
       const_iterator(const const_iterator &other)
           : cont_(other.cont_), node_(other.node_) {}
       const_iterator(const iterator &other)
           : cont_(other.cont_), node_(other.node_) {}

       const_iterator operator++(int) {
           const_iterator tmp(*this);
           ++(*this);
           return tmp;
       }
       const_iterator &operator++() {
           if (cont_ == nullptr || node_ == nullptr) throw invalid_iterator();
           node_ = map::next_node(node_);
           return *this;
       }
       const_iterator operator--(int) {
           const_iterator tmp(*this);
           --(*this);
           return tmp;
       }
       const_iterator &operator--() {
           if (cont_ == nullptr) throw invalid_iterator();
           if (node_ == nullptr) {
               if (cont_->last_ == nullptr) throw invalid_iterator();
               node_ = cont_->last_;
           } else {
               Node *prev = map::prev_node(node_);
               if (prev == nullptr) throw invalid_iterator();
               node_ = prev;
           }
           return *this;
       }

       const value_type &operator*() const {
           if (node_ == nullptr) throw invalid_iterator();
           return node_->data;
       }

       const value_type *operator->() const noexcept { return &(node_->data); }

       bool operator==(const iterator &rhs) const {
           return cont_ == rhs.cont_ && node_ == rhs.node_;
       }
       bool operator==(const const_iterator &rhs) const {
           return cont_ == rhs.cont_ && node_ == rhs.node_;
       }
       bool operator!=(const iterator &rhs) const { return !(*this == rhs); }
       bool operator!=(const const_iterator &rhs) const { return !(*this == rhs); }
   };

   map() : root_(nullptr), first_(nullptr), last_(nullptr), size_(0), comp_() {}

   map(const map &other)
       : root_(nullptr), first_(nullptr), last_(nullptr),
         size_(other.size_), comp_(other.comp_) {
       root_ = copy_subtree(other.root_, nullptr);
       first_ = leftmost(root_);
       last_ = rightmost(root_);
   }

   map &operator=(const map &other) {
       if (this == &other) return *this;
       Node *new_root = copy_subtree(other.root_, nullptr);
       destroy(root_);
       root_ = new_root;
       first_ = leftmost(root_);
       last_ = rightmost(root_);
       size_ = other.size_;
       comp_ = other.comp_;
       return *this;
   }

   ~map() {
       destroy(root_);
       root_ = nullptr;
       first_ = last_ = nullptr;
       size_ = 0;
   }

   /**
    * access specified element with bounds checking
    */
   T &at(const Key &key) {
       Node *node = find_node(key);
       if (node == nullptr) throw index_out_of_bound();
       return node->data.second;
   }

   const T &at(const Key &key) const {
       Node *node = find_node(key);
       if (node == nullptr) throw index_out_of_bound();
       return node->data.second;
   }

   /**
    * access specified element, inserting a default value if absent
    */
   T &operator[](const Key &key) {
       return insert_default(key).first->data.second;
   }

   const T &operator[](const Key &key) const {
       Node *node = find_node(key);
       if (node == nullptr) throw index_out_of_bound();
       return node->data.second;
   }

   iterator begin() { return iterator(this, first_); }
   const_iterator cbegin() const { return const_iterator(this, first_); }

   iterator end() { return iterator(this, nullptr); }
   const_iterator cend() const { return const_iterator(this, nullptr); }

   bool empty() const { return size_ == 0; }

   size_t size() const { return size_; }

   void clear() {
       destroy(root_);
       root_ = nullptr;
       first_ = last_ = nullptr;
       size_ = 0;
   }

   pair<iterator, bool> insert(const value_type &value) {
       pair<Node *, bool> ret = insert_node(value);
       return pair<iterator, bool>(iterator(this, ret.first), ret.second);
   }

   void erase(iterator pos) {
       if (pos.cont_ != this || pos.node_ == nullptr) throw invalid_iterator();
       erase_node(pos.node_);
   }

   size_t count(const Key &key) const {
       return find_node(key) == nullptr ? 0 : 1;
   }

   iterator find(const Key &key) { return iterator(this, find_node(key)); }

   const_iterator find(const Key &key) const {
       return const_iterator(this, find_node(key));
   }
};

}

#endif
