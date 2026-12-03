#include <algorithm>
#include <ranges>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <kdtree/convex_polygon.hpp>
#include <kdtree/point.hpp>

using point = kdtree::point<double, 2>;

// ============================================================
// Construction
// ============================================================

TEST_CASE("convex_polygon valid triangle CCW", "[polygon][construction]") {
  kdtree::convex_polygon<double> poly = {point(0.0, 0.0), point(2.0, 0.0), point(1.0, 2.0)};
  REQUIRE(poly.size() == 3);
}

TEST_CASE("convex_polygon valid triangle CW normalizes to CCW", "[polygon][construction]") {
  kdtree::convex_polygon<double> poly = {point(0.0, 0.0), point(1.0, 2.0), point(2.0, 0.0)};
  REQUIRE(poly.size() == 3);
}

TEST_CASE("convex_polygon valid quadrilateral", "[polygon][construction]") {
  kdtree::convex_polygon<double> poly = {point(0.0, 0.0), point(2.0, 0.0), point(2.0, 2.0),
                                         point(0.0, 2.0)};
  REQUIRE(poly.size() == 4);
}

TEST_CASE("convex_polygon from iterator range", "[polygon][construction]") {
  std::vector<point> pts = {point(0.0, 0.0), point(2.0, 0.0), point(1.0, 2.0)};
  kdtree::convex_polygon<double> poly(pts.begin(), pts.end());
  REQUIRE(poly.size() == 3);
}

TEST_CASE("convex_polygon rejects fewer than 3 points", "[polygon][construction]") {
  std::vector<point> pts = {point(0.0, 0.0), point(1.0, 1.0)};
  REQUIRE_THROWS(kdtree::convex_polygon<double>(pts.begin(), pts.end()));
}

TEST_CASE("convex_polygon too-few-points message is intact", "[polygon][construction]") {
  std::vector<point> pts = {point(0.0, 0.0), point(1.0, 1.0)};
  std::string message;
  try {
    kdtree::convex_polygon<double> const poly(pts.begin(), pts.end());
  } catch (std::out_of_range const &e) {
    message = e.what();
  }
  REQUIRE(message ==
          "kdtree::convex_polygon requires a minimum of 3 points but only 2 were observed");
}

TEST_CASE("convex_polygon rejects collinear points", "[polygon][construction]") {
  std::vector<point> pts = {point(0.0, 0.0), point(1.0, 1.0), point(2.0, 2.0)};
  REQUIRE_THROWS_AS(kdtree::convex_polygon<double>(pts.begin(), pts.end()), std::runtime_error);
}

TEST_CASE("convex_polygon rejects non-convex polygon", "[polygon][construction]") {
  // A non-convex quadrilateral (bowtie / self-intersecting)
  std::vector<point> pts = {point(0.0, 0.0), point(2.0, 2.0), point(2.0, 0.0), point(0.0, 2.0)};
  REQUIRE_THROWS_AS(kdtree::convex_polygon<double>(pts.begin(), pts.end()), std::runtime_error);
}

TEST_CASE("convex_polygon rejects a reflex vertex at every position", "[polygon][construction]") {
  // A square with a dent: (1,1) is a reflex vertex. Every rotation of the
  // vertex sequence must be rejected, including the ones that place the
  // reflex vertex at the wrap-around (first or last position).
  std::vector<point> const dented = {point(1.0, 1.0), point(0.0, 0.0), point(2.0, 0.0),
                                     point(2.0, 2.0), point(0.0, 2.0)};
  for (std::size_t shift = 0; shift < dented.size(); ++shift) {
    std::vector<point> pts = dented;
    std::ranges::rotate(pts, pts.begin() + static_cast<std::ptrdiff_t>(shift));
    INFO("rotation " << shift);
    REQUIRE_THROWS_AS(kdtree::convex_polygon<double>(pts.begin(), pts.end()), std::runtime_error);
    std::ranges::reverse(pts);
    REQUIRE_THROWS_AS(kdtree::convex_polygon<double>(pts.begin(), pts.end()), std::runtime_error);
  }
}

TEST_CASE("convex_polygon rejects a self-intersecting star", "[polygon][construction]") {
  // A pentagram turns the same way at every vertex but winds twice around its
  // center, so it is not a convex (or even simple) polygon.
  std::vector<point> const star = {point(0.0, 10.0), point(-5.88, -8.09), point(9.51, 3.09),
                                   point(-9.51, 3.09), point(5.88, -8.09)};
  for (std::size_t shift = 0; shift < star.size(); ++shift) {
    std::vector<point> pts = star;
    std::ranges::rotate(pts, pts.begin() + static_cast<std::ptrdiff_t>(shift));
    INFO("rotation " << shift);
    REQUIRE_THROWS_AS(kdtree::convex_polygon<double>(pts.begin(), pts.end()), std::runtime_error);
    std::ranges::reverse(pts);
    REQUIRE_THROWS_AS(kdtree::convex_polygon<double>(pts.begin(), pts.end()), std::runtime_error);
  }
}

TEST_CASE("convex_polygon rejects an integer self-intersecting star", "[polygon][construction]") {
  // Heptagram {7/2} on integer coordinates: every turn is a left turn.
  using ipoint = kdtree::point<int, 2>;
  std::vector<ipoint> const hull = {ipoint(10, 0),  ipoint(6, 8),    ipoint(-2, 10), ipoint(-9, 4),
                                    ipoint(-9, -4), ipoint(-2, -10), ipoint(6, -8)};
  std::vector<ipoint> star;
  star.reserve(hull.size());
  for (std::size_t i = 0; i < hull.size(); ++i) {
    star.push_back(hull[(i * 2) % hull.size()]);
  }
  REQUIRE_THROWS_AS(kdtree::convex_polygon<int>(star.begin(), star.end()), std::runtime_error);
  REQUIRE_NOTHROW(kdtree::convex_polygon<int>(hull.begin(), hull.end()));
}

TEST_CASE("convex_polygon rejects a collinear spike", "[polygon][construction]") {
  // (3,0) -> (2,0) doubles back along the bottom edge: a zero-area spike.
  std::vector<point> pts = {point(0.0, 0.0), point(3.0, 0.0), point(2.0, 0.0), point(2.0, 2.0),
                            point(0.0, 2.0)};
  REQUIRE_THROWS_AS(kdtree::convex_polygon<double>(pts.begin(), pts.end()), std::runtime_error);
}

TEST_CASE("convex_polygon rejects a repeated reflex vertex", "[polygon][construction]") {
  // Writing the reflex vertex (1,1) twice makes both raw turns around it zero;
  // the turn must be taken across the zero-length edge.
  std::vector<point> const doubled = {point(2.0, 0.0), point(2.0, 2.0), point(0.0, 2.0),
                                      point(1.0, 1.0), point(1.0, 1.0), point(0.0, 0.0)};
  REQUIRE_THROWS_AS(kdtree::convex_polygon<double>(doubled.begin(), doubled.end()),
                    std::runtime_error);
  // A closed ring whose repeated endpoint is the reflex vertex.
  std::vector<point> const ring = {point(1.0, 1.0), point(0.0, 0.0), point(2.0, 0.0),
                                   point(2.0, 2.0), point(0.0, 2.0), point(1.0, 1.0)};
  REQUIRE_THROWS_AS(kdtree::convex_polygon<double>(ring.begin(), ring.end()), std::runtime_error);
}

TEST_CASE("convex_polygon accepts repeated vertices and closed rings", "[polygon][construction]") {
  std::vector<point> const ring = {point(0.0, 0.0), point(2.0, 0.0), point(2.0, 2.0),
                                   point(0.0, 2.0), point(0.0, 0.0)};
  kdtree::convex_polygon<double> const closed(ring.begin(), ring.end());
  REQUIRE(closed.size() == 5);
  REQUIRE(closed.contains(point(1.0, 1.0)));
  REQUIRE_FALSE(closed.contains(point(3.0, 1.0)));

  std::vector<point> const doubled = {point(0.0, 0.0), point(2.0, 0.0), point(2.0, 0.0),
                                      point(2.0, 2.0), point(0.0, 2.0)};
  kdtree::convex_polygon<double> const poly(doubled.begin(), doubled.end());
  REQUIRE(poly.size() == 5);
  REQUIRE(poly.contains(point(1.0, 1.0)));
}

TEST_CASE("convex_polygon reports all-collinear input as collinear", "[polygon][construction]") {
  auto const message_for = [](std::vector<point> const &pts) {
    std::string message;
    try {
      kdtree::convex_polygon<double> const poly(pts.begin(), pts.end());
    } catch (std::runtime_error const &e) {
      message = e.what();
    }
    return message;
  };
  std::string const expected = "points provided to kdtree::convex_polygon were all colinear, but "
                               "this does not result in a valid polygon in Euclidean space";
  REQUIRE(message_for({point(0.0, 0.0), point(1.0, 1.0), point(2.0, 2.0)}) == expected);
  REQUIRE(message_for({point(0.0, 0.0), point(2.0, 2.0), point(1.0, 1.0), point(3.0, 3.0)}) ==
          expected);
  REQUIRE(message_for({point(0.0, 0.0), point(1.0, 1.0), point(1.0, 1.0)}) == expected);
}

TEST_CASE("convex_polygon accepts every rotation of a convex polygon", "[polygon][construction]") {
  std::vector<point> const hexagon = {point(2.0, 0.0),  point(1.0, 1.7),   point(-1.0, 1.7),
                                      point(-2.0, 0.0), point(-1.0, -1.7), point(1.0, -1.7)};
  for (std::size_t shift = 0; shift < hexagon.size(); ++shift) {
    std::vector<point> pts = hexagon;
    std::ranges::rotate(pts, pts.begin() + static_cast<std::ptrdiff_t>(shift));
    INFO("rotation " << shift);
    REQUIRE_NOTHROW(kdtree::convex_polygon<double>(pts.begin(), pts.end()));
    std::ranges::reverse(pts);
    REQUIRE_NOTHROW(kdtree::convex_polygon<double>(pts.begin(), pts.end()));
  }
}

TEST_CASE("convex_polygon accepts a collinear vertex on an edge", "[polygon][construction]") {
  // (1,0) lies on the bottom edge; a straight-through vertex is not reflex.
  std::vector<point> pts = {point(0.0, 0.0), point(1.0, 0.0), point(2.0, 0.0), point(2.0, 2.0),
                            point(0.0, 2.0)};
  kdtree::convex_polygon<double> poly(pts.begin(), pts.end());
  REQUIRE(poly.size() == 5);
  REQUIRE(poly.contains(point(1.0, 1.0)));
}

// ============================================================
// contains
// ============================================================

TEST_CASE("convex_polygon contains interior point", "[polygon][contains]") {
  kdtree::convex_polygon<double> poly = {point(0.0, 0.0), point(4.0, 0.0), point(4.0, 4.0),
                                         point(0.0, 4.0)};

  REQUIRE(poly.contains(point(2.0, 2.0)));
  REQUIRE(poly.contains(point(1.0, 1.0)));
  REQUIRE(poly.contains(point(3.5, 3.5)));
}

TEST_CASE("convex_polygon excludes exterior point", "[polygon][contains]") {
  kdtree::convex_polygon<double> poly = {point(0.0, 0.0), point(4.0, 0.0), point(4.0, 4.0),
                                         point(0.0, 4.0)};

  REQUIRE_FALSE(poly.contains(point(5.0, 5.0)));
  REQUIRE_FALSE(poly.contains(point(-1.0, 2.0)));
  REQUIRE_FALSE(poly.contains(point(2.0, -1.0)));
}

TEST_CASE("convex_polygon triangle containment", "[polygon][contains]") {
  kdtree::convex_polygon<double> tri = {point(0.0, 0.0), point(2.0, 0.0), point(1.0, 2.0)};

  REQUIRE(tri.contains(point(1.0, 0.5)));        // interior
  REQUIRE_FALSE(tri.contains(point(2.0, 2.0)));  // exterior
  REQUIRE_FALSE(tri.contains(point(-1.0, 0.0))); // exterior
}

TEST_CASE("convex_polygon CW triangle has same containment as CCW", "[polygon][contains]") {
  kdtree::convex_polygon<double> ccw = {point(0.0, 0.0), point(4.0, 0.0), point(2.0, 4.0)};
  kdtree::convex_polygon<double> cw = {point(0.0, 0.0), point(2.0, 4.0), point(4.0, 0.0)};

  point inside(2.0, 1.0);
  point outside(5.0, 5.0);

  REQUIRE(ccw.contains(inside));
  REQUIRE(cw.contains(inside));
  REQUIRE_FALSE(ccw.contains(outside));
  REQUIRE_FALSE(cw.contains(outside));
}

// ============================================================
// Iterators
// ============================================================

TEST_CASE("convex_polygon forward iterators traverse vertices", "[polygon][iterator]") {
  kdtree::convex_polygon<double> poly = {point(0.0, 0.0), point(2.0, 0.0), point(1.0, 2.0)};

  std::size_t count = 0;
  for (auto it = poly.begin(); it != poly.end(); ++it) {
    ++count;
  }
  REQUIRE(count == poly.size());
}

TEST_CASE("convex_polygon reverse iterators traverse vertices in reverse", "[polygon][iterator]") {
  point a(0.0, 0.0);
  point b(2.0, 0.0);
  point c(1.0, 2.0);
  kdtree::convex_polygon<double> poly = {a, b, c};

  // Collect vertices via reverse iteration
  std::vector<point> reversed;
  for (auto &it : std::ranges::reverse_view(poly)) {
    reversed.push_back(it);
  }

  // Collect vertices via forward iteration
  std::vector<point> forward;
  for (const auto &v : poly) {
    forward.push_back(v);
  }

  // Reverse of forward should equal the reverse-iterated result
  std::ranges::reverse(forward);
  REQUIRE(reversed == forward);
  REQUIRE(reversed.size() == poly.size());
}

// ============================================================
// Stream I/O
// ============================================================

TEST_CASE("convex_polygon output format", "[polygon][io]") {
  using ipoint = kdtree::point<int, 2>;
  kdtree::convex_polygon<int> poly = {ipoint(0, 0), ipoint(2, 0), ipoint(1, 2)};

  std::ostringstream oss;
  oss << poly;
  std::string output = oss.str();

  REQUIRE(output.front() == '[');
  REQUIRE(output.back() == ']');
}

TEST_CASE("convex_polygon roundtrip through streams", "[polygon][io]") {
  using ipoint = kdtree::point<int, 2>;
  kdtree::convex_polygon<int> original = {ipoint(0, 0), ipoint(3, 0), ipoint(1, 3)};

  std::ostringstream oss;
  oss << original;

  kdtree::convex_polygon<int> parsed;
  std::istringstream iss(oss.str());
  iss >> parsed;

  REQUIRE(parsed.size() == original.size());

  // Verify containment behavior matches
  ipoint inside(1, 1);
  ipoint outside(10, 10);
  REQUIRE(original.contains(inside) == parsed.contains(inside));
  REQUIRE(original.contains(outside) == parsed.contains(outside));
}
