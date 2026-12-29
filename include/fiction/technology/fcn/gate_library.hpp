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
 * @brief Base class every FCN gate library derives from, plus its two error types.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#pragma once

#include "fiction/technology/fcn/cell_ports.hpp"
#include "fiction/utils/stl/array_utils.hpp"
#include "fiction/utils/stl/hash.hpp"

#include <kitty/dynamic_truth_table.hpp>
#include <kitty/hash.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <exception>
#include <stdexcept>
#include <unordered_map>
#include <vector>

namespace fiction::fcn
{

/**
 * Exception to be thrown when a layout hosts a gate type that is not implemented in the applied gate library.
 *
 * @tparam CoordinateType Type of the layout coordinates.
 */
template <typename CoordinateType>
class unsupported_gate_type_exception : public std::exception
{
  public:
    /** @brief Records the coordinate of an unsupported gate. */
    explicit unsupported_gate_type_exception(const CoordinateType& c) noexcept : std::exception(), coord{c} {}

    /** @brief Returns the coordinate of the unsupported gate. */
    [[nodiscard]] CoordinateType where() const noexcept
    {
        return coord;
    }

  private:
    /**
     * Coordinate at which the unsupported gate type was found.
     */
    const CoordinateType coord;
};
/**
 * Exception to be thrown when a layout hosts a gate with an orientation that is unsupported by the applied gate
 * library.
 *
 * @tparam CoordinateType Type of the layout coordinates.
 * @tparam PortType Type of the library ports.
 */
template <typename CoordinateType, typename PortType>
class unsupported_gate_orientation_exception : public std::exception
{
  public:
    /**
     * @brief Records a gate coordinate and unsupported port orientation.
     * @throws std::bad_alloc If copying the ports cannot allocate storage.
     */
    unsupported_gate_orientation_exception(const CoordinateType& c, const port_list<PortType>& p) :
            std::exception(),
            coord{c},
            ports{p}
    {}
    /**
     * Coordinate at which the unsupported gate orientation was found.
     *
     * @return Coordinate.
     */
    [[nodiscard]] CoordinateType where() const noexcept
    {
        return coord;
    }
    /**
     * Ports of the unsupported gate orientation.
     *
     * @return Ports.
     * @throws std::bad_alloc If copying the ports cannot allocate storage.
     */
    [[nodiscard]] port_list<PortType> which_ports() const
    {
        return ports;
    }

  private:
    /**
     * Coordinate at which the unsupported gate orientation was found.
     */
    const CoordinateType coord;
    /**
     * Ports of the unsupported gate orientation.
     */
    const port_list<PortType> ports;
};

namespace detail
{
/**
 * Looks up a gate-library entry and throws when the key is absent.
 * @tparam Map Map type.
 * @param map Gate-library map.
 * @param key Key to find.
 * @return Mapped value.
 * @throws std::out_of_range If the key is absent.
 */
template <typename Map>
[[nodiscard]] const typename Map::mapped_type& checked_lookup(const Map& map, const typename Map::key_type& key)
{
    if (const auto it = map.find(key); it != map.end())
    {
        return it->second;
    }
    // parallel-hashmap may abort on a missing key under ClangCL even with exceptions enabled.
    throw std::out_of_range{"Gate-library key not found"};
}
}  // namespace detail

/**
 * Base class for various FCN libraries used to map gate-level layouts to cell-level ones. Any new gate library can
 * extend `gate_library` if it benefits from its features but does not have to. The only requirement is that it must
 * provide a public static set_up_gate function for each supported gate-layout geometry, for example:
 *
   \verbatim embed:rst
   .. code-block:: c++

      static gate set_up_gate(const fiction::layouts::cartesian_gate_layout& lyt,
                              const fiction::layouts::layout_base::coordinate& t)

   \endverbatim
 *
 * Additionally, a
 *
   \verbatim embed:rst
   .. code-block:: c++

      static void post_layout_optimization(Layout& lyt)
   \endverbatim
 *
 * can optionally be provided if some cleanup or optimization is necessary on the cell-level layout after each gate has
 * been mapped.
 *
 * Additionally, a
 *
   \verbatim embed:rst
   .. code-block:: c++

      static gate_functions get_functional_implementations()
   \endverbatim
 *
 * can optionally be provided to allow reverse access to the gate structures by functional implementation. This
 * interface is for example used to determine which gate types to blacklist on tiles in P&R algorithms by considering
 * gate implementation.
 *
 * Finally, a
 *
   \verbatim embed:rst
   .. code-block:: c++

      static gate_ports<PortType> get_gate_ports()
   \endverbatim
 *
 * can optionally be provided to allow reverse access to the gate ports given a gate implementation. This interface is
 * for example used in `sidb::surface_analysis` to determine which ports to blacklist.
 *
 * The library produces layouts of type `Layout`, e.g., `qca::layout` or `sidb::layout`, which `apply_gate_library`
 * returns. `Layout::cell_type` is the element type of the gates; it is an enumeration with an `EMPTY` enumerator.
 *
 * @tparam Layout Layout type that the library produces.
 * @tparam GateSizeX Tile size in x-dimension.
 * @tparam GateSizeY Tile size in y-dimension.
 */
template <typename Layout, uint16_t GateSizeX, uint16_t GateSizeY>
class gate_library
{
  public:
    /**
     * Layout type that the library produces.
     */
    using layout = Layout;
    /**
     * Element type of the gates.
     */
    using cell_type = typename Layout::cell_type;

    /**
     * A `cell_list` is an array of size `GateSizeX` \f$\times\f$ `GateSizeY` of type `T`.
     */
    template <typename T>
    using cell_list = std::array<std::array<T, GateSizeX>, GateSizeY>;
    /**
     * Each gate is thus a `cell_list` of the cell types of `Layout`.
     */
    using gate = cell_list<cell_type>;
    /**
     * Maps truth tables to respective FCN gate implementations.
     */
    using gate_functions =
        std::unordered_map<kitty::dynamic_truth_table, std::vector<gate>, kitty::hash<kitty::dynamic_truth_table>>;
    /**
     * Maps FCN gate implementations to respective port lists indicating their possible orientations.
     */
    template <typename PortType>
    using gate_ports = std::unordered_map<gate, std::vector<port_list<PortType>>, utils::stl::hash<gate>>;
    /**
     * Gate libraries should not be instantiated but used as static objects.
     */
    explicit gate_library() = delete;
    /**
     * Converts a `cell_list` of type `T` to a `gate` at compile time. This function allows to conveniently
     * specify `gate` instances in a semi-readable way in code. For examples usages see `qca_one_library.hpp`.
     *
     * @tparam T Element type of given `cell_list`.
     * @param c Cell list to convert.
     * @return An `gate` created from the representation provided in `c`.
     */
    template <typename T>
    static constexpr gate cell_list_to_gate(const cell_list<T>& c) noexcept
    {
        return fiction::utils::stl::convert_array_of_arrays<cell_type, T, GateSizeY, GateSizeX>(c);
    }
    /**
     * Rotates the given `gate` by 90° clockwise at compile time.
     *
     * @param g `gate` to rotate.
     * @return Rotated gate with `GateSizeY` columns and `GateSizeX` rows.
     */
    static constexpr auto rotate_90(const gate& g) noexcept
    {
        return transpose(reverse_rows(g));
    }
    /**
     * Rotates the given `gate` by 180° at compile time.
     *
     * @param g `gate` to rotate.
     * @return Rotated `gate`.
     */
    static constexpr gate rotate_180(const gate& g) noexcept
    {
        return reverse_columns(reverse_rows(g));
    }
    /**
     * Rotates the given `gate` by 270° clockwise at compile time.
     *
     * @param g `gate` to rotate.
     * @return Rotated gate with `GateSizeY` columns and `GateSizeX` rows.
     */
    static constexpr auto rotate_270(const gate& g) noexcept
    {
        return transpose(reverse_columns(g));
    }
    /**
     * Merges multiple `gate`s into one at compile time. This is intended to be used for wires. Unexpected behavior
     * can be caused, if more than one `gate` has a cell at the same position.
     *
     * @param gates Vector of gates to be merged.
     * @return Merged `gate`.
     */
    static constexpr gate merge(const std::vector<gate>& gates) noexcept
    {
        auto merged = EMPTY_GATE;

        for (auto y = 0ul; y < GateSizeY; ++y)
        {
            for (auto x = 0ul; x < GateSizeX; ++x)
            {
                for (const auto& g : gates)
                {
                    if (g[y][x] != cell_type::EMPTY)
                    {
                        merged[y][x] = g[y][x];
                    }
                }
            }
        }

        return merged;
    }
    /**
     * Replaces the cell of `gate` `g` at port `p` by the given cell type at compile time, e.g., to mark it as input or
     * output.
     *
     * @param g Gate to mark.
     * @param p Port specifying which cell to replace.
     * @param mark Cell type to place at `p`.
     * @return Marked `gate`.
     * @throws std::out_of_range If the port lies outside the gate.
     */
    template <typename Port>
    static constexpr gate mark_cell(const gate& g, const Port& p, const cell_type mark)
    {
        auto marked_gate = g;

        marked_gate.at(p.y).at(p.x) = mark;

        return marked_gate;
    }
    /**
     * Returns horizontal size of gate blocks.
     *
     * @return `GateSizeX`.
     */
    [[nodiscard]] static constexpr uint16_t gate_x_size() noexcept
    {
        return GateSizeX;
    }
    /**
     * Returns vertical size of gate blocks.
     *
     * @return `GateSizeY`.
     */
    [[nodiscard]] static constexpr uint16_t gate_y_size() noexcept
    {
        return GateSizeY;
    }

  protected:
    /**
     * Transposes the given `gate` at compile time.
     *
     * @param g `gate` to transpose.
     * @return Transposed gate with `GateSizeY` columns and `GateSizeX` rows.
     */
    static constexpr auto transpose(const gate& g) noexcept
    {
        std::array<std::array<cell_type, GateSizeY>, GateSizeX> transposed{};

        for (auto x = 0ul; x < GateSizeX; ++x)
        {
            for (auto y = 0ul; y < GateSizeY; ++y)
            {
                transposed[x][y] = g[y][x];
            }
        }

        return transposed;
    }
    /**
     * Reverses the columns of the given `gate` at compile time.
     *
     * @param g `gate` whose columns are to be reversed.
     * @return `gate` with reversed columns.
     */
    static constexpr gate reverse_columns(const gate& g) noexcept
    {
        gate rev_cols = g;

        std::ranges::for_each(rev_cols, [](auto& i) { std::ranges::reverse(i); });

        return rev_cols;
    }
    /**
     * Reverses the rows of the given `gate` at compile time.
     *
     * @param g `gate` whose rows are to be reversed.
     * @return `gate` with reversed rows.
     */
    static constexpr gate reverse_rows(const gate& g) noexcept
    {
        gate rev_rows{g};

        std::ranges::reverse(rev_rows);

        return rev_rows;
    }
    /**
     * Single empty gate of the given tile size.
     */
    static constexpr const gate EMPTY_GATE =
        fiction::utils::stl::create_array<GateSizeY>(fiction::utils::stl::create_array<GateSizeX>(cell_type::EMPTY));
};

}  // namespace fiction::fcn
