#include <catch2/catch.hpp>
#include "svg.hpp"
#include "test_helpers.hpp"

namespace {
    class CustomFilter : public SVG::Element {
    public:
        using SVG::Element::Element;

    protected:
        std::string tag() override { return "feGaussianBlur"; }
    };

    class CloneableCustomFilter : public CustomFilter {
    public:
        using CustomFilter::CustomFilter;

    protected:
        std::unique_ptr<SVG::Element> clone_element_impl() const override {
            return clone_as<CloneableCustomFilter>();
        }
    };
}

TEST_CASE("Elements serialize with proper indentation", "[render]") {
    SVG::SVG root;
    root.add_child<SVG::Circle>();
    std::string correct = "<svg xmlns=\"http://www.w3.org/2000/svg\">\n"
        "\t<circle />\n"
        "</svg>";

    REQUIRE((std::string)root == correct);
}

TEST_CASE("Nested elements serialize with proper indentation", "[render]") {
    SVG::SVG root = two_circles();
    std::string correct = "<svg xmlns=\"http://www.w3.org/2000/svg\">\n"
        "\t<g>\n"
        "\t\t<circle cx=\"0.0\" cy=\"0.0\" r=\"0.0\" />\n"
        "\t\t<circle cx=\"0.0\" cy=\"0.0\" r=\"0.0\" />\n"
        "\t</g>\n"
        "</svg>";

    REQUIRE(std::string(root) == correct);
}

TEST_CASE("Nested serializers preserve overrides, empty output and escaping after cloning", "[render]") {
    class CustomUse : public SVG::Use {
        std::string svg_to_string(std::size_t level) const override {
            return std::string(level, '\t') + "<custom />";
        }
        std::unique_ptr<SVG::Element> clone_element_impl() const override {
            return clone_as<CustomUse>();
        }
    };

    SVG::Group root;
    auto* group = root.add_child<SVG::Group>();
    group->add_child<CustomUse>();
    group->add_child<SVG::SVG::Style>();
    group->add_child<SVG::Title>("&<>'\"")->set_attr("data", "<&");
    const std::string expected =
        "<g>\n\t<g>\n\t\t<custom />\n"
        "\t\t<title data=\"&lt;&amp;\">&amp;&lt;&gt;&apos;&quot;</title>\n\t</g>\n</g>";
    REQUIRE(std::string(root) == expected);
    REQUIRE(std::string(*root.clone_element()) == expected);
}

TEST_CASE("add_child applies trailing Attrs after construction", "[render]") {
    SVG::SVG root;
    auto* group = root.add_child<SVG::Group>(SVG::Attrs{{ "class", "plot marks" }});
    auto* label = group->add_child<SVG::Text>(
        12, 24, "Volume",
        SVG::Attrs{{ "class", "axis-label" }, { "data-side", "left" }});

    const std::string svg = root;

    REQUIRE(group->get_attr("class") == "plot marks");
    REQUIRE(label->get_attr("data-side") == "left");
    REQUIRE(svg.find("<g class=\"plot marks\">") != std::string::npos);
    REQUIRE(svg.find("<text class=\"axis-label\" data-side=\"left\" x=\"12.0\" y=\"24.0\">Volume</text>") !=
            std::string::npos);
}

TEST_CASE("Doubles serialize to one decimal place", "[render]") {
    SVG::SVG root;
    root.add_child<SVG::Line>(0.0, 0.0, PI, PI);
    std::string correct = "<svg xmlns=\"http://www.w3.org/2000/svg\">\n"
        "\t<line x1=\"0.0\" x2=\"0.0\" y1=\"3.1\" y2=\"3.1\" />\n"
        "</svg>";

    REQUIRE(std::string(root) == correct);
}

TEST_CASE("Polylines serialize ordered point pairs and retain their type when cloned", "[render]") {
    SVG::SVG root;
    const std::vector<SVG::Point> points{{-1.25, 3.5}, {4, 2}, {4, 2}};
    auto* line = root.add_child<SVG::Polyline>(points, 2, SVG::Attrs{{"fill", "none"}});
    line->set_attr("stroke", "var(--line)");

    const std::string expected =
        "<polyline fill=\"none\" points=\"-1.25,3.50 4.00,2.00 4.00,2.00\" stroke=\"var(--line)\" />";
    REQUIRE(std::string(*line) == expected);
    REQUIRE(std::string(root).find(expected) != std::string::npos);
    auto copy = root.clone_element();
    REQUIRE(copy->get_children<SVG::Polygon>().empty());
    auto lines = copy->get_children<SVG::Polyline>();
    REQUIRE(lines.size() == 1);
    REQUIRE(std::string(*lines.front()) == expected);
}

TEST_CASE("Point lists support empty input and configurable decimal places", "[render]") {
    const std::vector<SVG::Point> points{{1.125, -2.75}};
    REQUIRE(SVG::to_string(points) == SVG::to_string(points.front()));
    REQUIRE(SVG::to_string(points, 0) == "1,-3");
    REQUIRE(SVG::to_string(points, 3) == "1.125,-2.750");
    REQUIRE_THROWS_AS(SVG::to_string(points, -1), std::invalid_argument);
    REQUIRE(SVG::Polyline(points).get_attr("points") == SVG::to_string(points));
    REQUIRE(std::string(SVG::Polyline(std::vector<SVG::Point>{})) == "<polyline points=\"\" />");
}

TEST_CASE("Path moves start new subpaths while start replaces the path", "[render]") {
    SVG::Path path;
    path.close();
    REQUIRE_FALSE(path.has_attr("d"));
    path.move_to(0, 1);
    path.line_to(2, 3);
    path.move_to(4, 5);
    path.line_to(6, 7);
    path.close();
    path.close();
    REQUIRE(path.get_attr("d") == "M 0 1 L 2 3 M 4 5 L 6 7 Z");
    path.start(8, 9);
    REQUIRE(path.get_attr("d") == "M 8 9");

    const SVG::Point origin{1.5, 3.5};
    path.move_to(origin);
    path.line_to(2, 4);
    path.to_origin();
    const std::string coords = std::to_string(origin.first) + " " + std::to_string(origin.second);
    REQUIRE(path.get_attr("d") == "M 8 9 M " + coords + " L 2 4 L " + coords);
}

TEST_CASE("Text serializes content between tags", "[render]") {
    SVG::SVG root;
    root.add_child<SVG::Text>(10, 20, "Workout");

    REQUIRE(std::string(root).find("<text x=\"10.0\" y=\"20.0\">Workout</text>") != std::string::npos);
}

TEST_CASE("Title serializes escaped content between tags", "[render]") {
    SVG::SVG root;
    root.add_child<SVG::Title>("A & B < C \"D\" 'E'");

    REQUIRE(std::string(root).find("<title>A &amp; B &lt; C &quot;D&quot; &apos;E&apos;</title>") !=
            std::string::npos);
}

TEST_CASE("XML-sensitive values are escaped when rendering", "[render]") {
    SVG::SVG root({{"xmlns", "http://www.w3.org/2000/svg"},
                   {"aria-label", "A & \"B\" <C> 'D'"}});
    auto* group = root.add_child<SVG::Group>();
    group->set_attr("data-label", "nested & \"quoted\"");
    group->add_child<SVG::Text>(10, 20, "A & B < C");

    const std::string svg = root;

    REQUIRE(svg.find("aria-label=\"A &amp; &quot;B&quot; &lt;C&gt; &apos;D&apos;\"") !=
            std::string::npos);
    REQUIRE(svg.find("data-label=\"nested &amp; &quot;quoted&quot;\"") != std::string::npos);
    REQUIRE(svg.find(">A &amp; B &lt; C</text>") != std::string::npos);
}

TEST_CASE("Symbols and uses serialize reusable marks", "[render]") {
    SVG::SVG root;
    auto* symbol = root.defs()->symbol("dot");
    REQUIRE(root.defs()->symbol("dot") == symbol);
    REQUIRE(root.get_element_by_id<SVG::Symbol>("dot") == symbol);

    symbol->set_attr("viewBox", "0 0 6.4 6.4");
    symbol->add_child<SVG::Circle>(3.2, 3.2, 3.2);

    auto* use = root.add_child<SVG::Use>(symbol->use(10, 20, 6.4, 6.4));
    use->class_list().add("marker");

    const std::string svg = root;

    REQUIRE(svg.find("<defs>") != std::string::npos);
    REQUIRE(svg.find("<defs>") < svg.find("<use"));
    REQUIRE(svg.find("<symbol id=\"dot\" viewBox=\"0 0 6.4 6.4\">") != std::string::npos);
    REQUIRE(svg.find("<circle cx=\"3.2\" cy=\"3.2\" r=\"3.2\" />") != std::string::npos);
    REQUIRE(svg.find("<use class=\"marker\" height=\"6.4\" href=\"#dot\" width=\"6.4\" x=\"10.0\" y=\"20.0\" />") !=
            std::string::npos);
}

TEST_CASE("Defs helpers create and reuse linear gradients", "[render]") {
    SVG::SVG root;
    auto& gradient = root.defs()->linear_gradient("gym-mtb")
        .horizontal()
        .solid_segments({ "#2563eb", "#f97316" });
    auto* rect = root.add_child<SVG::Rect>(0, 0, 10, 10);
    rect->set_attr("fill", gradient.url());

    const std::string svg = root;

    REQUIRE(&root.defs()->linear_gradient("gym-mtb") == &gradient);
    REQUIRE(svg.find("<linearGradient id=\"gym-mtb\" x1=\"0%\" x2=\"100%\" y1=\"0%\" y2=\"0%\">") !=
            std::string::npos);
    REQUIRE(svg.find("<stop offset=\"0.0%\" stop-color=\"#2563eb\" />") != std::string::npos);
    REQUIRE(svg.find("<stop offset=\"50.0%\" stop-color=\"#2563eb\" />") != std::string::npos);
    REQUIRE(svg.find("<stop offset=\"50.0%\" stop-color=\"#f97316\" />") != std::string::npos);
    REQUIRE(svg.find("<stop offset=\"100.0%\" stop-color=\"#f97316\" />") != std::string::npos);
    REQUIRE(svg.find("<rect fill=\"url(#gym-mtb)\" height=\"10.0\" width=\"10.0\" x=\"0.0\" y=\"0.0\" />") !=
            std::string::npos);
}

TEST_CASE("Defs helpers create radial gradients with stops", "[render]") {
    SVG::SVG root;
    auto& radial = root.defs()->radial_gradient("spot")
        .center("50%", "50%")
        .radius("50%")
        .stop("0%", SVG::Color::hex("#ffffff"), 0.5)
        .stop("100%", "#000000");
    auto* circle = root.add_child<SVG::Circle>(0, 0, 10);
    circle->set_attr("fill", radial.url());

    const std::string svg = root;

    REQUIRE(&root.defs()->radial_gradient("spot") == &radial);
    REQUIRE(svg.find("<radialGradient cx=\"50%\" cy=\"50%\" id=\"spot\" r=\"50%\">") != std::string::npos);
    REQUIRE(svg.find("<stop offset=\"0%\" stop-color=\"#ffffff\" stop-opacity=\"0.5\" />") !=
            std::string::npos);
    REQUIRE(svg.find("<stop offset=\"100%\" stop-color=\"#000000\" />") != std::string::npos);
    REQUIRE(svg.find("<circle cx=\"0.0\" cy=\"0.0\" fill=\"url(#spot)\" r=\"10.0\" />") !=
            std::string::npos);
}

TEST_CASE("Defs serialize after root styles", "[render]") {
    SVG::SVG root;
    auto* line = root.add_child<SVG::Line>(0, 0, 10, 10);
    root.style(".line").set_attr("stroke", "black");

    auto* symbol = root.defs()->symbol("dot");
    symbol->add_child<SVG::Circle>(3.2, 3.2, 3.2);
    line->class_list().add("line");

    const std::string svg = root;
    const auto style_pos = svg.find("<style");
    const auto defs_pos = svg.find("<defs>");
    const auto line_pos = svg.find("<line");

    REQUIRE(style_pos != std::string::npos);
    REQUIRE(defs_pos != std::string::npos);
    REQUIRE(line_pos != std::string::npos);
    REQUIRE(style_pos < defs_pos);
    REQUIRE(defs_pos < line_pos);
}

TEST_CASE("Custom elements serialize custom tags and support untyped lookup", "[render]") {
    SVG::SVG root;
    auto* blur = root.add_child<CustomFilter>("blur");
    blur->set_attr("stdDeviation", "2");

    const std::string svg = root;

    REQUIRE(root.get_element_by_id("blur") == blur);
    REQUIRE(blur->kind() == SVG::ElementKind::Custom);
    REQUIRE(svg.find("<feGaussianBlur id=\"blur\" stdDeviation=\"2\" />") != std::string::npos);
    REQUIRE_THROWS_AS(root.clone(), std::logic_error);
}

TEST_CASE("Custom elements opt into clone with copy construction", "[render]") {
    SVG::SVG root;
    auto* blur = root.add_child<CloneableCustomFilter>("blur");
    blur->set_attr("stdDeviation", "2");

    auto copy = root.clone();
    const std::string copied_svg = copy;

    REQUIRE(copy.get_element_by_id("blur") != blur);
    REQUIRE(copied_svg.find("<feGaussianBlur id=\"blur\" stdDeviation=\"2\" />") != std::string::npos);
}
