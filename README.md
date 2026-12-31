<p align="center">
  <img src="https://raw.githubusercontent.com/vincentlaucsb/svg/master/examples/svg-open-sign.svg" alt="SVG for C++" width="680">
  <br>
  <a href="https://github.com/vincentlaucsb/svg/blob/master/examples/open_sign.cpp">See the C++ code for this logo</a>
  <br>
  <a href="https://github.com/vincentlaucsb/svg/blob/master/examples/svg-open-sign.svg"><img src="https://raw.githubusercontent.com/vincentlaucsb/svg/master/examples/svg-open-sign-swatch.svg" alt="pink logo" width="64"></a>
  <a href="https://github.com/vincentlaucsb/svg/blob/master/examples/svg-open-sign-green.svg"><img src="https://raw.githubusercontent.com/vincentlaucsb/svg/master/examples/svg-open-sign-green-swatch.svg" alt="green logo" width="64"></a>
  <a href="https://github.com/vincentlaucsb/svg/blob/master/examples/svg-open-sign-blue.svg"><img src="https://raw.githubusercontent.com/vincentlaucsb/svg/master/examples/svg-open-sign-blue-swatch.svg" alt="blue logo" width="64"></a>
  <a href="https://github.com/vincentlaucsb/svg/blob/master/examples/svg-open-sign-red.svg"><img src="https://raw.githubusercontent.com/vincentlaucsb/svg/master/examples/svg-open-sign-red-swatch.svg" alt="red logo" width="64"></a>
</p>

# SVG for C++

[![C++](https://github.com/vincentlaucsb/svg/actions/workflows/cpp.yml/badge.svg)](https://github.com/vincentlaucsb/svg/actions/workflows/cpp.yml) [![codecov](https://codecov.io/gh/vincentlaucsb/svg/branch/master/graph/badge.svg)](https://codecov.io/gh/vincentlaucsb/svg)

## Purpose
This a header-only library for generating SVG files from a simple C++ interface. It can also perform non-trivial tasks such as calculating a bounding box for an SVG's elements, or merging several graphics together.

[Want to see more? Read the documentation.](https://vincentlaucsb.github.io/svg/)

## Basic Usage

```cpp
#include "svg.hpp"
#include <fstream>

int main() {
    SVG::SVG root;

    // Basic CSS support
    auto black = SVG::Color::hex("#000000");
    root.style("circle").set_attr("fill", black);
    root.style("rect#my_rectangle").set_attr("fill", "red");

    // Add elements with add_child<>()
    auto shapes = root.add_child<SVG::Group>();
    auto rect = shapes->add_child<SVG::Rect>("my_rectangle");

    shapes->add_child<SVG::Circle>(
        -100, -100, 100,
        SVG::Attrs{{ "stroke", black }});
    shapes->add_child<SVG::Circle>(
        100, 100, 100,
        SVG::Attrs{{ "stroke", black }});

    // Reference elements by id, tag, class name, etc...
    root.get_element_by_id("my_rectangle")
        ->set_attr("x", 20).set_attr("y", 20)
        .set_attr("width", 40).set_attr("height", 40);

    std::cout << "There are " << root.get_children<SVG::Circle>().size() <<
        " circles." << std::endl;

    // Automatically scale width and height to fit elements
    root.autoscale();

    // Output our drawing
    std::ofstream outfile("my_drawing.svg");
    outfile << std::string(root);
}
```

`autoscale()` measures element geometry, including simple SVG `rotate(...)` transforms, visible element `stroke-width` attributes, local `<use>` references, and approximate `Text` bounds from `x`, `y`, `dx`, `dy`, `font-size`, `text-anchor`, and baseline attributes. It sets `width`, `height`, and `viewBox`; use `responsive_autoscale()` when the SVG should calculate only `viewBox` and let its container control display size. It does not inspect CSS transforms, rendered effects such as filters or shadows, stroke joins, font metrics, CSS class rules, media queries, or external stylesheets; put autoscale-critical stroke widths on elements or pass `SVG::Margins` when the drawing needs extra page space for those effects.

Nested `SVG::SVG` elements are supported as normal SVG viewports. By default, `autoscale()` first autoscales nested SVG children, then measures their viewport boxes in the parent coordinate system. Use `AutoscaleOptions` to preserve existing nested viewport sizes.

```cpp
SVG::AutoscaleOptions options(SVG::NO_MARGINS, false);
root.autoscale(options);
```

### Output

```svg
<svg height="421.0" viewBox="-210.5 -210.5 421.0 421.0" width="421.0" xmlns="http://www.w3.org/2000/svg">
	<style type="text/css">
		<![CDATA[
			circle {
				fill: #000000;
			}
			rect#my_rectangle {
				fill: red;
			}
		]]>
	</style>
	<g>
		<rect height="40" id="my_rectangle" width="40" x="20" y="20" />
		<circle cx="-100.0" cy="-100.0" r="100.0" stroke="#000000" />
		<circle cx="100.0" cy="100.0" r="100.0" stroke="#000000" />
	</g>
</svg>
```

## Higher-Level Workflows

### Connected Points

Pass a vector of points to `Polyline` to draw an open line. Set `fill` to `none` for a sparkline.

```cpp
SVG::SVG root;
const std::vector<SVG::Point> points{{0, 12}, {10, 4.25}, {20, 8}, {30, 2}};
root.add_child<SVG::Polyline>(points, 2)
    ->set_attr("fill", "none")
    .set_attr("stroke", "steelblue")
    .set_attr("stroke-width", 1);
root.autoscale();
```

The optional second argument sets the number of decimal places (default 1).
`SVG::to_string(points, 2)` produces the same `points` attribute value for reuse.
For a path with gaps, use `Path::move_to` to begin each subpath and `line_to` to extend it.
`close()` closes the current subpath, while `start()` replaces the entire path.

### Typed CSS Variables and Classes

Use `set_vars()` and `SVG::Classes` when a drawing has reusable theme tokens or repeated class names. Variable names are normalized with a leading `--`, class selectors can be built without hand-writing `"."`, and `vars.format()` is useful for CSS expressions that combine several variables.

```cpp
enum class PlotVar { axis, background, text_size };
enum class PlotClass { axis_line, label, muted };

SVG::SVG root;
auto vars = root.set_vars<PlotVar>({
    { PlotVar::axis, "plot-axis", "#374151" },
    { PlotVar::background, "--plot-background", "#ffffff" },
    { PlotVar::text_size, "--plot-text-size", "12px" }
});
SVG::Classes<PlotClass> classes({
    { PlotClass::axis_line, "axis-line" },
    { PlotClass::label, ".axis-label" },
    { PlotClass::muted, "muted" }
});

root.style(classes.selector(PlotClass::axis_line))
    .set_attr("stroke", vars.var(PlotVar::axis));
root.style(classes.selector(PlotClass::label, PlotClass::muted))
    .set_attr("font-size", vars.var(PlotVar::text_size))
    .set_attr("opacity", "0.72");

root.add_child<SVG::Line>(
    0, 0, 100, 0,
    SVG::Attrs{{ "class", classes.classes(PlotClass::axis_line) }});
```

### Class Lists and Queries

Attribute names are stored and looked up case-sensitively, matching SVG/XML behavior. Use the exact SVG spelling for mixed-case names such as `viewBox`; `viewbox` is a separate attribute and will not be used by SVG viewers as a substitute.

`class_list()` treats the `class` attribute as a normalized token list, so repeated whitespace and duplicate class tokens are cleaned up. Use `get_elements_by_class()` when you want token-aware matches instead of substring checks.

```cpp
auto* group = root.add_child<SVG::Group>();
auto* first = group->add_child<SVG::Circle>();
auto* second = group->add_child<SVG::Rect>();

first->class_list().add("chart").add("selected");
second->set_attr("class", " chart-muted ");

for (auto* element : root.get_elements_by_class("chart")) {
    element->set_attr("opacity", "0.9");
}
```

### Depth-First Iteration

Range-for over any SVG element visits that element and its descendants in depth-first document order. Use `descendants()` when you want to skip the current element. The iterator also exposes the accumulated supported SVG transform for each visited element through `it.transform()`.

```cpp
for (auto* element : root) {
    if (element->has_attr("data-debug")) {
        element->set_attr("stroke", "#ff00aa");
    }
}

auto pass = root.descendants();
for (auto it = pass.begin(); it != pass.end(); ++it) {
    SVG::Element* element = *it;
    const auto origin = it.transform().apply({ 0, 0 });

    if (element->has_attr("data-debug")) {
        element->set_attr("data-origin-x", origin.first);
        element->set_attr("data-origin-y", origin.second);
        element->set_attr("stroke", "#ff00aa");
    }
}
```

For type-specific searches, `get_children<T>()` returns matching descendants and `get_immediate_children<T>()` limits the lookup to direct children.

```cpp
for (auto* circle : root.get_children<SVG::Circle>()) {
    circle->set_attr("r", 8);
}
```

### Gradients

Use `defs()` helpers to define paint servers without manually constructing XML-style gradient elements. The helpers reuse an existing definition when the id is already present.

```cpp
auto& gradient = root.defs()->linear_gradient("gym-mtb")
    .horizontal()
    .solid_segments({ "#2563eb", "#f97316" });

rect->set_attr("fill", gradient.url());

auto& radial = root.defs()->radial_gradient("spot")
    .center("50%", "50%")
    .radius("50%")
    .stop("0%", "#ffffff")
    .stop("100%", "#000000");

circle->set_attr("fill", radial.url());
```

### Responsive ViewBoxes

Use `autoscale()` when the SVG should set its own display `width`, `height`, and `viewBox`. Use `responsive_autoscale()` when you want only the `viewBox` updated, leaving sizing to CSS or the embedding page.

```cpp
root.set_attr("width", "100%").set_attr("height", "auto");
root.responsive_autoscale({ 8, 8, 8, 8 });
```

When an element uses SVG features the library cannot measure well enough, provide an explicit layout bounding box for autoscale without changing the element's own `get_bbox()` result.

```cpp
auto* label = root.add_child<SVG::Text>(0, 0, user_supplied_label);
label->layout_bbox({ -4, 96, -18, 6 });
root.autoscale();
```

Text layout bounds are estimates, not exact font shaping or browser measurements. The built-in estimator is UTF-8 aware, treats combining marks as zero-width, and uses conservative advances for ASCII, CJK/full-width text, emoji, and bold text. If an element only needs a little extra layout space, use `bbox_padding()`; an explicit `layout_bbox()` still takes precedence.

```cpp
title->bbox_padding({ 2, 2, 4, 4 });
```

Use `snap_to()` to position measured elements against each other with SVG transforms. Passing only `RelativeAlignment` uses `Anchor::Center`, so offsets do not require spelling out the center anchor. Combine the two enums with `|` when you need start or end alignment along the shared edge. Use `align_to()` when elements should share an axis without becoming neighbors.

```cpp
legend->layout_bbox({ 0, 120, 0, 28 });
legend->snap_to(plot_area, SVG::RelativeAlignment::Right, { 12, 0 });

title->layout_bbox({ 0, 240, 0, 24 });
title->snap_to(plot_area, SVG::RelativeAlignment::Top | SVG::Anchor::Start, { 0, -8 });

callout->layout_bbox({ 0, 80, 0, 18 });
callout->align_to(plot_area, SVG::Axis::Y, SVG::Anchor::Center, { 16, 0 });
```

Use `rotate_about_bbox()` when a label or annotation should rotate around a measured corner or center while still using a normal SVG `transform` attribute that autoscale can measure.

```cpp
label->transform().rotate_about_bbox(-45, SVG::Anchor::End, SVG::Anchor::End);
```

## Simple Animations
This package supports creating basic animations via CSS keyframes via the frame_animate() function.

## Releasing

Open a PR from a branch in this repository into `master`. Update both the CMake project version and the version banner in `src/svg.hpp`. Title the PR `Release X.Y.Z` or `Release X.Y.Z: Short description` and write the user-facing release notes in the PR body.

On merge, the Release workflow checks the CMake version, tags the merged commit as `X.Y.Z`, and uses the PR title and body for the GitHub Release.

## License

SVG for C++ is released under the [MIT License](LICENSE). Copyright (c) 2018-2026 Vincent La.
