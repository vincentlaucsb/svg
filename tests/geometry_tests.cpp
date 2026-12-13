#include <catch2/catch.hpp>
#include "svg.hpp"
#include "test_helpers.hpp"

TEST_CASE("Shapes convert implicitly to points", "[geometry]") {
    SVG::SVG root = two_circles();
    auto circ = root.get_children<SVG::Circle>();

    auto line = root.add_child<SVG::Line>(*circ[0], *circ[0]);
    REQUIRE(line->x1() == circ[0]->x());
}

TEST_CASE("polar_points returns points along a circle", "[geometry]") {
    auto points = SVG::util::polar_points(4, 0, 0, 100);
    REQUIRE(points.size() == 4);

    REQUIRE(APPROX_EQUALS(points[0].first, 100, 1));
    REQUIRE(APPROX_EQUALS(points[0].second, 0, 1));

    REQUIRE(APPROX_EQUALS(points[1].first, 0, 1));
    REQUIRE(APPROX_EQUALS(points[1].second, 100, 1));

    REQUIRE(APPROX_EQUALS(points[2].first, -100, 1));
    REQUIRE(APPROX_EQUALS(points[2].second, 0, 1));

    REQUIRE(APPROX_EQUALS(points[3].first, 0, 1));
    REQUIRE(APPROX_EQUALS(points[3].second, -100, 1));
}

TEST_CASE("polar_points returns exactly n points when n does not divide 360", "[geometry]") {
    REQUIRE(SVG::util::polar_points(7, 0, 0, 100).size() == 7);
    REQUIRE(SVG::util::polar_points(400, 0, 0, 100).size() == 400);
    REQUIRE(SVG::util::polar_points(0, 0, 0, 100).empty());

    auto points = SVG::util::polar_points(7, 0, 0, 100);
    const double step = 2 * PI / 7;
    for (size_t i = 0; i < points.size(); i++) {
        REQUIRE(APPROX_EQUALS(points[i].first, 100 * std::cos(i * step), 1));
        REQUIRE(APPROX_EQUALS(points[i].second, 100 * std::sin(i * step), 1));
    }
}
