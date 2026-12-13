# Hashing

**Header:** `fiction/utils/stl/hash.hpp`

`fiction::utils::stl::hash<Key>` hashes pairs, arrays, sets, and multisets, including nested
combinations. It uses `std::hash` for individual elements. Supply the hasher as the third
template argument of an unordered map or the second argument of an unordered set.

```cpp
using key = std::pair<int, int>;
std::unordered_map<key, int, fiction::utils::stl::hash<key>> counts;
```

```{doxygenfunction} fiction::utils::stl::hash_combine

```
