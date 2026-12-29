#ifndef OUTFOREST_HPP
#define OUTFOREST_HPP

#include <vector>
#include <memory>
#include <string>
#include <unordered_map>
#include <optional>

namespace Core
{

template<typename T>
class OutForest
{
private:

    using Ptr = std::unique_ptr<T>;

    struct Node
    {
        Ptr pvalue;
        std::string sourceId; // у корня пуст
        std::vector<std::string> dependents; // у листьев пуст
    };

    std::vector<std::string> m_roots;
    std::unordered_map<std::string, Node> m_nodes;

public:

    explicit OutForest() = default;

    ~OutForest() = default;

    OutForest(OutForest&&) noexcept = default;
    OutForest& operator=(OutForest&&) noexcept = default;

    OutForest(const OutForest&) = delete;
    OutForest& operator=(const OutForest&) = delete;

    bool add(const std::string& id, Ptr pvalue)
    {
        if (!pvalue || !m_nodes.try_emplace(id, std::move(pvalue)).second)
            return false;

        m_roots.push_back(id);

        return true;
    }

    T* get(const std::string& id) const
    {
        const auto it = m_nodes.find(id);
        return it != m_nodes.end() ? it->second.pvalue.get() : nullptr;
    }

    T* source(const std::string& id) const
    {
        const auto currentNode = m_nodes.find(id);
        if (currentNode == m_nodes.end())
            return nullptr;

        const auto sourceNode = m_nodes.find(currentNode->second.sourceId);
        return sourceNode != m_nodes.end() ? sourceNode->second.pvalue.get() : nullptr;
    }

    bool contains(const std::string& id) const
    {
        return m_nodes.contains(id);
    }

    bool isRoot(const std::string& id) const
    {
        const auto it = m_nodes.find(id);
        return it != m_nodes.end() ? it->second.sourceId.empty() : false;
    }

    // false, если получится цикл
    bool canLink(const std::string& id, std::string sourceId) const
    {
        if (!m_nodes.contains(id) || !m_nodes.contains(sourceId))
            return false;

        while (!sourceId.empty())
        {
            if (id == sourceId)
                return false;
            sourceId = m_nodes.at(sourceId).sourceId;
        }

        return true;
    }
    // после праверки canLink
    void link(const std::string& id, const std::string& sourceId)
    {
        unlink(id);
        std::erase(m_roots, id);
        m_nodes.at(id).sourceId = sourceId;
        m_nodes.at(sourceId).dependents.push_back(id);
    }
    void unlink(const std::string& id)
    {
        auto node = m_nodes.find(id);
        if (node == m_nodes.end() || node->second.sourceId.empty())
            return;

        auto source = m_nodes.find(node->second.sourceId);
        if (source != m_nodes.end())
            std::erase(source->second.dependents, id);

        node->second.sourceId.clear();
        m_roots.push_back(id);
    }

    std::vector<std::string> roots() const
    {
        return m_roots;
    }
    std::vector<std::string> dependents(const std::string& id) const
    {
        return m_nodes.at(id).dependents;
    }
    // Удаляет узел с id и переносит все его зависимости в корень
    bool remove(const std::string& id)
    {
        if (!m_nodes.contains(id))
            return false;

        for (const auto& child : dependents(id))
            unlink(child);

        unlink(id);
        std::erase(m_roots, id);
        m_nodes.erase(id);

        return true;
    }
    // Полностью удаляет ветвь, начиная с узла с id
    std::vector<std::string> removeDependents(const std::string& id)
    {
        std::vector<std::string> removed;
        if (!m_nodes.contains(id))
            return removed;

        for (const auto& child : dependents(id))
        {
            auto sub = removeDependents(child);
            removed.insert(removed.end(), sub.begin(), sub.end());
        }

        remove(id);
        removed.push_back(id);

        return removed;
    }
    std::string rootOf(std::string id) const
    {
        while (!m_nodes.at(id).sourceId.empty())
            id = m_nodes.at(id).sourceId;
        return id;
    }

    template<typename Fn>
    void visit(const std::string& id, Fn&& fn)
    {
        auto& node = m_nodes.at(id);
        fn(*node.pvalue);
        for (const auto& child : node.dependents)
            visit(child, fn);
    }

    template<typename Fn>
    void visitAll(Fn&& fn)
    {
        for (const auto& root : m_roots)
            visit(root, fn);
    }

};

}

#endif // OUTFOREST_HPP
