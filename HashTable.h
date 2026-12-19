// HashTable.h - our own hash table (key -> value) using SEPARATE CHAINING.
//
// HOW IT WORKS
//   * There is an array of "buckets". Each bucket is the start (head) of a
//     singly linked list called a "chain".
//   * index = hash(key) % number_of_buckets   -> tells us which bucket to use.
//   * Two keys can land in the same bucket (a "collision"). That is fine: both
//     simply sit in that bucket's chain, and we compare keys while walking it.
//
//   Example with 4 buckets:
//     [0] -> ("ali", 3) -> ("zed", 9)     <- collision: two keys in bucket 0
//     [1] (empty)
//     [2] -> ("sara", 5)
//     [3] (empty)
//
// REHASHING
//   If chains get long, lookups get slow. So before adding a NEW key we check the
//   load factor (size / buckets). If it would go above 0.75 we DOUBLE the number
//   of buckets and re-link every node into the bigger array. With this rule the
//   average chain length always stays below 1, so put/find/remove are O(1) on
//   average. (Worst case O(n) only if the hash function sends everything to one
//   bucket - the tests do this on purpose to prove we are still correct.)
//
// USED FOR (see the project document)
//   * accounts : username -> record number in players.bin
//   * sessions : login token -> session info
//   * also handy: token -> running game, username -> rate-limit counters
//
// NOT THREAD-SAFE. Our design applies every request in ONE worker thread, so no
// locks are needed. If several threads ever share a table, wrap calls in a mutex.
//
// NOTE: StringHash below is for TABLE INDEXING only. Password hashing is a
// different job and is done separately in the accounts code.
#ifndef DS_HASHTABLE_H
#define DS_HASHTABLE_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// FNV-1a, 64 bit: start from a fixed number, and for every byte
// "xor the byte in, then multiply by a big prime". Short, fast, spreads well.
inline uint64_t fnv1a64(const std::string& s) {
    uint64_t h = 14695981039346656037ULL;      // FNV offset basis
    for (size_t i = 0; i < s.size(); ++i) {
        h ^= static_cast<unsigned char>(s[i]);
        h *= 1099511628211ULL;                 // FNV prime
    }
    return h;
}

// Default hash function object for std::string keys.
struct StringHash {
    size_t operator()(const std::string& s) const { return static_cast<size_t>(fnv1a64(s)); }
};

// K = key type (needs ==), V = value type (needs copy assignment),
// Hash = function object: size_t operator()(const K&) const
template <typename K, typename V, typename Hash = StringHash>
class HashTable {
    struct Node {
        K key;
        V value;
        Node* next;  // next node in the same bucket's chain
        Node(const K& k, const V& v) : key(k), value(v), next(nullptr) {}
    };

    std::vector<Node*> buckets_;  // buckets_[i] = first node of chain i (or nullptr)
    size_t size_;                 // number of stored entries
    Hash hash_;

    HashTable(const HashTable&) = delete;             // copying a table is not needed
    HashTable& operator=(const HashTable&) = delete;

    size_t indexOf(const K& key) const { return hash_(key) % buckets_.size(); }

    Node* findNode(const K& key) const {
        for (Node* n = buckets_[indexOf(key)]; n != nullptr; n = n->next) {
            if (n->key == key) return n;
        }
        return nullptr;
    }

    // Move every node into a new bucket array of newCount buckets.
    // Nodes are only RE-LINKED, never copied, so pointers returned by find()
    // stay valid after a rehash.
    void rehash(size_t newCount) {
        std::vector<Node*> fresh(newCount, nullptr);
        for (size_t b = 0; b < buckets_.size(); ++b) {
            Node* n = buckets_[b];
            while (n != nullptr) {
                Node* next = n->next;                 // remember before we change n->next
                size_t i = hash_(n->key) % newCount;  // its place in the new array
                n->next = fresh[i];                   // push to the front of the new chain
                fresh[i] = n;
                n = next;
            }
        }
        buckets_.swap(fresh);
    }

public:
    explicit HashTable(size_t initialBuckets = 16)
        : buckets_(initialBuckets < 1 ? 1 : initialBuckets, nullptr), size_(0) {
    }

    ~HashTable() { clear(); }

    // Insert a new key, or update the value of an existing key.
    // Returns true if the key was new, false if it already existed (value updated).
    bool put(const K& key, const V& value) {
        Node* existing = findNode(key);
        if (existing != nullptr) {
            existing->value = value;
            return false;
        }
        // Keep the load factor (size / buckets) at or below 0.75 after the insert.
        // Integer form of (size + 1) / buckets > 0.75, so no floating point is needed.
        while ((size_ + 1) * 4 > buckets_.size() * 3) {
            rehash(buckets_.size() * 2);
        }
        size_t i = indexOf(key);
        Node* node = new Node(key, value);
        node->next = buckets_[i];  // new node becomes the head of its chain
        buckets_[i] = node;
        ++size_;
        return true;
    }

    // Pointer to the stored value, or nullptr if the key is not in the table.
    // The pointer stays valid until that key is removed (or the table is cleared).
    V* find(const K& key) {
        Node* n = findNode(key);
        return n ? &n->value : nullptr;
    }
    const V* find(const K& key) const {
        Node* n = findNode(key);
        return n ? &n->value : nullptr;
    }

    bool contains(const K& key) const { return findNode(key) != nullptr; }

    // Delete a key. Returns true if it existed.
    bool remove(const K& key) {
        // "link" points at the pointer that leads to the current node (either the
        // bucket head or some node's next). Unlinking works the same for the
        // first, middle and last node of a chain - no special cases.
        Node** link = &buckets_[indexOf(key)];
        while (*link != nullptr && !((*link)->key == key)) {
            link = &(*link)->next;
        }
        if (*link == nullptr) return false;
        Node* doomed = *link;
        *link = doomed->next;
        delete doomed;
        --size_;
        return true;
    }

    // Delete every entry for which pred(key, value) returns true.
    // Returns how many were deleted. Used to expire old sessions:
    //   sessions.removeIf([now](const std::string&, Session& s) { return s.expiresAtMs <= now; });
    template <typename Pred>
    size_t removeIf(Pred pred) {
        size_t removed = 0;
        for (size_t b = 0; b < buckets_.size(); ++b) {
            Node** link = &buckets_[b];
            while (*link != nullptr) {
                if (pred((*link)->key, (*link)->value)) {
                    Node* doomed = *link;
                    *link = doomed->next;  // stay on this link: it now points to the next node
                    delete doomed;
                    --size_;
                    ++removed;
                }
                else {
                    link = &(*link)->next;
                }
            }
        }
        return removed;
    }

    // Visit every entry exactly once, in no particular order: f(key, value).
    // The value can be modified through the reference. Do NOT put or remove
    // inside f (use removeIf for deleting).
    template <typename Func>
    void forEach(Func f) const {
        for (size_t b = 0; b < buckets_.size(); ++b) {
            for (Node* n = buckets_[b]; n != nullptr; n = n->next) {
                f(n->key, n->value);
            }
        }
    }

    // Remove everything. The number of buckets stays as it is.
    void clear() {
        for (size_t b = 0; b < buckets_.size(); ++b) {
            Node* n = buckets_[b];
            while (n != nullptr) {
                Node* next = n->next;
                delete n;
                n = next;
            }
            buckets_[b] = nullptr;
        }
        size_ = 0;
    }

    size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }
    size_t bucketCount() const { return buckets_.size(); }
    double loadFactor() const { return static_cast<double>(size_) / static_cast<double>(buckets_.size()); }

    // Length of the longest chain (0 for an empty table). For tests and for
    // showing in the viva that the hash function spreads keys well.
    size_t maxChainLength() const {
        size_t longest = 0;
        for (size_t b = 0; b < buckets_.size(); ++b) {
            size_t len = 0;
            for (Node* n = buckets_[b]; n != nullptr; n = n->next) ++len;
            if (len > longest) longest = len;
        }
        return longest;
    }
};

#endif

