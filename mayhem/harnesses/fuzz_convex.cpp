// ConvexBase32::convexHull (qhull bridge: polygons, neighbors) and convex-vs-shape/convex
// collide / distance / contact patch (support functions with hill-climbing, GJK/EPA).
#include "fuzz_common.h"
using namespace coal;
static ConvexBase32* hull(FuzzedDataProvider& p) {
  unsigned n = p.ConsumeIntegralInRange<unsigned>(4, 96);
  auto pts = std::make_shared<std::vector<Vec3s>>();
  for (unsigned i = 0; i < n; ++i) pts->push_back(fz::vec(p, -5, 5));
  bool keep = p.ConsumeBool();
  return ConvexBase32::convexHull(pts, n, keep, keep ? "Qt" : "");
}
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  FuzzedDataProvider p(data, size);
  try {
    std::unique_ptr<ConvexBase32> a(hull(p));
    std::unique_ptr<CollisionGeometry> b;
    if (p.ConsumeBool()) b.reset(hull(p)); else b.reset(fz::shape(p));
    Transform3s ta = fz::transform(p), tb = fz::transform(p, true);
    CollisionRequest req = fz::request(p);
    fz::query(a.get(), ta, b.get(), tb, req, true);
  } catch (const std::exception&) {
  }
  return 0;
}
