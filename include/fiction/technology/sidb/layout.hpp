/*
 * Copyright (c) 2018 - 2023 Marcel Walter
 * Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
 * All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 *
 * Licensed under the MIT License
 */

/**
 * @file
 * @brief The SiDB layout: dots and surface defects on lattice sites of one H-Si lattice.
 * @author Marcel Walter (marcelwa)
 */

#pragma once

#include "fiction/technology/sidb/lattice.hpp"
#include "fiction/technology/sidb/model/defect.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <limits>
#include <optional>
#include <string>
#include <type_traits>
#include <unordered_set>
#include <utility>
#include <vector>

namespace fiction::sidb
{

/**
 * Tags describing the role of a silicon dangling bond. EMPTY denotes an unoccupied site.
 */
enum class dot_tag : uint8_t
{
    /**
     * Unoccupied lattice site.
     */
    EMPTY = ' ',
    /**
     * Untagged dot.
     */
    NORMAL = 'x',
    /**
     * Primary input dot.
     */
    INPUT = 'i',
    /**
     * Primary output dot.
     */
    OUTPUT = 'o',
    /**
     * Logic dot (e.g., a canvas SiDB).
     */
    LOGIC = 'l'
};

/**
 * An SiDB layout: tagged SiDBs and surface defects placed on lattice sites of one H-Si lattice. The
 * layout has value semantics; copies are independent.
 *
 * Dots and defects are kept sorted in raster order, so `sidbs()` is the canonical SiDB order that index-based
 * structures such as charge distributions refer to, and every `foreach_*` traversal is deterministic.
 */
class layout
{
  public:
    /**
     * SiDB dot tags.
     */
    using dot_tag = sidb::dot_tag;
    /**
     * Element type of the gates of SiDB gate libraries.
     */
    using cell_type = dot_tag;
    /**
     * Width of an SiDB in nm. Dots are 0-dimensional entities for simulation purposes.
     */
    static constexpr double CELL_WIDTH = 0.0;
    /**
     * Height of an SiDB in nm. Dots are 0-dimensional entities for simulation purposes.
     */
    static constexpr double CELL_HEIGHT = 0.0;
    /**
     * Horizontal spacing between two SiDBs in nm, as in SiQAD.
     */
    static constexpr double CELL_HSPACE = 0.384;
    /**
     * Average vertical spacing between two SiDB rows in nm, as in SiQAD. SiDBs on the same dimer row sit closer
     * together, SiDBs on different dimer rows further apart.
     */
    static constexpr double CELL_VSPACE = 0.384;
    /**
     * Creates an empty layout on the H-Si(100)-2x1 lattice.
     */
    layout() = default;
    /**
     * Creates an empty layout on the given lattice.
     *
     * @param lat Lattice of the surface.
     * @param name Layout name.
     */
    explicit layout(lattice lat, std::string name = "") : surface_lattice{std::move(lat)}, layout_name{std::move(name)}
    {}
    /**
     * Copies a layout with independent storage.
     *
     * @param other Layout to copy.
     */
    layout(const layout& other) = default;
    /**
     * Moves a layout and transfers its storage.
     *
     * @param other Layout to move.
     */
    layout(layout&& other) noexcept = default;
    /**
     * Copies a layout. Allocation failure leaves this layout unchanged.
     *
     * @param other Layout to copy.
     * @return This layout.
     */
    layout& operator=(const layout& other)
    {
        if (this != &other)
        {
            *this = layout{other};
        }
        return *this;
    }
    /**
     * Moves a layout and transfers its storage.
     *
     * @param other Layout to move.
     * @return This layout.
     */
    layout& operator=(layout&& other) noexcept = default;
    /**
     * Destroys the layout and releases its storage.
     */
    ~layout() = default;
    /**
     * The lattice of the surface.
     *
     * @return The lattice.
     */
    [[nodiscard]] const lattice& get_lattice() const noexcept
    {
        return surface_lattice;
    }
    /**
     * Reassigns the lattice. Sites are kept as they are; only their physical positions change.
     *
     * @param lat New lattice.
     */
    void set_lattice(const lattice& lat)
    {
        surface_lattice = lat;
    }
    /**
     * The layout name.
     *
     * @return Layout name.
     */
    [[nodiscard]] const std::string& get_layout_name() const noexcept
    {
        return layout_name;
    }
    /**
     * Sets the layout name.
     *
     * @param name New layout name.
     */
    void set_layout_name(const std::string& name)
    {
        layout_name = name;
    }

    // ------------------------------------------------------------------------------------------------------- dots

    /**
     * Assigns an SiDB to a lattice site with the given tag, or `dot_tag::NORMAL` by default.
     * Reassigning an occupied site updates its tag. Assigning `dot_tag::EMPTY` removes the SiDB.
     * Allocation failure leaves the dots unchanged.
     *
     * @param s Site.
     * @param tag Dot tag to assign; defaults to `dot_tag::NORMAL`.
     */
    void assign_sidb(const lattice_site& s, const dot_tag tag = dot_tag::NORMAL)
    {
        const auto it = std::ranges::lower_bound(dot_sites, s);
        const auto i  = static_cast<std::size_t>(std::distance(dot_sites.begin(), it));

        if (it != dot_sites.end() && *it == s)
        {
            if (tag == dot_tag::EMPTY)
            {
                dot_sites.erase(it);
                dot_tags.erase(std::next(dot_tags.cbegin(), static_cast<std::ptrdiff_t>(i)));
            }
            else
            {
                dot_tags[i] = tag;
            }
        }
        else if (tag != dot_tag::EMPTY)
        {
            const auto inserted = dot_sites.insert(it, s);
            try
            {
                dot_tags.insert(std::next(dot_tags.cbegin(), static_cast<std::ptrdiff_t>(i)), tag);
            }
            catch (...)
            {
                dot_sites.erase(inserted);
                throw;
            }
        }
    }
    /**
     * The dot tag at a site.
     *
     * @param s Site.
     * @return Dot tag at `s`, `dot_tag::EMPTY` if no SiDB is there.
     */
    [[nodiscard]] dot_tag get_dot_tag(const lattice_site& s) const noexcept
    {
        const auto i = index_of(s);

        return i.has_value() ? dot_tags[*i] : dot_tag::EMPTY;
    }
    /**
     * Whether no SiDB sits at a site.
     *
     * @param s Site.
     * @return `true` iff `s` holds no SiDB.
     */
    [[nodiscard]] bool is_empty_site(const lattice_site& s) const noexcept
    {
        return !index_of(s).has_value();
    }
    /**
     * Whether the layout holds no SiDB. Defects do not count.
     *
     * @return `true` iff there is no SiDB.
     */
    [[nodiscard]] bool is_empty() const noexcept
    {
        return dot_sites.empty();
    }
    /**
     * Number of SiDBs.
     *
     * @return Number of SiDBs.
     */
    [[nodiscard]] uint64_t num_dots() const noexcept
    {
        return dot_sites.size();
    }
    /**
     * Number of tagged SiDBs.
     *
     * @param tag Dot tag.
     * @return Number of SiDBs with tag `tag`.
     */
    [[nodiscard]] uint64_t num_dots_with_tag(const dot_tag tag) const noexcept
    {
        return static_cast<uint64_t>(std::ranges::count(dot_tags, tag));
    }
    /**
     * All sites holding an SiDB of a given dot tag, in raster order.
     *
     * @param tag Dot tag.
     * @return Sites with tag `tag`.
     */
    [[nodiscard]] std::vector<lattice_site> dots_with_tag(const dot_tag tag) const
    {
        std::vector<lattice_site> result{};

        for (std::size_t i = 0; i < dot_sites.size(); ++i)
        {
            if (dot_tags[i] == tag)
            {
                result.push_back(dot_sites[i]);
            }
        }

        return result;
    }
    /**
     * All sites holding an SiDB, in raster order. This is the canonical SiDB order that index-based structures refer
     * to.
     *
     * @return Sorted SiDB sites.
     */
    [[nodiscard]] const std::vector<lattice_site>& sidbs() const noexcept
    {
        return dot_sites;
    }
    /**
     * The index of a site in `sidbs()`.
     *
     * @param s Site.
     * @return Index of `s`, or `std::nullopt` (`None` in Python) if `s` holds no SiDB.
     */
    [[nodiscard]] std::optional<std::size_t> index_of(const lattice_site& s) const noexcept
    {
        const auto it = std::ranges::lower_bound(dot_sites, s);

        if (it != dot_sites.cend() && *it == s)
        {
            return static_cast<std::size_t>(std::distance(dot_sites.cbegin(), it));
        }

        return std::nullopt;
    }
    /**
     * Visits SiDB sites in raster order. Each call uses `fn` as an lvalue and passes the site and, if accepted,
     * its read-only zero-based index. Returning `false` stops the traversal. The layout must not be modified during the
     * traversal. Collect the sites with `dots_with_tag` first to add or remove SiDBs.
     *
     * @tparam Fn Callable on `(const lattice_site&)` or `(const lattice_site&, std::size_t)`.
     * @param fn Function to apply.
     */
    template <typename Fn>
    void foreach_dot(Fn&& fn) const
    {
        for_each_site(dot_sites, std::forward<Fn>(fn));
    }
    /**
     * Number of input SiDBs.
     *
     * @return Number of input SiDBs.
     */
    [[nodiscard]] uint32_t num_pis() const noexcept
    {
        return static_cast<uint32_t>(num_dots_with_tag(dot_tag::INPUT));
    }
    /**
     * Number of output SiDBs.
     *
     * @return Number of output SiDBs.
     */
    [[nodiscard]] uint32_t num_pos() const noexcept
    {
        return static_cast<uint32_t>(num_dots_with_tag(dot_tag::OUTPUT));
    }
    /**
     * Whether a site holds an input SiDB.
     *
     * @param s Site.
     * @return `true` iff `s` holds an input SiDB.
     */
    [[nodiscard]] bool is_pi(const lattice_site& s) const noexcept
    {
        return get_dot_tag(s) == dot_tag::INPUT;
    }
    /**
     * Whether a site holds an output SiDB.
     *
     * @param s Site.
     * @return `true` iff `s` holds an output SiDB.
     */
    [[nodiscard]] bool is_po(const lattice_site& s) const noexcept
    {
        return get_dot_tag(s) == dot_tag::OUTPUT;
    }
    /**
     * Applies a function to every input SiDB site in raster order. Same callable contract as `foreach_dot`.
     *
     * @tparam Fn Callable on `(const lattice_site&)` or `(const lattice_site&, std::size_t)`.
     * @param fn Function to apply.
     */
    template <typename Fn>
    void foreach_pi(Fn&& fn) const
    {
        for_each_site(dots_with_tag(dot_tag::INPUT), std::forward<Fn>(fn));
    }
    /**
     * Applies a function to every output SiDB site in raster order. Same callable contract as `foreach_dot`.
     *
     * @tparam Fn Callable on `(const lattice_site&)` or `(const lattice_site&, std::size_t)`.
     * @param fn Function to apply.
     */
    template <typename Fn>
    void foreach_po(Fn&& fn) const
    {
        for_each_site(dots_with_tag(dot_tag::OUTPUT), std::forward<Fn>(fn));
    }

    // ----------------------------------------------------------------------------------------------------- defects

    /**
     * Places a surface defect at a site. A defect of type `defect_type::NONE` removes the defect from the site.
     *
     * @param s Site.
     * @param d Defect to place.
     */
    void assign_defect(const lattice_site& s, const model::defect& d)
    {
        const auto it =
            std::ranges::lower_bound(surface_defects, s, {}, &std::pair<lattice_site, model::defect>::first);

        if (it != surface_defects.cend() && it->first == s)
        {
            if (d.type == model::defect_type::NONE)
            {
                surface_defects.erase(it);
            }
            else
            {
                it->second = d;
            }
        }
        else if (d.type != model::defect_type::NONE)
        {
            surface_defects.emplace(it, s, d);
        }
    }
    /**
     * Moves the defect at one site to another, replacing whatever defect the target site held.
     * An empty source or identical source and target leaves the defects unchanged.
     *
     * @param source Site holding the defect.
     * @param target Site to move the defect to.
     */
    void move_defect(const lattice_site source, const lattice_site target)
    {
        const auto d = get_defect(source);
        if (source == target || d.type == model::defect_type::NONE)
        {
            return;
        }

        // Defects and sites have nonthrowing moves; erasure leaves capacity for reinsertion.
        assign_defect(source, model::defect{model::defect_type::NONE});
        assign_defect(target, d);
    }
    /**
     * The defect at a site.
     *
     * @param s Site.
     * @return Defect at `s`, or a defect of type `defect_type::NONE` if there is none.
     */
    [[nodiscard]] model::defect get_defect(const lattice_site& s) const noexcept
    {
        const auto it =
            std::ranges::lower_bound(surface_defects, s, {}, &std::pair<lattice_site, model::defect>::first);

        if (it != surface_defects.cend() && it->first == s)
        {
            return it->second;
        }

        return model::defect{model::defect_type::NONE};
    }
    /**
     * Number of surface defects.
     *
     * @return Number of defects.
     */
    [[nodiscard]] uint64_t num_defects() const noexcept
    {
        return surface_defects.size();
    }
    /**
     * Number of positively charged defects.
     *
     * @return Number of defects with positive charge.
     */
    [[nodiscard]] uint64_t num_positively_charged_defects() const noexcept
    {
        return count_defects(model::is_positively_charged_defect);
    }
    /**
     * Number of negatively charged defects.
     *
     * @return Number of defects with negative charge.
     */
    [[nodiscard]] uint64_t num_negatively_charged_defects() const noexcept
    {
        return count_defects(model::is_negatively_charged_defect);
    }
    /**
     * Number of defects classified as charged by `model::is_charged_defect_type`. Includes `DB`, `SI_VACANCY`, and
     * `ARSENIC` even at zero charge; these defects also contribute to `num_neutral_defects`.
     *
     * @return Number of defects with non-zero charge or a charged defect type.
     */
    [[nodiscard]] uint64_t num_charged_defects() const noexcept
    {
        return count_defects(model::is_charged_defect_type);
    }
    /**
     * Number of neutral defects.
     *
     * @return Number of defects with zero charge.
     */
    [[nodiscard]] uint64_t num_neutral_defects() const noexcept
    {
        return count_defects(model::is_neutrally_charged_defect);
    }
    /**
     * All defects with their sites, in raster order.
     *
     * @return Site-defect pairs.
     */
    [[nodiscard]] const std::vector<std::pair<lattice_site, model::defect>>& defects() const noexcept
    {
        return surface_defects;
    }
    /**
     * Visits defects in raster order. Each call uses `fn` as an lvalue and passes the `(site, defect)` pair and,
     * if accepted, its read-only zero-based index. Returning `false` stops the traversal.
     *
     * @tparam Fn Callable on `(const std::pair<lattice_site, model::defect>&)` or the same plus `std::size_t`.
     * @param fn Function to apply.
     */
    template <typename Fn>
    void foreach_defect(Fn&& fn) const
    {
        for_each_site(surface_defects, std::forward<Fn>(fn));
    }
    /**
     * The sites whose SiDBs the defect at a given site would influence: the rectangle around the defect spanned by
     * `model::defect_extent`, counted in unit cells along the lattice vectors and keeping the defect's basis site.
     * The rectangle is clipped to the representable lattice-site coordinates.
     *
     * @param s Site of the defect.
     * @param charged_defect_spacing_overwrite Horizontal and vertical extent to use for charged defects instead of the
     * default.
     * @param neutral_defect_spacing_overwrite Horizontal and vertical extent to use for neutral defects instead of the
     * default.
     * @return Sites influenced by the defect at `s`; empty if `s` holds no defect.
     * @note The result materializes every influenced site and may require substantial memory.
     */
    [[nodiscard]] std::unordered_set<lattice_site> affected_sidbs(
        const lattice_site&                                 s,
        const std::optional<std::pair<uint16_t, uint16_t>>& charged_defect_spacing_overwrite = std::nullopt,
        const std::optional<std::pair<uint16_t, uint16_t>>& neutral_defect_spacing_overwrite = std::nullopt) const
    {
        std::unordered_set<lattice_site> influenced{};

        if (const auto d = get_defect(s); d.type != model::defect_type::NONE)
        {
            const auto [horizontal_extent, vertical_extent] =
                model::defect_extent(d, charged_defect_spacing_overwrite, neutral_defect_spacing_overwrite);

            const auto min_x = std::max<int64_t>(int64_t{s.x} - horizontal_extent, std::numeric_limits<int32_t>::min());
            const auto max_x = std::min<int64_t>(int64_t{s.x} + horizontal_extent, std::numeric_limits<int32_t>::max());
            const auto min_y = std::max<int64_t>(int64_t{s.y} - vertical_extent, std::numeric_limits<int32_t>::min());
            const auto max_y = std::min<int64_t>(int64_t{s.y} + vertical_extent, std::numeric_limits<int32_t>::max());

            for (auto y = min_y; y <= max_y; ++y)
            {
                for (auto x = min_x; x <= max_x; ++x)
                {
                    influenced.insert(lattice_site{static_cast<int32_t>(x), static_cast<int32_t>(y), s.z});
                }
            }
        }

        return influenced;
    }
    /**
     * The union of `affected_sidbs` over every defect.
     *
     * @param charged_defect_spacing_overwrite Horizontal and vertical extent to use for charged defects instead of the
     * default.
     * @param neutral_defect_spacing_overwrite Horizontal and vertical extent to use for neutral defects instead of the
     * default.
     * @return Sites influenced by any defect.
     * @note The result materializes every influenced site and may require substantial memory.
     */
    [[nodiscard]] std::unordered_set<lattice_site> all_affected_sidbs(
        const std::optional<std::pair<uint16_t, uint16_t>>& charged_defect_spacing_overwrite = std::nullopt,
        const std::optional<std::pair<uint16_t, uint16_t>>& neutral_defect_spacing_overwrite = std::nullopt) const
    {
        std::unordered_set<lattice_site> influenced{};

        for (const auto& [s, d] : surface_defects)
        {
            influenced.merge(affected_sidbs(s, charged_defect_spacing_overwrite, neutral_defect_spacing_overwrite));
        }

        return influenced;
    }

    // ---------------------------------------------------------------------------------------------------- geometry

    /**
     * The smallest rectangle of sites containing every SiDB and every defect. The corners are the north-western and
     * south-eastern site; an empty layout yields `{(0,0,0), (0,0,0)}`.
     *
     * @return North-western and south-eastern corner.
     */
    [[nodiscard]] std::pair<lattice_site, lattice_site> bounding_box() const noexcept
    {
        if (dot_sites.empty() && surface_defects.empty())
        {
            return {};
        }

        auto min_x = std::numeric_limits<int32_t>::max(), max_x = std::numeric_limits<int32_t>::min();
        auto min_row = std::numeric_limits<int64_t>::max(), max_row = std::numeric_limits<int64_t>::min();

        const auto extend = [&](const lattice_site& s) noexcept
        {
            min_x   = std::min(min_x, s.x);
            max_x   = std::max(max_x, s.x);
            min_row = std::min(min_row, row_of(s));
            max_row = std::max(max_row, row_of(s));
        };

        std::ranges::for_each(dot_sites, extend);
        std::ranges::for_each(surface_defects, [&](const auto& sd) { extend(sd.first); });

        return {site_at_row(min_x, min_row), site_at_row(max_x, max_row)};
    }
    /**
     * Compares two layouts for equality: same lattice, name, SiDBs, and defects.
     *
     * @param other Right-hand side layout.
     * @return `true` iff both layouts are identical.
     */
    [[nodiscard]] bool operator==(const layout& other) const noexcept = default;

  private:
    /**
     * The lattice of the surface.
     */
    lattice surface_lattice{lattice::si_100_2x1()};
    /**
     * Layout name.
     */
    std::string layout_name{};
    /**
     * SiDB sites in raster order.
     */
    std::vector<lattice_site> dot_sites{};
    /**
     * Dot tag of the SiDB at the same index in `dot_sites`.
     */
    std::vector<dot_tag> dot_tags{};
    /**
     * Defects with their sites in raster order.
     */
    std::vector<std::pair<lattice_site, model::defect>> surface_defects{};
    /**
     * Applies `fn` to every element of `range`, passing the index too if `fn` takes it, and stopping early if `fn`
     * returns `false`.
     */
    template <typename Range, typename Fn>
    // NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward): each call reuses the callback as an lvalue.
    static void for_each_site(const Range& range, Fn&& fn)
    {
        /** @brief Index of the next element in raster order. */
        std::size_t next_index{};

        for (const auto& e : range)
        {
            /** @brief Index of this element, read-only for the callback. */
            const auto i = next_index++;
            if constexpr (requires { fn(e, i); })
            {
                if constexpr (std::is_same_v<decltype(fn(e, i)), bool>)
                {
                    if (!fn(e, i))
                    {
                        return;
                    }
                }
                else
                {
                    fn(e, i);
                }
            }
            else
            {
                if constexpr (std::is_same_v<decltype(fn(e)), bool>)
                {
                    if (!fn(e))
                    {
                        return;
                    }
                }
                else
                {
                    fn(e);
                }
            }
        }
    }
    /**
     * Counts the defects satisfying a predicate.
     */
    template <typename Pred>
    [[nodiscard]] uint64_t count_defects(Pred&& pred) const noexcept
    {
        return static_cast<uint64_t>(std::ranges::count_if(surface_defects, std::forward<Pred>(pred),
                                                           &std::pair<lattice_site, model::defect>::second));
    }
};

}  // namespace fiction::sidb

namespace std
{
/**
 * Hash for SiDB layouts, over the SiDBs and their dot tags.
 */
template <>
struct hash<fiction::sidb::layout>
{
    /**
     * @param lyt Layout to hash.
     * @return Hash of the SiDB sites and dot tags.
     */
    std::size_t operator()(const fiction::sidb::layout& lyt) const noexcept
    {
        std::size_t h = lyt.num_dots();

        lyt.foreach_dot(
            [&h, &lyt](const auto& s)
            {
                h ^= std::hash<fiction::sidb::lattice_site>{}(s) + 0x9e3779b97f4a7c15ULL + (h << 6u) + (h >> 2u);
                h ^= static_cast<std::size_t>(lyt.get_dot_tag(s));
            });

        return h;
    }
};
}  // namespace std
