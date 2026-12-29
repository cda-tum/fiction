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
 * @brief Writer for SiDB layouts in the SQD format used by SiQAD.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 */

#pragma once

#include "fiction/technology/sidb/lattice.hpp"
#include "fiction/technology/sidb/layout.hpp"
#include "fiction/technology/sidb/model/defect.hpp"
#include "fiction/utils/atomic_write.hpp"
#include "fiction/utils/progress.hpp"
#include "fiction/utils/stl/stl_utils.hpp"
#include "fiction/utils/version_info.hpp"

#include <fmt/chrono.h>
#include <fmt/format.h>
#include <fmt/ranges.h>
#include <tinyxml2.h>

#include <cassert>
#include <cmath>
#include <ctime>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace fiction::sidb::io
{

namespace detail
{

namespace siqad
{

inline constexpr const char* SQD_HEADER    = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
inline constexpr const char* OPEN_SIQAD    = "<siqad>\n";
inline constexpr const char* CLOSE_SIQAD   = "</siqad>\n";
inline constexpr const char* PROGRAM_BLOCK = "    <program>\n"
                                             "        <file_purpose>{}</file_purpose>\n"
                                             "        <created_by>{}</created_by>\n"
                                             "        <available_at>{}</available_at>\n"
                                             "        <date>{}</date>\n"
                                             "    </program>\n";

inline constexpr const char* LAYERS_BLOCK                = "    <layers>\n{}"
                                                           "    </layers>\n";
inline constexpr const char* LATTICE_LAYER_DEFINITION    = "        <layer_prop>\n"
                                                           "            <name>Lattice</name>\n"
                                                           "            <type>Lattice</type>\n"
                                                           "            <role>Design</role>\n"
                                                           "            <zoffset>0</zoffset>\n"
                                                           "            <zheight>0</zheight>\n"
                                                           "            <visible>1</visible>\n"
                                                           "            <active>0</active>\n"
                                                           "            <lat_vec>\n"
                                                           "                <name>{}</name>\n"
                                                           "                <a1 x=\"{}\" y=\"{}\"/>\n"
                                                           "                <a2 x=\"{}\" y=\"{}\"/>\n"
                                                           "                <N>2</N>\n"
                                                           "                <b1 x=\"{}\" y=\"{}\"/>\n"
                                                           "                <b2 x=\"{}\" y=\"{}\"/>\n"
                                                           "            </lat_vec>\n"
                                                           "        </layer_prop>\n";
inline constexpr const char* SCREENSHOT_LAYER_DEFINITION = "        <layer_prop>\n"
                                                           "            <name>Screenshot Overlay</name>\n"
                                                           "            <type>Misc</type>\n"
                                                           "            <role>Overlay</role>\n"
                                                           "            <zoffset>0</zoffset>\n"
                                                           "            <zheight>0</zheight>\n"
                                                           "            <visible>0</visible>\n"
                                                           "            <active>0</active>\n"
                                                           "        </layer_prop>\n";
inline constexpr const char* SURFACE_LAYER_DEFINITION    = "        <layer_prop>\n"
                                                           "            <name>Surface</name>\n"
                                                           "            <type>DB</type>\n"
                                                           "            <role>Design</role>\n"
                                                           "            <zoffset>0</zoffset>\n"
                                                           "            <zheight>0</zheight>\n"
                                                           "            <visible>1</visible>\n"
                                                           "            <active>0</active>\n"
                                                           "        </layer_prop>\n";
inline constexpr const char* ELECTRODE_LAYER_DEFINITION  = "        <layer_prop>\n"
                                                           "            <name>Metal</name>\n"
                                                           "            <type>Electrode</type>\n"
                                                           "            <role>Design</role>\n"
                                                           "            <zoffset>1000</zoffset>\n"
                                                           "            <zheight>100</zheight>\n"
                                                           "            <visible>1</visible>\n"
                                                           "            <active>0</active>\n"
                                                           "        </layer_prop>\n";
inline constexpr const char* DEFECT_LAYER_DEFINITION     = "        <layer_prop>\n"
                                                           "            <name>Defects</name>\n"
                                                           "            <type>Defects</type>\n"
                                                           "            <zoffset>0</zoffset>\n"
                                                           "            <zheight>0</zheight>\n"
                                                           "            <visible>1</visible>\n"
                                                           "            <active>0</active>\n"
                                                           "        </layer_prop>\n";

inline constexpr const char* OPEN_DESIGN         = "    <design>\n";
inline constexpr const char* LATTICE_LAYER       = "        <layer type=\"Lattice\"/>\n";
inline constexpr const char* MISC_LAYER          = "        <layer type=\"Misc\"/>\n";
inline constexpr const char* OPEN_DB_LAYER       = "        <layer type=\"DB\">\n";
inline constexpr const char* CLOSE_DB_LAYER      = "        </layer>\n";
inline constexpr const char* ELECTRODE_LAYER     = "        <layer type=\"Electrode\"/>\n";
inline constexpr const char* OPEN_DEFECTS_LAYER  = "        <layer type=\"Defects\">\n";
inline constexpr const char* CLOSE_DEFECTS_LAYER = "        </layer>\n";
inline constexpr const char* CLOSE_DESIGN        = "    </design>\n";

inline constexpr const char* LATTICE_COORDINATE = R"(<latcoord n="{}" m="{}" l="{}"/>)";
inline constexpr const char* DOT_TYPE           = R"(<type>{}</type>)";

inline constexpr const char* DBDOT_BLOCK = "            <dbdot>\n"
                                           "                <layer_id>2</layer_id>\n"
                                           "                {}\n"  // lattice coordinates
                                           "                {}\n"  // dot type
                                           "                <color>{}</color>\n"
                                           "            </dbdot>\n";

inline constexpr const char* DEFECT_BLOCK = "            <defect>\n"
                                            "                <layer_id>5</layer_id>\n"
                                            "                <incl_coords>\n"
                                            "                    {}\n"
                                            "                </incl_coords>\n{}"
                                            "                <property_map>\n"
                                            "                    <type_label>\n"
                                            "                        <val>{}</val>\n"
                                            "                    </type_label>\n"
                                            "                </property_map>\n"
                                            "            </defect>\n";

inline constexpr const char* COULOMB = "                <coulomb charge=\"{}\" eps_r=\"{}\" lambda_tf=\"{}\"/>\n";

// color format is Alpha RBG
inline constexpr const char* NORMAL_COLOR = "#ffc8c8c8";

// maps defect types to their respective string representation
inline const std::unordered_map<sidb::model::defect_type, const char*> defect_type_to_name{
    {{sidb::model::defect_type::NONE, "H-Si"},
     {sidb::model::defect_type::DB, "DB"},
     {sidb::model::defect_type::SI_VACANCY, "Vacancy"},
     {sidb::model::defect_type::SINGLE_DIHYDRIDE, "Single_Dihydride"},
     {sidb::model::defect_type::DIHYDRIDE_PAIR, "Dihydride"},
     {sidb::model::defect_type::ONE_BY_ONE, "1By1"},
     {sidb::model::defect_type::THREE_BY_ONE, "3By1"},
     {sidb::model::defect_type::SILOXANE, "Siloxane"},
     {sidb::model::defect_type::RAISED_SI, "Raised_Silicon"},
     {sidb::model::defect_type::MISSING_DIMER, "Missing_Dimer"},
     {sidb::model::defect_type::ETCH_PIT, "Etch_Pit"},
     {sidb::model::defect_type::STEP_EDGE, "Step_Edge"},
     {sidb::model::defect_type::GUNK, "Gunk"},
     {sidb::model::defect_type::UNKNOWN, "Unknown"}}};

}  // namespace siqad

/**
 * Writes an `sidb::layout` as an SQD file: the layout's lattice as the lattice layer, every SiDB as a `<dbdot>` at
 * its `(n, m, l)` lattice coordinate, and every surface defect as a `<defect>`.
 */
class sqd_writer
{
  public:
    /**
     * Creates an SQD writer for a lattice layout.
     *
     * @param src Layout to write.
     * @param s Output stream.
     * @param callback Receives completed dot and defect records.
     */
    sqd_writer(const layout& src, std::ostream& s, utils::progress_callback callback = {}) :
            lyt{src},
            os{s},
            on_progress{std::move(callback)}
    {}

    /**
     * Writes the layout with XML-escaped lattice text.
     * @throws std::invalid_argument If a lattice component is non-finite or a charged-defect material parameter is
     * non-finite or negative.
     */
    void run()
    {
        /** @brief Geometry serialized into the lattice layer. */
        const auto& lat = lyt.get_lattice();
        for (const auto& [x, y] : {lat.a1, lat.a2, lat.basis[0], lat.basis[1]})
        {
            if (!std::isfinite(x) || !std::isfinite(y))
            {
                throw std::invalid_argument("SQD lattice geometry must be finite");
            }
        }
        lyt.foreach_defect(
            [](const auto& entry)
            {
                /** @brief Defect whose Coulomb parameters are serialized when charged. */
                const auto& d = entry.second;
                if (sidb::model::is_charged_defect_type(d) &&
                    (!std::isfinite(d.epsilon_r) || !std::isfinite(d.lambda_tf) || d.epsilon_r < 0.0 ||
                     d.lambda_tf < 0.0))
                {
                    throw std::invalid_argument(
                        "SQD charged-defect material parameters must be finite and nonnegative");
                }
            });

        std::stringstream header{}, design{};

        header << siqad::SQD_HEADER << siqad::OPEN_SIQAD;

        const auto current_time = std::time(nullptr);
        const auto time_str = fmt::format("{:%Y-%m-%d %H:%M:%S}", fiction::utils::stl::safe_localtime(current_time));

        header << fmt::format(siqad::PROGRAM_BLOCK, "layout simulation", FICTION_VERSION, FICTION_REPO, time_str);

        tinyxml2::XMLPrinter lattice_name{};
        lattice_name.PushText(lyt.get_lattice().name.c_str());
        const auto lattice_layer =
            fmt::format(siqad::LATTICE_LAYER_DEFINITION, lattice_name.CStr(), lyt.get_lattice().a1.first,
                        lyt.get_lattice().a1.second, lyt.get_lattice().a2.first, lyt.get_lattice().a2.second,
                        lyt.get_lattice().basis[0].first, lyt.get_lattice().basis[0].second,
                        lyt.get_lattice().basis[1].first, lyt.get_lattice().basis[1].second);

        std::vector<const char*> active_layers{lattice_layer.c_str(), siqad::SCREENSHOT_LAYER_DEFINITION,
                                               siqad::SURFACE_LAYER_DEFINITION, siqad::ELECTRODE_LAYER_DEFINITION};

        if (lyt.num_defects() > 0)
        {
            active_layers.push_back(siqad::DEFECT_LAYER_DEFINITION);
        }

        design << fmt::format(siqad::LAYERS_BLOCK, fmt::join(active_layers, "")) << siqad::OPEN_DESIGN
               << siqad::LATTICE_LAYER << siqad::MISC_LAYER;

        design << siqad::OPEN_DB_LAYER;
        utils::progress_reporter progress{on_progress, "writing SiDBs and defects", lyt.num_dots() + lyt.num_defects()};
        lyt.foreach_dot(
            [this, &design, &progress](const auto& s)
            {
                write_db_dot(design, s);
                progress.advance();
            });
        design << siqad::CLOSE_DB_LAYER;

        if (lyt.num_defects() > 0)
        {
            design << siqad::OPEN_DEFECTS_LAYER;
            lyt.foreach_defect(
                [&design, &progress](const auto& sd)
                {
                    write_defect(design, sd.first, sd.second);
                    progress.advance();
                });
            design << siqad::CLOSE_DEFECTS_LAYER;
        }

        design << siqad::ELECTRODE_LAYER << siqad::CLOSE_DESIGN;

        os << header.str() << design.str() << siqad::CLOSE_SIQAD;
    }

  private:
    /**
     * Layout to write.
     */
    const layout& lyt;
    /**
     * Output stream.
     */
    std::ostream& os;
    /** @brief Receives serialization progress. */
    utils::progress_callback on_progress;

    /**
     * Appends a DB dot with its lattice coordinate and dot tag.
     *
     * @param design SQD design buffer.
     * @param s Site of the SiDB.
     */
    void write_db_dot(std::stringstream& design, const lattice_site& s) const
    {
        std::string type_str{};

        switch (lyt.get_dot_tag(s))
        {
            case dot_tag::INPUT:
            {
                type_str = fmt::format(siqad::DOT_TYPE, "input");
                break;
            }
            case dot_tag::OUTPUT:
            {
                type_str = fmt::format(siqad::DOT_TYPE, "output");
                break;
            }
            case dot_tag::LOGIC:
            {
                type_str = fmt::format(siqad::DOT_TYPE, "logic");
                break;
            }
            case dot_tag::NORMAL:
            case dot_tag::EMPTY:
            {
                break;
            }
        }

        design << fmt::format(siqad::DBDOT_BLOCK, fmt::format(siqad::LATTICE_COORDINATE, s.x, s.y, s.z), type_str,
                              siqad::NORMAL_COLOR);
    }
    /**
     * Appends a defect with its lattice coordinate and Coulomb parameters when charged.
     *
     * @param design SQD design buffer.
     * @param s Site of the defect.
     * @param d Defect to write.
     */
    static void write_defect(std::stringstream& design, const lattice_site& s, const sidb::model::defect& d)
    {
        const auto it = siqad::defect_type_to_name.find(d.type);

        design << fmt::format(siqad::DEFECT_BLOCK, fmt::format(siqad::LATTICE_COORDINATE, s.x, s.y, s.z),
                              sidb::model::is_charged_defect_type(d) ?
                                  fmt::format(siqad::COULOMB, d.charge, d.epsilon_r, d.lambda_tf) :
                                  "",
                              it == siqad::defect_type_to_name.cend() ? "Unknown" : it->second);
    }
};

}  // namespace detail

/**
 * Writes an SiDB layout to an SQD stream. Lattice vectors and basis offsets are in ångströms. SiDBs and surface
 * defects use `(n, m, l)` lattice coordinates. Only defects classified as charged by `model::is_charged_defect_type`
 * include Coulomb parameters.
 *
 * @param lyt Layout to write.
 * @param os Output stream to write into.
 * @param on_progress Receives completed dot and defect records. The callback must not modify the layout being
 * traversed.
 * @throws std::invalid_argument If a lattice component is non-finite or a charged-defect material parameter is
 * non-finite or negative; the stream remains unchanged.
 */
inline void write_sqd_layout(const layout& lyt, std::ostream& os, utils::progress_callback on_progress = {})
{
    detail::sqd_writer p{lyt, os, std::move(on_progress)};

    p.run();
}
/**
 * Writes an SiDB layout to an SQD file. See the stream overload for the file's content.
 *
 * @param lyt Layout to write.
 * @param filename File to write into.
 * @param on_progress Receives completed dot and defect records. The callback must not modify the layout being
 * traversed.
 * @throws std::invalid_argument If a lattice component is non-finite or a charged-defect material parameter is
 * non-finite or negative; the destination remains unchanged.
 * @throws std::ios_base::failure If creating, writing, closing, or replacing the output file fails.
 */
inline void write_sqd_layout(const layout& lyt, const std::string_view& filename,
                             utils::progress_callback on_progress = {})
{
    fiction::detail::atomic_write(filename, [&](std::ostream& os) { write_sqd_layout(lyt, os, on_progress); });
}

}  // namespace fiction::sidb::io
