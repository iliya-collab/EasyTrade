#ifndef OWNINGPOOL_HPP
#define OWNINGPOOL_HPP

#include <memory>
#include <unordered_map>

namespace Core
{

template <typename T>
class OwningPool
{
public:

    using Pool = std::unordered_map<std::string, std::unique_ptr<T>>;

    explicit OwningPool() = default;

    ~OwningPool() = default;

    OwningPool(OwningPool&&) noexcept = default;
    OwningPool& operator=(OwningPool&&) noexcept = default;

    OwningPool(const OwningPool&) = delete;
    OwningPool& operator=(const OwningPool&) = delete;

    const Pool& pool() const
    {
        return m_pool;
    }

    T* get(const std::string& key)
    {
        const auto it = m_pool.find(key);
        return it != m_pool.end() ? it->second.get() : nullptr;
    }

    bool isEmpty() const
    {
        return m_pool.empty();
    }

    bool contains(const std::string& key) const
    {
        return m_pool.contains(key);
    }

    std::size_t size() const
    {
        return m_pool.size();
    }

    bool add(const std::string& key, std::unique_ptr<T> comp)
    {
        if (!comp)
            return false;

        auto [it, inserted] = m_pool.try_emplace(key, std::move(comp));
        return inserted;
    }

    bool remove(const std::string& key)
    {
        auto it = m_pool.find(key);
        if (it == m_pool.end())
            return false;

        m_pool.erase(it);
        return true;
    }

    void clear()
    {
        m_pool.clear();
    }

private:

    Pool m_pool;

};

}

#endif // OWNINGPOOL_HPP
