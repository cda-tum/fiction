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
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#pragma once

#include "fiction/utils/stl/hash.hpp"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <utility>

namespace fiction::sidb::model
{

/**
 * Specifies the types of fabrication defects that can occur on the H-Si(100) 2x1 surface according to \"Atomic defect
 * classification of the H–Si(100) surface through multi-mode scanning probe microscopy\" by Jeremiah Croshaw, Thomas
 * Dienel, Taleana Huff, and Robert Wolkow in Journal of Nanotechnology in 2020.
 */
enum class defect_type : uint8_t
{
    /**
     * Defect-free H-Si.
     */
    NONE,
    /**
     * A stray dangling bond.
     */
    DB,
    /**
     * A missing silicon atom.
     */
    SI_VACANCY,
    /**
     * Double hydrogen passivation.
     */
    SINGLE_DIHYDRIDE,
    /**
     * A missing bond between dimers that leads to two double hydrogen passivations.
     */
    DIHYDRIDE_PAIR,
    /**
     * A collection of dihydride pairs.
     */
    ONE_BY_ONE,
    /**
     * A collection of 1 by 1's.
     */
    THREE_BY_ONE,
    /**
     * An oxidized dimer.
     */
    SILOXANE,
    /**
     * A raised silicon dimer.
     */
    RAISED_SI,
    /**
     * The dimer is missing altogether.
     */
    MISSING_DIMER,
    /**
     * A collection of missing dimers.
     */
    ETCH_PIT,
    /**
     * A step edge, which is a break in the surface reconstruction.
     */
    STEP_EDGE,
    /**
     * Residual material.
     */
    GUNK,
    /**
     * Ionized arsenic atom as mentioned in \"Electrostatic landscape of a Hydrogen-terminated Silicon Surface Probed by
     * a Moveable Quantum Dot\" by T. R. Huff, T. Dienel, M. Rashidi, R. Achal, L. Livadaru, J. Croshaw, and R. A.
     * Wolkow in ACS Nano in 2019.
     */
    ARSENIC,
    /**
     * Unknown defect.
     */
    UNKNOWN
};
/**
 * In accordance with the paper mentioned above, the `defect` struct is used to represent a specific defect on the
 * H-Si(100) 2x1 surface that has a charge as well as relative permittivity (`epsilon_r`) and Thomas-Fermi screening
 * distance (`lambda_tf`) values associated to it.
 *
 * See \"SiQAD: A Design and Simulation Tool for Atomic Silicon Quantum Dot Circuits\" by S. S. H. Ng, J. Retallick, H.
 * N. Chiu, R. Lupoiu, L. Livadaru, T. Huff, M. Rashidi, W. Vine, T. Dienel, R. A. Wolkow, and K. Walus in IEEE
 * Transactions on Nanotechnology for more details on these values.
 */
struct defect
{
    /**
     * Creates a defect independently of its location on the surface.
     *
     * @param defect_type Kind of defect, defaulting to `defect_type::UNKNOWN`.
     * @param electric_charge Signed number of elementary charges, defaulting to zero.
     * @param relative_permittivity Dimensionless relative permittivity, defaulting to zero.
     * @param screening_distance Thomas-Fermi screening length in nm, defaulting to zero.
     * @pre Both the relative permittivity and screening distance must be nonnegative. NaN violates this precondition.
     */
    constexpr explicit defect(const defect_type defect_type = defect_type::UNKNOWN, const int64_t electric_charge = 0,
                              const double relative_permittivity = 0.0, const double screening_distance = 0.0) noexcept
            :
            type{defect_type},
            charge{electric_charge},
            epsilon_r{relative_permittivity},
            lambda_tf{screening_distance}
    {
        assert((epsilon_r >= 0) && "epsilon_r has to be >= 0.0");
        assert((lambda_tf >= 0.0) && "lambda_tf has to be >= 0.0 nanometer");
    }
    /**
     * Type of defect.
     */
    defect_type type;
    /**
     * Electrical charge in units of the elementary charge e (e.g., 1 ^= 1*e, -2 ^= -2*e).
     */
    int64_t charge;
    /**
     * Electric permittivity (unitless).
     */
    double epsilon_r;
    /**
     * Thomas-Fermi screening distance in nm.
     */
    double lambda_tf;
    /**
     * This operator compares two `defect` instances for equality. It checks if the `type`, `charge`,
     * `epsilon_r`, and `lambda_tf` members of the two instances are equal.
     *
     * @param rhs `defect` instance to compare against.
     */
    constexpr bool operator==(const defect& rhs) const noexcept = default;
};

/**
 * Checks whether the larger spacing for charged defects applies. Any nonzero charge qualifies, as do
 * `DB`, `SI_VACANCY`, and `ARSENIC` even at zero charge.
 *
 * @param defect Defect to check.
 * @return `true` if `defect` requires charged-defect spacing.
 */
[[nodiscard]] static constexpr bool is_charged_defect_type(const defect& defect) noexcept
{
    return defect.charge != 0 || defect.type == defect_type::DB || defect.type == defect_type::SI_VACANCY ||
           defect.type == defect_type::ARSENIC;
}
/**
 * Checks whether the given defect type is not a charged one. Neutral defects are to be avoided as well, but not by such
 * a large distance. Even though the `NONE` defect type is technically neutral, it is not a defect per se which is why
 * this function returns false on the `NONE` defect input.
 *
 * @param defect Defect to check.
 * @return `true` if the type is not `NONE` and `is_charged_defect_type` returns `false`.
 */
[[nodiscard]] static constexpr bool is_neutral_defect_type(const defect& defect) noexcept
{
    return defect.type != defect_type::NONE && !is_charged_defect_type(defect);
}
/**
 * Checks whether the given defect has a positive charge value assigned to it. This function is irrespective of the
 * associated defect type.
 *
 * @param defect Defect to check.
 * @return `true` iff `defect` has a positive charge value.
 */
[[nodiscard]] static constexpr bool is_positively_charged_defect(const defect& defect) noexcept
{
    return defect.charge > 0;
}
/**
 * Checks whether the given defect has a negative charge value assigned to it. This function is irrespective of the
 * associated defect type.
 *
 * @param defect Defect to check.
 * @return `true` iff `defect` has a negative charge value.
 */
[[nodiscard]] static constexpr bool is_negatively_charged_defect(const defect& defect) noexcept
{
    return defect.charge < 0;
}
/**
 * Checks whether the given defect has a neutral charge value, i.e., `0`, assigned to it. This function is irrespective
 * of the associated defect type.
 *
 * @param defect Defect to check.
 * @return `true` iff `defect` has a neutral charge value.
 */
[[nodiscard]] static constexpr bool is_neutrally_charged_defect(const defect& defect) noexcept
{
    return defect.charge == 0;
}
/**
 * Default horizontal extent of a charged defect in unit cells along the first lattice vector.
 */
inline constexpr const uint16_t CHARGED_DEFECT_HORIZONTAL_SPACING = 26u;
/**
 * Default vertical extent of a charged defect in unit cells along the second lattice vector.
 */
inline constexpr const uint16_t CHARGED_DEFECT_VERTICAL_SPACING = 13u;
/**
 * Default horizontal extent of a neutral defect in unit cells along the first lattice vector.
 */
inline constexpr const uint16_t NEUTRAL_DEFECT_HORIZONTAL_SPACING = 1u;
/**
 * Default vertical extent of a neutral defect in unit cells along the second lattice vector.
 */
inline constexpr const uint16_t NEUTRAL_DEFECT_VERTICAL_SPACING = 0u;
/**
 * Returns the horizontal and vertical extents of the influence rectangle on either side of the defect.
 * Count unit cells along the two lattice vectors, keeping the basis index fixed.
 *
 * @param defect Defect type to evaluate.
 * @param charged_defect_spacing_overwrite Override the default influence distance of charged atomic defects on SiDBs
 * with an optional pair of horizontal and vertical distances.
 * @param neutral_defect_spacing_overwrite Override the default influence distance of neutral atomic defects on SiDBs
 * with an optional pair of horizontal and vertical distances.
 * @return The horizontal and vertical extents in unit cells, or `{0, 0}` for type `NONE` with zero charge.
 */
[[nodiscard]] static constexpr std::pair<uint16_t, uint16_t> defect_extent(
    const defect&                                       defect,
    const std::optional<std::pair<uint16_t, uint16_t>>& charged_defect_spacing_overwrite = std::nullopt,
    const std::optional<std::pair<uint16_t, uint16_t>>& neutral_defect_spacing_overwrite = std::nullopt) noexcept
{
    if (is_charged_defect_type(defect))
    {
        if (charged_defect_spacing_overwrite.has_value())
        {
            return *charged_defect_spacing_overwrite;
        }
        return {CHARGED_DEFECT_HORIZONTAL_SPACING, CHARGED_DEFECT_VERTICAL_SPACING};
    }
    if (is_neutral_defect_type(defect))
    {
        if (neutral_defect_spacing_overwrite.has_value())
        {
            return *neutral_defect_spacing_overwrite;
        }
        return {NEUTRAL_DEFECT_HORIZONTAL_SPACING, NEUTRAL_DEFECT_VERTICAL_SPACING};
    }

    return {};
}

}  // namespace fiction::sidb::model
namespace std
{

/**
 * @brief Provides a hash implementation for `fiction::defect`.
 */
template <>
struct hash<fiction::sidb::model::defect>
{
    /**
     * @brief Computes the hash value of a given SiDB defect.
     *
     * Every member that `fiction::defect`'s equality operator compares contributes to the hash value.
     *
     * @param defect Defect to hash.
     * @return Hash value of `defect`.
     */
    std::size_t operator()(const fiction::sidb::model::defect& defect) const noexcept
    {
        std::size_t h{0};
        fiction::utils::stl::hash_combine(h, defect.type, defect.charge, defect.epsilon_r, defect.lambda_tf);

        return h;
    }
};

}  // namespace std
