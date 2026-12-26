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
 * @brief Reader for SiDB layouts in the SQD format used by SiQAD.
 * @author Marcel Walter (marcelwa)
 * @author Jan Drewniok (Drewniok)
 * @author Willem Lambooy (wlambooy)
 */

#pragma once

#include "fiction/technology/sidb/lattice.hpp"
#include "fiction/technology/sidb/layout.hpp"
#include "fiction/technology/sidb/model/defect.hpp"
#include "fiction/utils/open_input_file.hpp"

#include <tinyxml2.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <ios>
#include <istream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace fiction::sidb::io
{

/**
 * Exception thrown when an error occurs during parsing of an SQD file.
 */
class sqd_parsing_error : public std::runtime_error
{
  public:
    /**
     * Constructs a `sqd_parsing_error` with the given error message.
     *
     * @param msg Error message.
     */
    explicit sqd_parsing_error(const std::string_view& msg) : std::runtime_error(std::string{msg}) {}
};

namespace detail
{

/**
 * Parses a finite SQD number without trailing non-whitespace characters.
 *
 * @param text Numeric XML text or attribute.
 * @return The parsed number.
 * @throws sqd_parsing_error if the number is missing, non-finite, or has trailing characters.
 * @throws std::invalid_argument if the text is not numeric.
 * @throws std::out_of_range if the number exceeds the range of a double.
 */
[[nodiscard]] inline double parse_sqd_number(const char* text)
{
    if (text == nullptr)
    {
        throw sqd_parsing_error("Error parsing SQD file: missing SQD number");
    }
    const std::string number{text};
    std::size_t       consumed{};
    const auto        value = std::stod(number, &consumed);
    if (!std::isfinite(value) || number.find_first_not_of(" \t\r\n", consumed) != std::string::npos)
    {
        throw sqd_parsing_error("Error parsing SQD file: invalid SQD number");
    }
    return value;
}
/**
 * Parses an integer without trailing non-whitespace characters.
 *
 * @param text Numeric XML attribute.
 * @return The parsed integer.
 * @throws sqd_parsing_error if the number has trailing characters.
 * @throws std::invalid_argument if the text is not an integer.
 * @throws std::out_of_range if the integer exceeds the int64_t range.
 */
[[nodiscard]] inline int64_t parse_sqd_integer(const char* text)
{
    const std::string number{text};
    std::size_t       consumed{};
    const auto        value = std::stoll(number, &consumed);
    if (number.find_first_not_of(" \t\r\n", consumed) != std::string::npos)
    {
        throw sqd_parsing_error("Error parsing SQD file: invalid integer");
    }
    return value;
}

/**
 * Parses the `<type>` element of a `<dbdot>`; a missing element means a normal SiDB.
 *
 * @param tag_element The element, or `nullptr`.
 * @return The dot tag.
 */
inline sidb::dot_tag parse_dot_tag(const tinyxml2::XMLElement* tag_element)
{
    // if no dot type is given, assume normal dot
    if (tag_element == nullptr)
    {
        return sidb::dot_tag::NORMAL;
    }

    const auto* const type = tag_element->GetText();

    if (type == nullptr)
    {
        throw sqd_parsing_error("Error parsing SQD file: no text in element 'type'");
    }

    if (std::string{type} == "input")
    {
        return sidb::dot_tag::INPUT;
    }
    if (std::string{type} == "output")
    {
        return sidb::dot_tag::OUTPUT;
    }
    if (std::string{type} == "normal")
    {
        return sidb::dot_tag::NORMAL;
    }
    if (std::string{type} == "logic")
    {
        return sidb::dot_tag::LOGIC;
    }

    throw sqd_parsing_error("Error parsing SQD file: invalid dot type");
}
/**
 * Maps SiQAD's defect labels to defect types; unknown labels yield `defect_type::UNKNOWN`.
 *
 * @param label The label text.
 * @return The defect type.
 * @throws sqd_parsing_error if the label has no text.
 */
[[nodiscard]] inline sidb::model::defect_type parse_defect_label(const char* label)
{
    if (label == nullptr)
    {
        throw sqd_parsing_error("Error parsing SQD file: no text in defect label");
    }

    // maps defect names to their respective types
    static const std::unordered_map<std::string, sidb::model::defect_type> defect_name_to_type{
        {{"h-si", sidb::model::defect_type::NONE},
         {"db", sidb::model::defect_type::DB},
         {"vacancy", sidb::model::defect_type::SI_VACANCY},
         {"single_dihydride", sidb::model::defect_type::SINGLE_DIHYDRIDE},
         {"dihydride", sidb::model::defect_type::DIHYDRIDE_PAIR},
         {"1by1", sidb::model::defect_type::ONE_BY_ONE},
         {"3by1", sidb::model::defect_type::THREE_BY_ONE},
         {"siloxane", sidb::model::defect_type::SILOXANE},
         {"raised_silicon", sidb::model::defect_type::RAISED_SI},
         {"missing_dimer", sidb::model::defect_type::MISSING_DIMER},
         {"etch_pit", sidb::model::defect_type::ETCH_PIT},
         {"step_edge", sidb::model::defect_type::STEP_EDGE},
         {"gunk", sidb::model::defect_type::GUNK},
         {"unknown", sidb::model::defect_type::UNKNOWN}}};

    std::string name{label};
    std::ranges::transform(name, name.begin(),
                           [](const unsigned char c) { return static_cast<char>(std::tolower(c)); });

    const auto it = defect_name_to_type.find(name);
    return it == defect_name_to_type.cend() ? sidb::model::defect_type::UNKNOWN : it->second;
}

/**
 * Reads an SQD file into an `sidb::layout`. The file's lattice definition selects the lattice; SiDBs and surface
 * defects are placed at the `(n, m, l)` lattice coordinates the file names.
 */
class sqd_reader
{
  public:
    /**
     * Creates an SQD reader.
     *
     * @param s Input stream.
     */
    explicit sqd_reader(std::istream& s) : is{s} {}

    /**
     * Parses the stream and reports malformed numeric attributes as SQD parsing errors.
     *
     * @param name Layout name.
     * @return The parsed layout.
     * @throws sqd_parsing_error if the SQD input is malformed.
     */
    layout run(const std::string_view& name)
    try
    {
        /** @brief Layout being parsed. */
        layout lyt{};
        lyt.set_layout_name(std::string{name});

        // tinyXML2 does not support std::istream, so we have to read the whole file into a string first
        std::stringstream buffer{};
        buffer << is.rdbuf();
        const std::string sqd_content{std::move(buffer).str()};

        if (sqd_content.find('\0') != std::string::npos)
        {
            throw sqd_parsing_error("Error parsing SQD file: embedded NUL byte");
        }

        tinyxml2::XMLDocument xml_document{};
        xml_document.Parse(sqd_content.c_str());

        if (xml_document.ErrorID() != 0)
        {
            throw sqd_parsing_error("Error parsing SQD file: " + std::string(xml_document.ErrorName()));
        }

        const auto* const siqad_root = xml_document.FirstChildElement("siqad");

        if (siqad_root == nullptr)
        {
            throw sqd_parsing_error("Error parsing SQD file: no root element 'siqad'");
        }

        if (xml_document.RootElement() != siqad_root || siqad_root->NextSiblingElement() != nullptr)
        {
            throw sqd_parsing_error("Error parsing SQD file: multiple root elements");
        }

        for (const auto* node = xml_document.FirstChild(); node != nullptr; node = node->NextSibling())
        {
            if (node->ToText() != nullptr)
            {
                throw sqd_parsing_error("Error parsing SQD file: text outside root element");
            }
        }

        const auto* const layers_element = siqad_root->FirstChildElement("layers");

        if (layers_element == nullptr)
        {
            throw sqd_parsing_error("Error parsing SQD file: no element 'layers'");
        }

        const auto* const layer_prop_element = layers_element->FirstChildElement("layer_prop");

        if (layer_prop_element == nullptr)
        {
            throw sqd_parsing_error("Error parsing SQD file: no element 'layer_prop'");
        }

        const auto* const lat_vec_element = layer_prop_element->FirstChildElement("lat_vec");

        if (lat_vec_element == nullptr)
        {
            throw sqd_parsing_error("Error parsing SQD file: no element 'lat_vec'");
        }

        std::string lattice_name{lattice::si_100_2x1().name};

        /** @brief Optional lattice reconstruction name element. */
        if (const auto* const name_element = lat_vec_element->FirstChildElement("name"); name_element != nullptr)
        {
            if (const auto* const text = name_element->GetText(); text != nullptr)
            {
                lattice_name = text;
            }
            else
            {
                lattice_name.clear();
            }
        }

        lyt.set_lattice(parse_lattice(lattice_name, *lat_vec_element));

        const auto* const design_element = siqad_root->FirstChildElement("design");

        if (design_element == nullptr)
        {
            throw sqd_parsing_error("Error parsing SQD file: no element 'design'");
        }

        for (const auto* layer = design_element->FirstChildElement("layer"); layer != nullptr;
             layer             = layer->NextSiblingElement("layer"))
        {
            const auto* const layer_type = layer->Attribute("type");

            if (layer_type == nullptr)
            {
                throw sqd_parsing_error("Error parsing SQD file: no attribute 'type' in element 'layer'");
            }

            if (std::string{layer_type} == "DB")
            {
                for (const auto* db_dot = layer->FirstChildElement("dbdot"); db_dot != nullptr;
                     db_dot             = db_dot->NextSiblingElement("dbdot"))
                {
                    parse_db_dot(db_dot, lyt);
                }
            }
            else if (std::string{layer_type} == "Defects")
            {
                for (const auto* defect = layer->FirstChildElement("defect"); defect != nullptr;
                     defect             = defect->NextSiblingElement("defect"))
                {
                    parse_defect(defect, lyt);
                }
            }
        }

        return lyt;
    }
    catch (const std::invalid_argument&)
    {
        throw sqd_parsing_error("Error parsing SQD file: invalid numeric attribute");
    }
    catch (const std::out_of_range&)
    {
        throw sqd_parsing_error("Error parsing SQD file: numeric attribute out of range");
    }

  private:
    /**
     * Input stream.
     */
    std::istream& is;

    /**
     * Parses a lattice vector or basis site with finite components.
     *
     * @param element Vector element with x and y attributes.
     * @return The vector.
     * @throws sqd_parsing_error if the element or a component is missing or malformed.
     * @throws std::invalid_argument if a component is not numeric.
     * @throws std::out_of_range if a component exceeds the range of a double.
     */
    [[nodiscard]] static lattice::vector parse_lattice_vector(const tinyxml2::XMLElement* element)
    {
        if (element == nullptr)
        {
            throw sqd_parsing_error("Error parsing SQD file: missing lattice vector or basis site");
        }
        return {parse_sqd_number(element->Attribute("x")), parse_sqd_number(element->Attribute("y"))};
    }
    /**
     * Reads explicit two-site lattice geometry, or a predefined lattice when geometry is absent.
     *
     * @param name Lattice name from the SQD layer.
     * @param element Lattice definition element.
     * @return The lattice defined by the layer.
     * @throws sqd_parsing_error if the geometry is incomplete, the basis count is not two, or a name-only lattice is
     * unknown.
     * @throws std::invalid_argument if a geometry component is not numeric.
     * @throws std::out_of_range if a geometry component exceeds the range of a double.
     */
    [[nodiscard]] static lattice parse_lattice(const std::string& name, const tinyxml2::XMLElement& element)
    {
        if (element.FirstChildElement("a1") != nullptr || element.FirstChildElement("a2") != nullptr ||
            element.FirstChildElement("b1") != nullptr || element.FirstChildElement("b2") != nullptr ||
            element.FirstChildElement("N") != nullptr)
        {
            const auto* count = element.FirstChildElement("N");
            if (count == nullptr || parse_sqd_number(count->GetText()) != 2.0)
            {
                throw sqd_parsing_error("Error parsing SQD file: lattice must have two basis sites");
            }
            return {.name  = name,
                    .a1    = parse_lattice_vector(element.FirstChildElement("a1")),
                    .a2    = parse_lattice_vector(element.FirstChildElement("a2")),
                    .basis = {{parse_lattice_vector(element.FirstChildElement("b1")),
                               parse_lattice_vector(element.FirstChildElement("b2"))}}};
        }
        if (name == lattice::si_111_1x1().name)
        {
            return lattice::si_111_1x1();
        }
        if (name == lattice::si_100_2x1().name)
        {
            return lattice::si_100_2x1();
        }

        throw sqd_parsing_error("Error parsing SQD file: unknown lattice orientation");
    }
    /**
     * Parses a lattice coordinate within the representable site range.
     *
     * @param latcoord The lattice-coordinate element.
     * @return The lattice site.
     */
    [[nodiscard]] static lattice_site parse_latcoord(const tinyxml2::XMLElement* latcoord)
    {
        const auto n = latcoord->Attribute("n"), m = latcoord->Attribute("m"), l = latcoord->Attribute("l");

        if (n == nullptr || m == nullptr || l == nullptr)
        {
            throw sqd_parsing_error("Error parsing SQD file: no attribute 'n', 'm' or 'l' in element 'latcoord'");
        }

        const auto basis_site = parse_sqd_integer(l);

        if (basis_site < 0 || basis_site > 1)
        {
            throw sqd_parsing_error("Error parsing SQD file: dimer has invalid dot index");
        }

        const auto x = parse_sqd_integer(n);
        const auto y = parse_sqd_integer(m);
        if (!std::in_range<int32_t>(x) || !std::in_range<int32_t>(y))
        {
            throw sqd_parsing_error("Error parsing SQD file: coordinate exceeds the lattice-site range");
        }
        return {static_cast<int32_t>(x), static_cast<int32_t>(y), static_cast<int8_t>(basis_site)};
    }
    /**
     * Adds a DB dot at its lattice coordinate with the specified dot tag.
     *
     * @param db_dot DB-dot element.
     * @param lyt Layout to add the dot to.
     * @throws sqd_parsing_error if the lattice-coordinate element is missing or invalid.
     */
    static void parse_db_dot(const tinyxml2::XMLElement* db_dot, layout& lyt)
    {
        const auto* const latcoord = db_dot->FirstChildElement("latcoord");

        if (latcoord == nullptr)
        {
            throw sqd_parsing_error("Error parsing SQD file: no element 'latcoord' in element 'dbdot'");
        }

        lyt.assign_sidb(parse_latcoord(latcoord), parse_dot_tag(db_dot->FirstChildElement("type")));
    }
    /**
     * Reads a defect with finite, non-negative Coulomb material parameters.
     *
     * @param defect The defect element.
     * @param lyt Layout to add the defect to.
     */
    static void parse_defect(const tinyxml2::XMLElement* defect, layout& lyt)
    {
        std::vector<lattice_site> incl_sites{};
        sidb::model::defect_type  defect_type{sidb::model::defect_type::UNKNOWN};
        int64_t                   charge{0};
        double                    eps_r{0.0};
        double                    lambda_tf{0.0};

        if (const auto* const incl_coords = defect->FirstChildElement("incl_coords"); incl_coords != nullptr)
        {
            for (const auto* latcoord = incl_coords->FirstChildElement("latcoord"); latcoord != nullptr;
                 latcoord             = latcoord->NextSiblingElement("latcoord"))
            {
                incl_sites.push_back(parse_latcoord(latcoord));
            }
            if (incl_sites.empty())
            {
                throw sqd_parsing_error("Error parsing SQD file: no element 'latcoord' in element 'incl_coords'");
            }
        }
        if (const auto* const property_map = defect->FirstChildElement("property_map"); property_map != nullptr)
        {
            if (const auto* const type_label = property_map->FirstChildElement("type_label"); type_label != nullptr)
            {
                if (const auto* const val = type_label->FirstChildElement("val"); val != nullptr)
                {
                    defect_type = parse_defect_label(val->GetText());
                }
            }
        }
        if (const auto* const coulomb = defect->FirstChildElement("coulomb"); coulomb != nullptr)
        {
            const auto charge_string = coulomb->Attribute("charge"), eps_r_string = coulomb->Attribute("eps_r"),
                       lambda_tf_string = coulomb->Attribute("lambda_tf");

            if (charge_string == nullptr || eps_r_string == nullptr || lambda_tf_string == nullptr)
            {
                throw sqd_parsing_error(
                    "Error parsing SQD file: no attribute 'charge', 'eps_r', or 'lambda_tf' in element 'coulomb'");
            }

            charge    = parse_sqd_integer(charge_string);
            eps_r     = parse_sqd_number(eps_r_string);
            lambda_tf = parse_sqd_number(lambda_tf_string);

            if (eps_r < 0.0 || lambda_tf < 0.0)
            {
                throw sqd_parsing_error("Error parsing SQD file: invalid Coulomb material parameters");
            }
        }

        for (const auto& s : incl_sites)
        {
            lyt.assign_defect(s, sidb::model::defect{defect_type, charge, eps_r, lambda_tf});
        }
    }
};

}  // namespace detail

/**
 * Reads an SQD file from a stream into an `sidb::layout`. The lattice comes from the file's lattice definition; SiDBs
 * and surface defects are placed at the `(n, m, l)` lattice coordinates the file names.
 * Explicit geometry must contain finite vectors and two basis sites. Without geometry, the reader accepts the two
 * predefined reconstruction names and defaults to H-Si(100)-2x1 when the name is absent.
 * The input must have a single `siqad` root, no text outside the root, and no NUL bytes.
 * Open file streams in binary mode to preserve every input byte.
 *
 * @param is The input stream to read from.
 * @param name The name to give to the layout.
 * @return The layout read from the stream.
 * @throws sqd_parsing_error if the file is malformed or a name-only lattice is unknown.
 */
[[nodiscard]] inline layout read_sqd_layout(std::istream& is, const std::string_view& name = "")
{
    detail::sqd_reader p{is};

    return p.run(name);
}
/**
 * Reads an SQD file into an `sidb::layout` in binary mode. The input must have a single `siqad` root, no text outside
 * the root, and no NUL bytes. See the stream overload for the lattice interpretation.
 *
 * @param filename The file to read.
 * @param name The name to give to the layout.
 * @return The layout read from the file.
 * @throws sqd_parsing_error if the file is malformed or a name-only lattice is unknown.
 * @throws std::ifstream::failure if the filename contains a NUL byte or the file cannot be opened.
 */
[[nodiscard]] inline layout read_sqd_layout(const std::string_view& filename, const std::string_view& name = "")
{
    /** @brief Binary input preserves all bytes on Windows. */
    auto is = fiction::detail::open_input_file(filename, std::ios::in | std::ios::binary);
    return read_sqd_layout(is, name);
}

}  // namespace fiction::sidb::io
